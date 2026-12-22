/** @file bridge.cpp
 *  @brief Bridge screen, its callbacks, and crew and viewscreen sprites.
 *  The DOS reconstruction is verified with Watcom 10.0a. Mac addresses identify reference routines.
 *  Check changes with tools/src/verify_trek.py bridge.cpp --strict. */

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "sprite.h"
#include "newwins.h"
#include "resmgr.h"
#include "choice_window.h"
#define NOPROTO_bridge_load_sounds
#define NOPROTO_bridge_update_hover_label
#define NOPROTO_bridge_toggle_viewscreen
#define NOPROTO_bridge_refresh_viewscreen_ship
#define NOPROTO_bridge_room_empty
#define NOPROTO_bridge_course_select
#define NOPROTO_bridge_draw_course_row
#define NOPROTO_bridge_draw_navigation
#define NOPROTO_bridge_previous_conversation
#define NOPROTO_bridge_key_pressed
#define NOPROTO_bridge_dispatch_pending
#define NOPROTO_bridge_tick
#define NOPROTO_bridge_create_crew_sprites
#define NOPROTO_converse_replay_text
#define NOPROTO_bridge_free_sounds
#define NOPROTO_bridge_admin_pressed
#define NOPROTO_bridge_course_scroll_up
#define NOPROTO_bridge_course_scroll_down
#include "protos_loose.h"
#include "draft_compat.h"

/** Framebuffer width in pixels (used for the clip span in result_general/result_ship). [asm] Was Ghidra DAT_00105340 (DOS 0x105340). */
#define g_screen_width (DAT_00105340)

/** Framebuffer height in pixels. [asm] Was Ghidra DAT_00105344 (DOS 0x105344). */
#define g_screen_height (DAT_00105344)

/** Sound volume setting (read by sound_get_volume / shiploop_get_dat_102ac4). Lives in the INI/options data area. [asm] Was Ghidra DAT_00102ac4 (DOS 0x102ac4). */
#define g_sound_volume (DAT_00102ac4)

/** Main screen window record pumped by newwins_run_window_events (boot legal screen, energize effect, ...). [inf] Was Ghidra DAT_0018aa44 (DOS 0x18aa44). */
#define g_main_window (DAT_0018aa44)

/** Sprite list/manager passed to sprite_update_all. [inf] Was Ghidra DAT_0020fa10 (DOS 0x20fa10). */
#define g_sprite_list (DAT_0020fa10)

/** Current ship object compared against in the damage_* routines. [asm] Was Ghidra DAT_001896a8 (DOS 0x1896a8). */
#define g_player_ship (DAT_001896a8)

/** Script argument (0xffffffff = none) handed to the viewscreen/flight movie code. [inf] Was Ghidra DAT_00167f8c (DOS 0x167f8c). */
#define g_viewscr_trigger_arg (DAT_00167f8c)

/** Current hail request record (who is being hailed and the response state) used by the bridge speech code. [inf] Was Ghidra DAT_00211580 (DOS 0x211580). */
#define g_hail_info (DAT_00211580)

/** Rectangle field written by computer_on_set_course (starts at 0x210340; this is +2). [inf] Was Ghidra DAT_00210342 (DOS 0x210342). */
#define g_computer_rect_x0 (DAT_00210342)

/** Rectangle field written by computer_on_set_course. [inf] Was Ghidra DAT_00210346 (DOS 0x210346). */
#define g_computer_rect_y0 (DAT_00210346)

/** Rectangle field written by computer_on_set_course (word pair at +0 and +2). [inf] Was Ghidra DAT_00210348 (DOS 0x210348). */
#define g_computer_rect_x1 (DAT_00210348)

/** Rectangle field written by computer_on_set_course. [inf] Was Ghidra DAT_0021034c (DOS 0x21034c). */
#define g_computer_rect_y1 (DAT_0021034c)

/** Non-zero once the computer rectangle has been set. [inf] Was Ghidra DAT_00210350 (DOS 0x210350). */
#define g_computer_rect_valid (DAT_00210350)

/** Hail state byte; 0xff = none (ai_clear_hail/76ca6 reset it). [inf] Was Ghidra DAT_00211584 (DOS 0x211584). */
#define g_hail_state (DAT_00211584)

/** Hail target id; 0xffffffff = none. [inf] Was Ghidra DAT_0021157c (DOS 0x21157c). */
#define g_hail_target_id (DAT_0021157c)

/** List of tricorder log entries. [inf] Was Ghidra DAT_002114f0 (DOS 0x2114f0). */
#define g_tricord_log_list (DAT_002114f0)

/** Sample "beep11.mac". [dec] Was Ghidra DAT_00210928 (DOS 0x210928). */
#define g_bridge_beep11 (DAT_00210928)

/** Sample "level21.mac". [dec] Was Ghidra DAT_00210938 (DOS 0x210938). */
#define g_bridge_level21 (DAT_00210938)

/** Sample "beep1.mac". [dec] Was Ghidra DAT_0021093c (DOS 0x21093c). */
#define g_bridge_beep1 (DAT_0021093c)

/** Hotspot table (stride 0x24): button record pointer at +0x14. [inf] Was Ghidra DAT_00160ab0 (DOS 0x160ab0). */
#define g_bridge_hotspot_button (DAT_00160ab0)

/** Array of per-row button record pointers (flag +0x14 |= 4 highlights). [inf] Was Ghidra DAT_00210908 (DOS 0x210908). */
#define g_bridge_row_buttons (DAT_00210908)

/** Non-zero once the warp/impulse status line has been shown. [inf] Was Ghidra DAT_0021096a (DOS 0x21096a). */
#define g_bridge_status_shown (DAT_0021096a)

/** Word: current speed setting shown on the bridge. [inf] Was Ghidra DAT_00210902 (DOS 0x210902). */
#define g_bridge_speed_setting (DAT_00210902)

/** Double divisor for the "WARP: %.1f" status. [inf] Was Ghidra DAT_000f6a41 (DOS 0xf6a41). */
#define g_bridge_warp_divisor (DAT_000f6a41)

/** Double divisor for the "IMPL: %.1f" status. [inf] Was Ghidra DAT_000f6a54 (DOS 0xf6a54). */
#define g_bridge_impulse_divisor (DAT_000f6a54)

/** Hotspot table (stride 0x24): X at +0. [inf] Was Ghidra DAT_00160a9c (DOS 0x160a9c). */
#define g_bridge_hotspot_x (DAT_00160a9c)

/** Hotspot table: Y at +4. [inf] Was Ghidra DAT_00160aa0 (DOS 0x160aa0). */
#define g_bridge_hotspot_y (DAT_00160aa0)

/** Hotspot table: width at +8. [inf] Was Ghidra DAT_00160aa4 (DOS 0x160aa4). */
#define g_bridge_hotspot_w (DAT_00160aa4)

/** Hotspot table: height at +0xc. [inf] Was Ghidra DAT_00160aa8 (DOS 0x160aa8). */
#define g_bridge_hotspot_h (DAT_00160aa8)

/** Hotspot table: action id at +0x18. [inf] Was Ghidra DAT_00160ab4 (DOS 0x160ab4). */
#define g_bridge_hotspot_action (DAT_00160ab4)

/** Bridge NewwinsWindow A (created at bridge.cpp:0x4cd). [dec] Was Ghidra DAT_0021090c (DOS 0x21090c). */
#define g_bridge_window_a (DAT_0021090c)

/** Bridge NewwinsWindow B (bridge.cpp:0x4d1). [dec] Was Ghidra DAT_00210910 (DOS 0x210910). */
#define g_bridge_window_b (DAT_00210910)

/** Bridge NewwinsWindow C (bridge.cpp:0x4d5). [dec] Was Ghidra DAT_00210914 (DOS 0x210914). */
#define g_bridge_window_c (DAT_00210914)

/** Bridge state flag tested in bridge_tick. [inf] Was Ghidra DAT_002108d8 (DOS 0x2108d8). */
#define g_bridge_state_flag (DAT_002108d8)

/** Bridge music/track id currently set. [inf] Was Ghidra DAT_00160a90 (DOS 0x160a90). */
#define g_bridge_music_cur (DAT_00160a90)

/** Bridge music/track id requested. [inf] Was Ghidra DAT_002109c0 (DOS 0x2109c0). */
#define g_bridge_music_requested (DAT_002109c0)

/** Record passed to bridge_on_arrival when the track changes. [inf] Was Ghidra DAT_00160a8c (DOS 0x160a8c). */
#define g_bridge_music_state (DAT_00160a8c)

/** Cleared by bridge_loop/bridge_on_arrival. [inf] Was Ghidra DAT_00210904 (DOS 0x210904). */
#define g_bridge_loop_flag (DAT_00210904)

/** Word holding the last played music id (+2). [inf] Was Ghidra DAT_00210966 (DOS 0x210966). */
#define g_bridge_music_word (DAT_00210966)

/** Word storing the speed setting. [inf] Was Ghidra DAT_00210900 (DOS 0x210900). */
#define g_bridge_speed_word (DAT_00210900)

/** Bridge flag tested in bridge_on_arrival. [inf] Was Ghidra DAT_002108dc (DOS 0x2108dc). */
#define g_bridge_flag_dc (DAT_002108dc)

/** Bridge flag tested in bridge_on_arrival. [inf] Was Ghidra DAT_00210334 (DOS 0x210334). */
#define g_bridge_flag_334 (DAT_00210334)
int crt_rand(...);
int crt_sprintf(...);
void bridge_load_sounds(void);
void bridge_free_sounds(void);
uint bridge_admin_pressed(void);
undefined4 bridge_course_scroll_up(void);
undefined4 bridge_course_scroll_down(void);
undefined4 bridge_update_hover_label(undefined4 unusedWindow,int event);
undefined4 bridge_toggle_viewscreen(int button,char *event,int transition);
void bridge_refresh_viewscreen_ship(void);
int bridge_room_empty(undefined4 unusedWindow,int event);
undefined4 bridge_course_select(undefined4 unusedWindow,int event);
undefined4 bridge_draw_course_row(int rowWindow,int event);
undefined4 bridge_draw_navigation(int statusWindow);
void bridge_previous_conversation(void);
uint bridge_key_pressed(undefined4 unusedWindow,char *event,int *eventKey);
undefined4 bridge_dispatch_pending(void);
uint bridge_tick(undefined4 unusedWindow,undefined4 unusedEvent,int *idleMode);
void bridge_create_crew_sprites(void);
undefined4 *sound_open_stream(undefined4 id, char *name, char loop, undefined4 flags, undefined4 volume);
int resmgr_entry_ptr(int archive, short entry);
unsigned object_perform_action(Object *object, char action, int who, int other, int x, int y);
undefined4 bridge_viewscreen_session(signed char mode, undefined4 target);

// Module-local names for the generated DOS globals used by the bridge.
/** Value copied into the space environment record at +4 of its sub-record (index 0x29). [inf] Was Ghidra DAT_00210924 (DOS 0x210924). */
#define g_bridge_samples DAT_00210924
/** Value copied into the sub-record at +8. [inf] Was Ghidra DAT_00210930 (DOS 0x210930). */
#define g_bridge_beep DAT_00210930
/** Value copied into the sub-record at +0xc. [inf] Was Ghidra DAT_0021092c (DOS 0x21092c). */
#define g_bridge_scroll_sample DAT_0021092c
/** Global bridge tactical sample. [inf] Was Ghidra DAT_00210934 (DOS 0x210934). */
#define g_bridge_tactical_sample DAT_00210934
/** Global bridge right door. [inf] Was Ghidra DAT_00210940 (DOS 0x210940). */
#define g_bridge_right_door DAT_00210940
/** Global bridge left door. [inf] Was Ghidra DAT_00210944 (DOS 0x210944). */
#define g_bridge_left_door DAT_00210944
/** Global bridge advice sprite. [inf] Was Ghidra DAT_00210948 (DOS 0x210948). */
#define g_bridge_advice_sprite DAT_00210948
/** Global bridge transporter resources. [inf] Was Ghidra DAT_0021094c (DOS 0x21094c). */
#define g_bridge_transporter_resources DAT_0021094c
/** Global bridge panel resources. [inf] Was Ghidra DAT_00210950 (DOS 0x210950). */
#define g_bridge_panel_resources DAT_00210950
/** Global bridge viewscreen frame. [inf] Was Ghidra DAT_00210954 (DOS 0x210954). */
#define g_bridge_viewscreen_frame DAT_00210954
/** Global bridge viewscan sprite. [inf] Was Ghidra DAT_00210958 (DOS 0x210958). */
#define g_bridge_viewscan_sprite DAT_00210958
/** Global bridge viewscreen image. [inf] Was Ghidra DAT_0021095c (DOS 0x21095c). */
#define g_bridge_viewscreen_image DAT_0021095c
/** Global bridge title sprite. [inf] Was Ghidra DAT_00210960 (DOS 0x210960). */
#define g_bridge_title_sprite DAT_00210960
/** Global bridge window. [inf] Was Ghidra DAT_00210970 (DOS 0x210970). */
#define g_bridge_window DAT_00210970
/** Global bridge view button. [inf] Was Ghidra DAT_00210920 (DOS 0x210920). */
#define g_bridge_view_button DAT_00210920
/** Global bridge course up button. [inf] Was Ghidra DAT_00210918 (DOS 0x210918). */
#define g_bridge_course_up_button DAT_00210918
/** Global bridge course down button. [inf] Was Ghidra DAT_0021091c (DOS 0x21091c). */
#define g_bridge_course_down_button DAT_0021091c
/** Global bridge course list. [inf] Was Ghidra DAT_002109b8 (DOS 0x2109b8). */
#define g_bridge_course_list DAT_002109b8
/** Global bridge course scroll. [inf] Was Ghidra DAT_002109bc (DOS 0x2109bc). */
#define g_bridge_course_scroll DAT_002109bc
/** Global bridge view animation. [inf] Was Ghidra DAT_00160cb0 (DOS 0x160cb0). */
#define g_bridge_view_animation DAT_00160cb0
/** Global bridge current sector. [inf] Was Ghidra DAT_002108fc (DOS 0x2108fc). */
#define g_bridge_current_sector DAT_002108fc
/** Global bridge sector cue. [inf] Was Ghidra DAT_0021096c (DOS 0x21096c). */
#define g_bridge_sector_cue DAT_0021096c

/** @brief Load the bridge button and tactical sound samples.
 *  @note [dec] DOS STTNG.OVL 0x5f33c.
 *  @note Mac TrekGame.ppc reference 0x176fa4.
 */
void bridge_load_sounds(void)
{
  g_bridge_samples = (undefined4)(sound_load_sample("beep14.mac",0,0));
  g_bridge_scroll_sample = (undefined4)(sound_load_sample("softbop.mac",0,0));
  *(undefined4 *)&g_bridge_beep11 = (undefined4)sound_load_sample("beep11.mac",0,0);
  g_bridge_beep = (undefined4)(sound_load_sample("beep7.mac",0,0));
  g_bridge_tactical_sample = (undefined4)(sound_load_sample("tactical.mac",0,0));
  g_bridge_level21 = (undefined4)(sound_load_sample("level21.mac",0,0));
  g_bridge_beep1 = (undefined4)(sound_load_sample("beep1.mac",0,0));
  return;
}

/** @brief Release the seven cached bridge sound samples.
 *  @note [dec] DOS STTNG.OVL 0x5f3fc.
 *  @note Mac TrekGame.ppc reference 0x177074.
 */
void bridge_free_sounds(void)
{
  int sampleIndex;

  for (sampleIndex = 0; sampleIndex < 7; sampleIndex++) {
    if ((&g_bridge_samples)[sampleIndex] != 0) {
      sound_free_sample((Menu *)(&g_bridge_samples)[sampleIndex]);
      (&g_bridge_samples)[sampleIndex] = 0;
    }
  }
  return;
}

/** One bridge hotspot table entry, also passed as the argument to its window handlers. */
struct BridgeHotspot {
  char *label;
  unsigned objectId;
  int x;
  int y;
  int width;
  int height;
  unsigned action;
  NewwinsWindow *window;
  unsigned priority;
};

/** @brief Draw the label under the pointer and select its bridge cursor.
 *  @note [dec] DOS STTNG.OVL 0x5f459.
 *  @note Mac TrekGame.ppc reference 0x1770e4.
 */
undefined4 bridge_update_hover_label(undefined4 unusedWindow,int event)
{
  BridgeHotspot *hotspot;

  screen_save_text_state();
  screen_select_font(2);
  cpputils_fill_rect(0x1ec,0x188,0x251,0x197,0x80);
  hotspot = *(BridgeHotspot **)(event + 0xc);
  if (hotspot != 0) {
    int textWidth = text_pixel_width((Menu *)hotspot->label,strlen(hotspot->label));
    screen_draw_text(0x21f - (int)textWidth / 2,0x188,(Menu *)hotspot->label);
    switch (hotspot->action) {
    case 0x32:
    case 0x33:
    case 0x34:
    case 0x35:
    case 0x36:
      awaycurs_select_cursor(2,1);
      break;
    default:
      awaycurs_select_cursor(3,1);
      break;
    }
  }
  else {
    awaycurs_select_cursor(0xffffffff,0);
  }
  screen_mark_dirty(0x1ec,0x188,0x251,0x197);
  screen_restore_text_state();
  return 0xffffffff;
}

/** @brief Enable or disable the ten interactive bridge hotspots.
 *  @note [dec] DOS STTNG.OVL 0x5f566.
 *  @note Mac TrekGame.ppc reference 0x177210.
 */
void bridge_enable_hotspots(int disabled)
{
  uint hotspotIndex;

  for (hotspotIndex = 0; hotspotIndex < 10; hotspotIndex = hotspotIndex + 1) {
    if (disabled != 0) {
      *(byte *)(*(int *)(&g_bridge_hotspot_button + hotspotIndex * 0x24) + 0x15) |= 0x10;
    }
    else {
      *(byte *)(*(int *)(&g_bridge_hotspot_button + hotspotIndex * 0x24) + 0x15) &= 0xef;
    }
  }
  return;
}

/** @brief Toggle between the bridge and the full viewscreen display.
 *  @note [dec] DOS STTNG.OVL 0x5f5b1.
 *  @note Mac TrekGame.ppc reference 0x17727c.
 */
undefined4 bridge_toggle_viewscreen(int button,char *event,int transition)
{
  int row;
  int viewButton;
  int releasedImage;
  int pressedImage;
  int viewAnimation;

  viewButton = button;
  if (*event == '\x03') {
    sound_play(g_bridge_beep,sound_get_volume());
    while (sound_is_playing(g_bridge_beep)) {
      sounds_service();
    }
    sounds_fade(2,3);
  }
  memset(PTR_DAT_0010534c,0x80,0x38e00);
  screen_mark_dirty(0,0,g_screen_width + -1,0x16b);
  screen_update_frame();
  if (((g_bridge_viewscreen_frame != 0) && ((sprite_get_flags(g_bridge_viewscreen_frame) & 1) != 0))) {
    sprite_hide(g_bridge_viewscreen_frame);
    sprite_hide(g_bridge_viewscan_sprite);
    sprite_hide(g_bridge_viewscreen_image);
    for (row = 0; row < 4; row = row + 1) {
      *(byte *)((&g_bridge_row_buttons)[row] + 0x14) |= 4;
    }
    cpputils_show_picture("bridge.rm", (transition != 0 ? 0x40 : 0) | 0x23);
    bridge_create_crew_sprites();
    newwins_sprite_show(g_bridge_right_door);
    newwins_sprite_show(g_bridge_left_door);
    newwins_sprite_show(g_bridge_advice_sprite);
    releasedImage = resmgr_entry_ptr(g_bridge_panel_resources,3);
    pressedImage = resmgr_entry_ptr(g_bridge_panel_resources,2);
    newwins_button_swap_images(viewButton,&releasedImage,&pressedImage,0);
    *(byte *)(viewButton + 0x14) |= 4;
    bridge_enable_hotspots(0);
    screen_mark_dirty(0,0,g_screen_width + -1,g_screen_height + -1);
  }
  else {
    if (g_bridge_title_sprite != 0) {
      delete (Sprite *)g_bridge_title_sprite;
      g_bridge_title_sprite = 0;
    }
    byte *palette;
    if (*(signed char *)(g_ast_stat + 0xc) != (signed char)'\0') {
      if (*(int *)(g_ast_stat + 0x23b) >> 0x18 == 0) {
        viewAnimation = 0x30b;
      }
      else {
        viewAnimation = 0x30f;
      }
    }
    else {
      int *ship = object_find(0x5f0100);
      if (ship != 0) {
        viewAnimation = *(int *)((char *)ship + 10) >> 0x10;
        if (viewAnimation == -1) {
          int system;
          astro_origin_kind(&system, &palette);
          if (system == -1) {
            viewAnimation = 0x30f;
          }
          else {
            viewAnimation = 0;
          }
        }
      }
    }
    if (g_bridge_viewscreen_frame == 0) {
      sprite_hide(g_bridge_right_door);
      sprite_hide(g_bridge_left_door);
      *(Sprite **)&g_bridge_viewscreen_frame = new ("..\\bridge\\bridge.cpp", 0x1a8) Sprite("viewscr.spr", 0);
      adminmnu_set_layer(g_bridge_viewscreen_frame, 0xfffffa24);
      newwins_sprite_show(g_bridge_viewscreen_frame);
      *(Sprite **)&g_bridge_viewscan_sprite = new ("..\\bridge\\bridge.cpp", 0x1ac) Sprite("viewscan.spr", 0);
      adminmnu_set_layer(g_bridge_viewscan_sprite, 0xfffffa23);
      newwins_sprite_show(g_bridge_viewscan_sprite);
    }
    if (viewAnimation != g_bridge_view_animation) {
      if (g_bridge_viewscreen_image != 0) {
        delete (Sprite *)g_bridge_viewscreen_image;
        g_bridge_viewscreen_image = (undefined4)((int *)0x0);
      }
      if (viewAnimation == 0) {
        // Build the view palette from two randomly chosen triplets in the current system palette.
        int animation = ((int)crt_rand() >> 3 & 1) + 0x336;
        *(Sprite **)&g_bridge_viewscreen_image = new ("..\\bridge\\bridge.cpp", 0x1bb) Sprite(sprite_file_name(&g_sprite_list, animation, 0), 0);
        byte *colors = (byte *)bridge_sprite_get_data(g_bridge_viewscreen_image);
        colors += 0x5c;
        int divisor = 2;
        int index = 0;
        int entries[2];
        entries[0] = ((int)crt_rand() >> 3 & 0x7f) * 3;
        entries[1] = ((int)crt_rand() >> 3 & 0x7f) * 3;
        if (palette[entries[0]] + palette[entries[0] + 1] + palette[entries[0] + 2] <
            palette[entries[1]] + palette[entries[1] + 1] + palette[entries[1] + 2]) {
          int first = entries[0];
          entries[0] = entries[1];
          entries[1] = first;
        }
        for (int i = 0; i < 15; ++i) {
          *colors++ = palette[entries[index]] / divisor;
          *colors++ = palette[entries[index] + 1] / divisor;
          *colors++ = palette[entries[index] + 2] / divisor;
          divisor++;
          index = (index + 1) % 2;
        }
      }
      else {
        *(Sprite **)&g_bridge_viewscreen_image = new ("..\\bridge\\bridge.cpp", 0x1dd) Sprite(sprite_file_name(&g_sprite_list, viewAnimation, 0), 0);
      }
      adminmnu_set_layer(g_bridge_viewscreen_image,0xfffffa23);
      g_bridge_view_animation = viewAnimation;
    }
    else {
      bridge_sprite_clear_field(g_bridge_viewscreen_image);
      sprite_set_animation(g_bridge_viewscreen_image,0);
    }
    bridge_cleanup_sprites(2);
    sprite_hide(g_bridge_right_door);
    sprite_hide(g_bridge_left_door);
    newwins_sprite_show(g_bridge_advice_sprite);
    releasedImage = resmgr_entry_ptr(g_bridge_panel_resources,1);
    pressedImage = resmgr_entry_ptr(g_bridge_panel_resources,0);
    newwins_button_swap_images(viewButton,&releasedImage,&pressedImage,0);
    bridge_enable_hotspots(1);
    newwins_sprite_show(g_bridge_viewscreen_frame);
    newwins_sprite_show(g_bridge_viewscan_sprite);
    newwins_sprite_show(g_bridge_viewscreen_image);
    cpputils_show_palette();
  }
  if (transition != 0) {
    newwins_run_window_events(g_bridge_viewscreen_frame,0);
  }
  sounds_set_master_volume(0x7fff);
  return 0xfffffffb;
}

/** @brief Refresh the viewscreen image after the Enterprise sprite changes.
 *  @note [dec] DOS STTNG.OVL 0x5fcf2.
 *  @note Mac TrekGame.ppc reference 0x177ae4.
 */
void bridge_refresh_viewscreen_ship(void)
{
  int animation;
  int *object;

  if (g_bridge_viewscreen_frame != 0 && (sprite_get_flags(g_bridge_viewscreen_frame) & 1)) {
    object = object_find(0x5f0100);
    if (!object) {
      return;
    }
    animation = *(int *)((char *)object + 10) >> 0x10;
    if (animation == -1) {
      animation = 0x30f;
    }
    if (animation != g_bridge_view_animation) {
      if (g_bridge_viewscreen_image != 0) {
        delete (Sprite *)g_bridge_viewscreen_image;
        g_bridge_viewscreen_image = 0;
      }
      g_bridge_viewscreen_image = (undefined4)new("..\\bridge\\bridge.cpp",0x215) Sprite(sprite_file_name(&g_sprite_list,animation,0),0);
      adminmnu_set_layer(g_bridge_viewscreen_image,0xfffffa23);
      sprite_set_animation(g_bridge_viewscreen_image,0);
      g_bridge_view_animation = animation;
    }
  }
  return;
}

struct ReplayMenuItem {
  char *text;
  int id;
};

/** A menu of labeled actions, used for hails, turbolift stops, and conversation history. */
class ReplayMenu {
public:
  ReplayMenu(int x, int y, ReplayMenuItem *items, int count);  /**< DOS 0x1da38 */
  ~ReplayMenu();                                              /**< DOS 0x1dece */
  void *operator new(size_t size, const char *file, int line) { return util_alloc_zeroed(size, file, line); }
  void operator delete(void *p) { util_free(p); }
  byte data[0x90];
};

int object_unload(...);
/** @brief Select a hail target from the objects in a room.
 *  @note [dec] DOS STTNG.OVL 0x5fe31.
 *  @note Mac TrekGame.ppc reference 0x177c04.
 *  The Mac selector calls the world-table loader and builds the same ten-entry menu.
 */
undefined4 bridge_choose_occupant(undefined4 world, int room, undefined4 action, undefined4 emptyMessage,
                        undefined4 x, undefined4 y, int filter, undefined4 voice,
                        undefined4 speaker, undefined4 flags)
{
  // Declaration order preserves the original Watcom stack offsets.
  Menu *unload[10];
  int selectable;
  int i;
  int *roomData;
  signed char loaded;
  int count;
  ReplayMenuItem items[10];
  Menu *object;
  Menu *rooms;
  Menu *node;
  undefined4 result;

  count = 0;
  rooms = (Menu *)screen_load_world_tables(world);
  for (node = rooms; node != 0; node = *(Menu **)((char *)node + 8)) {
    roomData = *(int **)node;
    if (*roomData == room) {
      for (i = 0; i < roomData[1]; i++) {
        object = (Menu *)object_find_loaded(roomData[i + 11]);
        if (object != 0) {
          loaded = 0;
        }
        else {
          loaded = 1;
          object = (Menu *)object_load(roomData[i + 11]);
        }
        if (*(int *)((char *)object + 4) & 0x20) {
          selectable = 1;
        }
        else {
          selectable = 0;
        }
        if (selectable) {
          if (filter == 0 || ((int)object->field7_0xc >> 16) != -1 || ((int)object->field7_0xc >> 16) == -2) {
            if (count < 10) {
              items[count].text = (char *)&object->field26_0x48;
              items[count].id = *(int *)object;
              unload[count] = loaded ? object : 0;
              count++;
            }
            else if (loaded) {
              object_unload(object);
            }
          }
          else if (loaded) {
            object_unload(object);
          }
        }
        else if (loaded) {
          object_unload(object);
        }
      }
      if (count == 0) {
        talk_dispatch_line(0x5f, (Object *)0, 4, emptyMessage, voice, (int)(short)speaker, flags);
        result = 0xfffffffe;
      }
      else {
        ReplayMenu *menu;
        int choice;
        // Give this object priority when it appears in the hail menu.
        char found = 0;
        for (i = 0; i < count; ++i) {
          if (items[i].id == 0x5f0401) {
            found = 1;
            break;
          }
        }
        if (found) {
          ReplayMenuItem first;
          first = items[0];
          items[0] = items[i];
          items[i] = first;
        }
        menu = new ("..\\bridge\\bridge.cpp", 0x268) ReplayMenu(x, y, items, count);
        choice = newwins_run_window_events(menu, 1);
        delete menu;
        for (i = 0; i < count; ++i) {
          if (unload[i] != 0) {
            object_unload(unload[i]);
          }
        }
        if (choice != -3) {
          g_hail_target = choice;
          result = action;
        }
        else {
          result = 0xfffffffe;
        }
      }
      break;
    }
  }
  if (rooms != 0) {
    lists_free(rooms, mem_free);
  }
  return result;
}

extern char *PTR_s_Transporter_00160c98;

/** @brief Dispatch bridge hotspot actions, including hailing and turbolift menus.
 *  @note [dec] DOS STTNG.OVL 0x601a9.
 *  @note Mac TrekGame.ppc reference 0x177f7c.
 */
int bridge_room_empty(undefined4 unusedWindow, int event)
{
  BridgeHotspot *hotspot;
  int result;

  hotspot = *(BridgeHotspot **)(event + 0xc);
  result = hotspot->action;
  switch ((unsigned)hotspot->action) {
    case 7:
      sound_play(g_bridge_tactical_sample, sound_get_volume());
      break;
    case 4:
      sound_play(g_bridge_beep, sound_get_volume());
      break;
    case 5:
      sound_play(g_bridge_beep, sound_get_volume());
      break;
    case 2:
      sound_play(g_bridge_beep, sound_get_volume());
      result = bridge_choose_occupant(0x5f, 1, 2, "There is no response to our hail", 300, 0x96, 1, 0xfe, 2, 0xa8);
      object_save_all_diffs();
      break;
    case 0x30: {
      Menu *openSound = (Menu *)sound_load_sample("dooropen.rac", 0, 0);
      if (openSound != 0) {
        sound_play(openSound, sound_get_volume());
      }
      Menu *closeSound = (Menu *)sound_load_sample("doorclos.mac", 0, 0);
      sprite_set_animation(g_bridge_left_door, 1);
      sprite_wait_animation(&g_sprite_list, g_bridge_left_door);
      result = bridge_choose_occupant(0x5f, 4, 0x30, "The room is empty.", 10, 100, 0, 0xfe, 0, 0xa4);
      if (result == 0x30) {
        Object *object = (Object *)object_find(g_hail_target);
        if (object != 0) {
          g_vmstate->world = 0x5f;
          g_vmstate->selectedId = 0;
          g_vmstate->selected = (Object *)object_find(0);
          object_perform_action(object, 6, 0, -1, -1, -1);
        }
      }
      sprite_set_animation(g_bridge_left_door, 3);
      if (closeSound != 0) {
        sound_play(closeSound, sound_get_volume());
        do {
          newwins_run_window_events(&g_main_window, 0);
          screen_update_frame();
        } while (sound_is_playing(closeSound) || !(sprite_get_flags(g_bridge_right_door) & 4));
      }
      else {
        do {
          newwins_run_window_events(&g_main_window, 0);
          screen_update_frame();
        } while (!(sprite_get_flags(g_bridge_right_door) & 4));
      }
      if (openSound != 0) {
        sound_free_sample(openSound);
      }
      if (closeSound != 0) {
        sound_free_sample(closeSound);
      }
      result = -2;
      object_save_all_diffs();
      break;
    }
    case 0x33:
    case 0x34:
    case 0x35:
    case 0x36: {
      Object *object = (Object *)object_find(hotspot->objectId);
      if (object != 0) {
        g_vmstate->world = 0x5f;
        g_vmstate->selectedId = 0;
        g_vmstate->selected = (Object *)object_find(0);
        object_perform_action(object, 6, 0, -1, -1, -1);
        object_save_all_diffs();
      }
      result = -2;
      break;
    }
    case 0x32: {
      Menu *sample = (Menu *)sound_load_sample("advice.mac", 0, 0);
      if (sample != 0) {
        sound_play(sample, sound_get_volume());
      }
      bridge_previous_conversation();
      if (sample != 0) {
        sound_free_sample(sample);
      }
      result = -2;
      break;
    }
    case 0x31: {
      Menu *openSound = (Menu *)sound_load_sample("dooropen.rac", 0, 0);
      if (openSound != 0) {
        sound_play(openSound, sound_get_volume());
      }
      Menu *closeSound = (Menu *)sound_load_sample("doorclos.mac", 0, 0);
      sprite_set_animation(g_bridge_right_door, 1);
      sprite_wait_animation(&g_sprite_list, g_bridge_right_door);
      ReplayMenu *menu = new ("..\\bridge\\bridge.cpp", 0x312) ReplayMenu(0x1bf, 0x55, (ReplayMenuItem *)&PTR_s_Transporter_00160c98, 3);
      result = newwins_run_window_events(menu, 1);
      delete menu;
      if (result == -3) {
        result = -2;
      }
      sprite_set_animation(g_bridge_right_door, 3);
      if (closeSound != 0) {
        sound_play(closeSound, sound_get_volume());
        do {
          newwins_run_window_events(&g_main_window, 0);
          screen_update_frame();
        } while (sound_is_playing(closeSound) || !(sprite_get_flags(g_bridge_right_door) & 4));
      }
      else {
        do {
          newwins_run_window_events(&g_main_window, 0);
          screen_update_frame();
        } while (!(sprite_get_flags(g_bridge_right_door) & 4));
      }
      if (openSound != 0) {
        sound_free_sample(openSound);
      }
      if (closeSound != 0) {
        sound_free_sample(closeSound);
      }
      break;
    }
    default:
      result = -2;
      break;
  }
  return result;
}

/** @brief Open the administration menu when the current bridge state permits it.
 *  @note [dec] DOS STTNG.OVL 0x60725.
 *  @note Mac TrekGame.ppc reference 0x178500.
 */
uint bridge_admin_pressed(void)
{
  uint nextScreen;

  if (g_computer_rect_valid == 0) {
    nextScreen = adminmnu_run(1);
    if (nextScreen == 0) {
      nextScreen = 0xfffffffe;
    }
  }
  else {
    nextScreen = 0xffffffff;
  }
  return nextScreen;
}

/** @brief Scroll the bridge course list up by one row.
 *  @note [dec] DOS STTNG.OVL 0x6076d.
 *  @note Mac TrekGame.ppc reference 0x17855c.
 */
undefined4 bridge_course_scroll_up(void)
{
  int row;

  sound_play(g_bridge_scroll_sample,sound_get_volume());
  g_bridge_course_scroll = g_bridge_course_scroll + -1;
  for (row = 0; row < 3; row = row + 1) {
    *(byte *)((&g_bridge_row_buttons)[row] + 0x14) |= 4;
  }
  return 0xfffffffe;
}

/** @brief Scroll the bridge course list down by one row.
 *  @note [dec] DOS STTNG.OVL 0x607c8.
 *  @note Mac TrekGame.ppc reference 0x1785e0.
 */
undefined4 bridge_course_scroll_down(void)
{
  int row;

  sound_play(g_bridge_scroll_sample,sound_get_volume());
  g_bridge_course_scroll = g_bridge_course_scroll + 1;
  for (row = 0; row < 3; row = row + 1) {
    *(byte *)((&g_bridge_row_buttons)[row] + 0x14) |= 4;
  }
  return 0xfffffffe;
}

/** @brief Copy the selected destination into the pending course record.
 *  @note [dec] DOS STTNG.OVL 0x60823.
 *  @note Mac TrekGame.ppc reference 0x178664.
 */
undefined4 bridge_course_select(undefined4 unusedWindow,int event)
{
  int *entry;

  sound_play(g_bridge_beep,sound_get_volume());
  if ((int)(*(int *)(event + 0xc) + g_bridge_course_scroll) < (int)lists_count(g_bridge_course_list)) {
    entry = (int *)lists_nth(g_bridge_course_list,*(int *)(event + 0xc) + g_bridge_course_scroll);
    int destinationRecord = *entry;
    if (g_computer_rect_valid == 0) {
      (*(undefined2 *)((char *)&g_computer_rect_x0 + 2)) = *(undefined2 *)(destinationRecord + 0x1c);
      g_computer_rect_y0 = *(undefined2 *)(destinationRecord + 0x1e);
      (*(undefined2 *)((char *)&g_computer_rect_x1 + 0)) = *(undefined2 *)(destinationRecord + 0x20);
      (*(undefined2 *)((char *)&g_computer_rect_x1 + 2)) = *(undefined2 *)(destinationRecord + 0x22);
      g_computer_rect_y1 = *(undefined2 *)(destinationRecord + 0x24);
    }
    return 0x104;
  }
  return 0xfffffffe;
}

/** @brief Draw one course-list row and refresh the scroll buttons.
 *  @note [dec] DOS STTNG.OVL 0x608f1.
 *  @note Mac TrekGame.ppc reference 0x178754.
 */
undefined4 bridge_draw_course_row(int rowWindow,int event)
{
  signed char displayText [256];
  undefined4 *entry;

  if (g_bridge_course_list != 0) {
    cpputils_fill_rect(*(int *)(rowWindow + 0x1e) >> 0x10,*(int *)(rowWindow + 0x20) >> 0x10, *(int *)(rowWindow + 0x22) >> 0x10,*(int *)(rowWindow + 0x24) >> 0x10,0x80);
    screen_save_text_state();
    screen_select_font(2);
    switch (*(uint *)(event + 0xc)) {
    case 0:
      if (g_bridge_course_scroll == 0) {
        *(ushort *)(g_bridge_course_up_button + 0x14) |= 0x1004;
      }
      else {
        *(byte *)(g_bridge_course_up_button + 0x14) |= 4;
        *(byte *)(g_bridge_course_up_button + 0x15) &= 0xef;
      }
      break;
    case 1:
      break;
    case 2:
      if (lists_nth(g_bridge_course_list,g_bridge_course_scroll + 3) == 0) {
        *(ushort *)(g_bridge_course_down_button + 0x14) |= 0x1004;
      }
      else {
        *(byte *)(g_bridge_course_down_button + 0x14) |= 4;
        *(byte *)(g_bridge_course_down_button + 0x15) &= 0xef;
      }
      break;
    }
    entry = (undefined4 *)lists_nth(g_bridge_course_list,g_bridge_course_scroll + *(int *)(event + 0xc));
    if (entry != (undefined4 *)0x0) {
      undefined4 *destinationRecord = (undefined4 *)*entry;
      strcpy(displayText,(char *)*destinationRecord);
      string_fit_width((Menu *)displayText,0x122);
      screen_draw_text(*(int *)(rowWindow + 0x1e) >> 0x10,*(int *)(rowWindow + 0x20) >> 0x10, (Menu *)displayText);
    }
    screen_mark_dirty (*(int *)(rowWindow + 0x1e) >> 0x10,*(int *)(rowWindow + 0x20) >> 0x10, *(int *)(rowWindow + 0x22) >> 0x10,*(int *)(rowWindow + 0x24) >> 0x10);
    screen_restore_text_state();
  }
  else {
    *(ushort *)(g_bridge_course_up_button + 0x14) |= 0x1004;
    *(ushort *)(g_bridge_course_down_button + 0x14) |= 0x1004;
  }
  return 0xffffffff;
}

/** @brief Draw the sector, speed or distance, and destination readouts.
 *  @note [dec] DOS STTNG.OVL 0x60ac3.
 *  @note Mac TrekGame.ppc reference 0x17892c.
 */
undefined4 bridge_draw_navigation(int statusWindow)
{
  signed char statusText [64];

  if ((!(g_bridge_status_shown)) && (*(signed char *)(g_ast_stat + 0xc) != (signed char)'\0')) {
    g_bridge_status_shown = '\x01';
  }
  screen_save_text_state();
  screen_select_font(2);
  cpputils_fill_rect(5,0x187,0xa1,0x19a,0x80);
  cpputils_fill_rect(0xa4,0x187,0xf8,0x19a,0x80);
  cpputils_fill_rect(0xfb,0x187,0x1d2,0x19a,0x80);
  strcpy(statusText,"SECTOR: ");
  strcat(statusText,astro_sector_name(g_bridge_current_sector));
  screen_draw_text(9,0x18b,(Menu *)statusText);
  if ((unsigned short)g_bridge_speed_setting != (unsigned short)0) {
    crt_sprintf(statusText,"LY:%5.1f", (double)((float)*(int *)(g_ast_stat + 0x240) * (1.0 - *(float *)(g_ast_stat + 8))));
  }
  else {
    if (*(int *)(g_ast_stat + 0x23b) >> 0x18 == 0) {
      crt_sprintf(statusText,"WARP: %.1f",(double)*(int *)(g_ast_stat + 0x10) / (*(double *)&g_bridge_warp_divisor));
    }
    else {
      crt_sprintf(statusText,"IMPL: %.1f",(double)*(int *)(g_ast_stat + 0x10) / (*(double *)&g_bridge_impulse_divisor));
    }
  }
  screen_draw_text(0xa8,0x18b,(Menu *)statusText);
  if (!!(g_bridge_status_shown)) {
    if (*(signed char *)(g_ast_stat + 0xc) != (signed char)'\0') {
      strcpy(statusText,"DEST: ");
    }
    else {
      strcpy(statusText,"ARR: ");
    }
    strcat(statusText,(char *)(g_ast_stat + 0x7c));
    string_fit_width((Menu *)statusText,0xd0);
    if (*(signed char *)(g_ast_stat + 0x7c) != (signed char)'\0') {
      screen_draw_text(0xff,0x18b,(Menu *)statusText);
    }
  }
  screen_mark_dirty (*(int *)(statusWindow + 0x1e) >> 0x10,*(int *)(statusWindow + 0x20) >> 0x10, *(int *)(statusWindow + 0x22) >> 0x10,*(int *)(statusWindow + 0x24) >> 0x10);
  screen_restore_text_state();
  return 0xffffffff;
}

char *converse_replay_text(int index);

/** @brief Choose a recorded conversation and display its transcript.
 *  @note [dec] DOS STTNG.OVL 0x60d19.
 *  @note Mac TrekGame.ppc reference 0x178c18.
 */
void bridge_previous_conversation(void)
{
  int count = lists_count(g_tricord_log_list);
  if (count != 0) {
    char text[10][30];
    ReplayMenuItem items[10];
    ReplayMenu *menu;
    int index;
    int choice;
    items[0].text = text[0];
    items[0].id = 0;
    strcpy(text[0], "Previous conversation");
    for (index = 1; index < count; ++index) {
      crt_sprintf(text[index], "Conversation %d", index);
      items[index].text = text[index];
      items[index].id = index;
    }
    menu = new ("..\\bridge\\bridge.cpp", 0x447) ReplayMenu(10, 10, items, count);
    choice = newwins_run_window_events(menu, 1);
    delete menu;
    if (choice >= 0) {
      char *transcript = converse_replay_text(choice);
      if (transcript != 0) {
        char *lines[2];
        lines[0] = transcript;
        lines[1] = 0;
        ChoiceWindow *window = new ("..\\bridge\\bridge.cpp", 0x455) ChoiceWindow(320, 200, lines, 1);
        newwins_run_window_events(window, 1);
        delete window;
        mem_free(transcript, "..\\bridge\\bridge.cpp", 0x459);
      }
    }
  }
  else {
    speeches_say_line((undefined4)"No records", 0x60, 0x189, 4);
  }
}

/** @brief Handle the bridge keyboard shortcuts for replay and administration.
 *  @note [dec] DOS STTNG.OVL 0x60fac.
 *  @note Mac TrekGame.ppc reference 0x178df4.
 */
uint bridge_key_pressed(undefined4 unusedWindow,char *event,int *eventKey)
{
  int code;
  uint result = 0xfffffffe;

  if (*event == '\x05') {
    int *key = eventKey;
    code = *key;
    if (code == 8) {
      converse_replay_last_voices();
    } else if (code == 0x1b) {
      result = adminmnu_run(1);
      if (result == 0) {
        result = 0xfffffffe;
      }
    }
  }
  return result;
}

/** @brief Create the bridge hotspots, buttons, and status windows.
 *  @note [dec] DOS STTNG.OVL 0x61012.
 *  @note Mac TrekGame.ppc reference 0x178e88.
 */
void bridge_create_controls(undefined4 bridgeWindow)
{
  unsigned hotspotIndex;
  WinHandler handler;
  void *window;

  handler.event = WIN_KEY;
  handler.arg = 0x0;
  handler.callback = (void *)(bridge_key_pressed);
  newwins_add_item(bridgeWindow,&handler);
  for (hotspotIndex = 0; hotspotIndex < 0xb; ++hotspotIndex) {
    window = new ("..\\bridge\\bridge.cpp", 0x48e) NewwinsWindow(
        (void *)bridgeWindow,
        *(undefined4 *)(&g_bridge_hotspot_x + hotspotIndex * 0x24),
        *(undefined4 *)(&g_bridge_hotspot_y + hotspotIndex * 0x24),
        *(int *)(&g_bridge_hotspot_x + hotspotIndex * 0x24) + *(int *)(&g_bridge_hotspot_w + hotspotIndex * 0x24) - 1,
        *(int *)(&g_bridge_hotspot_y + hotspotIndex * 0x24) + *(int *)(&g_bridge_hotspot_h + hotspotIndex * 0x24) - 1,
        0);
    *(NewwinsWindow **)(&g_bridge_hotspot_button + hotspotIndex * 0x24) = (NewwinsWindow *)window;
    adminmnu_set_layer(*(undefined4 *)(&g_bridge_hotspot_button + hotspotIndex * 0x24), *(undefined4 *)(&g_bridge_hotspot_action + hotspotIndex * 0x24));
    handler.event = WIN_ENTER;
    handler.arg = (long)&((BridgeHotspot *)&g_bridge_hotspots)[hotspotIndex];
    handler.callback = (void *)(bridge_update_hover_label);
    newwins_add_item(window,&handler);
    handler.event = WIN_PRESS;
    handler.arg = (long)&((BridgeHotspot *)&g_bridge_hotspots)[hotspotIndex];
    handler.callback = (void *)(bridge_room_empty);
    newwins_add_item(window,&handler);
    handler.event = WIN_LEAVE;
    handler.arg = 0x0;
    handler.callback = (void *)(bridge_update_hover_label);
    newwins_add_item(window,&handler);
  }
  window = new ("..\\bridge\\bridge.cpp", 0x497) NewwinsButton((void *)bridgeWindow, 3, 0x1a5, 0x30, 0x1df,
      resmgr_entry_ptr(g_bridge_transporter_resources, 0x12), resmgr_entry_ptr(g_bridge_transporter_resources, 0x13), 0, (void *)bridge_admin_pressed);
  *(NewwinsButton **)&g_bridge_view_button = new ("..\\bridge\\bridge.cpp", 0x4a2) NewwinsButton((void *)bridgeWindow, 0x1e4, 0x1aa, 0x25c, 0x1d3,
      resmgr_entry_ptr(g_bridge_panel_resources, 3), resmgr_entry_ptr(g_bridge_panel_resources, 2), 0, (void *)bridge_toggle_viewscreen);
  *(NewwinsButton **)&g_bridge_course_up_button = new ("..\\bridge\\bridge.cpp", 0x4ad) NewwinsButton((void *)bridgeWindow, 0x75, 0x1aa, 0xa4, 0x1c1,
      resmgr_entry_ptr(g_bridge_transporter_resources, 0), resmgr_entry_ptr(g_bridge_transporter_resources, 1), resmgr_entry_ptr(g_bridge_transporter_resources, 2), (void *)bridge_course_scroll_up);
  *(NewwinsButton **)&g_bridge_course_down_button = new ("..\\bridge\\bridge.cpp", 0x4b8) NewwinsButton((void *)bridgeWindow, 0x75, 0x1c2, 0xa4, 0x1d9,
      resmgr_entry_ptr(g_bridge_transporter_resources, 3), resmgr_entry_ptr(g_bridge_transporter_resources, 4), resmgr_entry_ptr(g_bridge_transporter_resources, 5), (void *)bridge_course_scroll_down);
  if (g_bridge_advice_sprite == 0) {
    *(Sprite **)&g_bridge_advice_sprite = new("..\\bridge\\bridge.cpp",0x4c3) Sprite("advice.spr",1);
  }
  else {
    newwins_sprite_show(g_bridge_advice_sprite);
  }
  adminmnu_set_layer(g_bridge_advice_sprite,1000);
  *(NewwinsWindow **)&g_bridge_row_buttons = new("..\\bridge\\bridge.cpp",0x4c9) NewwinsWindow((void *)bridgeWindow,0xab,0x1a7,0x1d1,0x1b6,0);
  handler.event = WIN_DRAW;
  handler.arg = 0x0;
  handler.callback = (void *)(bridge_draw_course_row);
  newwins_add_item(g_bridge_row_buttons,&handler);
  handler.event = WIN_PRESS;
  handler.arg = 0x0;
  handler.callback = (void *)(bridge_course_select);
  newwins_add_item(g_bridge_row_buttons,&handler);
  *(NewwinsWindow **)&g_bridge_window_a = new("..\\bridge\\bridge.cpp",0x4cd) NewwinsWindow((void *)bridgeWindow,0xab,0x1bb,0x1d1,0x1ca,0);
  handler.event = WIN_DRAW;
  handler.arg = 0x1;
  handler.callback = (void *)(bridge_draw_course_row);
  newwins_add_item(g_bridge_window_a,&handler);
  handler.event = WIN_PRESS;
  handler.arg = 0x1;
  handler.callback = (void *)(bridge_course_select);
  newwins_add_item(g_bridge_window_a,&handler);
  *(NewwinsWindow **)&g_bridge_window_b = new("..\\bridge\\bridge.cpp",0x4d1) NewwinsWindow((void *)bridgeWindow,0xab,0x1cf,0x1d1,0x1de,0);
  handler.event = WIN_DRAW;
  handler.arg = 0x2;
  handler.callback = (void *)(bridge_draw_course_row);
  newwins_add_item(g_bridge_window_b,&handler);
  handler.event = WIN_PRESS;
  handler.arg = 0x2;
  handler.callback = (void *)(bridge_course_select);
  newwins_add_item(g_bridge_window_b,&handler);
  *(NewwinsWindow **)&g_bridge_window_c = new("..\\bridge\\bridge.cpp",0x4d5) NewwinsWindow((void *)bridgeWindow,3,0x183,0x1d2,0x1a0,0);
  handler.event = WIN_DRAW;
  handler.arg = 0x3;
  handler.callback = (void *)(bridge_draw_navigation);
  newwins_add_item(g_bridge_window_c,&handler);
  return;
}

/** @brief Dispatch queued conversations and bridge screen transitions.
 *  @note [dec] DOS STTNG.OVL 0x616d9.
 *  @note Mac TrekGame.ppc reference 0x17951c.
 *  The Mac idle handler calls 0x17951c, where the dispatcher checks the same event byte and pending conversation ID.
 */
undefined4 bridge_dispatch_pending(void)
{
  char event[20];
  char message[20];
  Object *speaker;

  if ((short)g_hail_info != -1) {
    switch (g_hail_state) {
      case 4:
        if (g_bridge_window == 0) {
          return 0;
        }
        event[0] = 10;
        if (g_bridge_viewscreen_frame != 0 && (sprite_get_flags(g_bridge_viewscreen_frame) & 1)) {
          bridge_toggle_viewscreen(g_bridge_view_button, event, 0);
        }
        crt_sprintf(message, "@%d,%d,%d", 0x5f, (int)(short)g_hail_info, *(int *)&g_hail_info >> 16);
        *(short *)&g_hail_info = -1;
        g_hail_state = 0xff;
        speaker = g_hail_target_id != -1 ? (Object *)object_find(g_hail_target_id) : 0;
        talk_dispatch_line(0x5f, speaker, 0, message, 0xffffffff, 0xffffffff, 0xffffffff);
        break;
      case 5:
        if (g_bridge_window == 0) {
          return 0;
        }
        event[0] = 10;
        if (g_bridge_viewscreen_frame == 0 || !(sprite_get_flags(g_bridge_viewscreen_frame) & 1)) {
          bridge_toggle_viewscreen(g_bridge_view_button, event, 0);
        }
        crt_sprintf(message, "@%d,%d,%d", 0x5f, (int)(short)g_hail_info, *(int *)&g_hail_info >> 16);
        *(short *)&g_hail_info = -1;
        g_hail_state = 0xff;
        speaker = g_hail_target_id != -1 ? (Object *)object_find(g_hail_target_id) : 0;
        talk_dispatch_line(0x5f, speaker, 0, message, 0xffffffff, 0xffffffff, 0xffffffff);
        break;
      case 7:
        if ((short)g_hail_info == 99) {
          *(short *)&g_hail_info = -1;
          g_hail_target = g_hail_target_id;
          return 2;
        }
        return 0x102;
      case 8:
        if (g_vmstate->world == -1) {
          g_vmstate->world = 0x5f;
        }
        crt_sprintf(message, "@%d,%d,%d", 0x5f, (int)(short)g_hail_info, *(int *)&g_hail_info >> 16);
        *(short *)&g_hail_info = -1;
        g_hail_state = 0xff;
        speaker = g_hail_target_id != -1 ? (Object *)object_find(g_hail_target_id) : 0;
        talk_dispatch_line(0x5f, speaker, 0, message, 0xffffffff, 0xffffffff, 0xffffffff);
        break;
      case 9:
        g_hail_state = 0xff;
        *(short *)&g_hail_info = -1;
        return 1;
      case 10:
      case 16:
        g_viewscr_trigger_arg = (short)g_hail_info;
        g_hail_state = 0xff;
        *(short *)&g_hail_info = -1;
        return 7;
      case 11:
      case 17:
        g_viewscr_trigger_arg = (short)g_hail_info;
        g_hail_state = 0xff;
        *(short *)&g_hail_info = -1;
        break;
    }
  }
  else {
    switch (g_hail_state) {
      case 10:
      case 16:
        g_viewscr_trigger_arg = (short)g_hail_info;
        g_hail_state = 0xff;
        *(short *)&g_hail_info = -1;
        return 7;
      case 11:
      case 17:
        g_viewscr_trigger_arg = (short)g_hail_info;
        g_hail_state = 0xff;
        *(short *)&g_hail_info = -1;
        break;
    }
  }
  if (g_player_ship != 0) {
    gl_update_ship_power(g_player_ship);
  }
  return 0xffffffff;
}

/** @brief Advance bridge time and dispatch pending screen changes.
 *  @note [dec] DOS STTNG.OVL 0x61ae7.
 *  @note Mac TrekGame.ppc reference 0x1798bc.
 */
uint bridge_tick(undefined4 unusedWindow,undefined4 unusedEvent,int *idleMode)
{
  uint result;
  int mode = *idleMode;
  dbgmenu_tools_memory_sanity_check();
  result = bridge_dispatch_pending();
  if (result != 0xffffffff) {
    return result;
  }
  if (g_bridge_state_flag == 0) {
    g_bridge_state_flag = 1;
    if (g_bridge_music_cur != g_bridge_music_requested) {
      for (int i = 0; i < 3; ++i) {
        *(byte *)((&g_bridge_row_buttons)[i] + 0x14) |= 4;
      }
      g_bridge_music_cur = g_bridge_music_requested;
    }
    if (mode != 1) {
      bridge_on_arrival(&g_bridge_music_state);
      viewscr_refresh();
    }
    ++g_bridge_music_state;
    // Galaxy movement and trigger polling run every 25 bridge ticks.
    if ((int)g_bridge_music_state % 0x19 == 0) {
      if (mode != 1) {
        object_move_in_galaxy();
      }
      if (g_computer_rect_valid != 0) {
        result = 0x104;
      }
      else {
        if (g_bridge_music_state == 0) {
          trigger_tick(0);
        }
        trigger_tick(0);
        if (g_vmstate->screen == 0xfe) {
          result = g_vmstate->f_28 << 8 | 0xfe;
        }
        else {
          result = 0xffffffff;
        }
      }
    }
    g_bridge_state_flag = 0;
  }
  return result;
}

struct BridgeCrewSprite {
  unsigned objectId;
  char *filename;
  unsigned unknown08;
  unsigned unknown0c;
  unsigned animation;
  Sprite *sprite;
};

/** Global bridge crew sprites. [inf] Was Ghidra DAT_00160c20 (DOS 0x160c20). */
#define g_bridge_crew_sprites ((BridgeCrewSprite *)&DAT_00160c20)

/** @brief Create or restart the five bridge crew sprites.
 *  @note [dec] DOS STTNG.OVL 0x61c20.
 *  @note Mac TrekGame.ppc reference 0x179aa8.
 */
void bridge_create_crew_sprites(void)
{
  unsigned i;
  BridgeCrewSprite *crew;
  Sprite *sprite;
  int *object;
  for (i = 0; i < 5; ++i) {
    crew = &g_bridge_crew_sprites[i];
    if (crew->sprite == 0) {
      crew->sprite = new ("..\\bridge\\bridge.cpp", 0x598) Sprite(crew->filename, 1);
      bridge_sprite_set_object(crew->sprite, object_find(crew->objectId));
      *(int *)(newwins_sprite_get_object(crew->sprite) + 0xec) = 1;
    }
    sprite = crew->sprite;
    sprite_set_animation(sprite, 0);
    if ((crt_rand() & 3) == 3 && i == 1) {
      sprite_set_animation(sprite, 5);
    }
    adminmnu_set_layer(sprite, crew->animation);
    newwins_sprite_show(sprite);
    object = object_find(crew->objectId);
    if (object != 0) {
      object[0x3a] = (int)sprite;
    }
  }
  newwins_run_window_events(&g_main_window, 5);
}

/** @brief Run the bridge screen and return the next screen code.
 *  @note [dec] DOS STTNG.OVL 0x61d75.
 *  @note Mac TrekGame.ppc reference 0x179c04.
 */
uint bridge_loop(int toggleViewOnEntry, Object *initialObject)
{
  // Watcom places both locals and constructor temporaries according to declaration order.
  uint result;

  result = 0xfffffffe;
  g_bridge_loop_flag = 0;
  util_heap_check_stub();
  undefined4 handlerId;
  *(NewwinsWindow **)&g_bridge_window = new ("..\\bridge\\bridge.cpp", 0x5c1) NewwinsWindow(&g_main_window, 0, 0, 1, 1, 0);
  *(MrgFile **)&g_bridge_transporter_resources = new ("..\\bridge\\bridge.cpp", 0x5c4) MrgFile("transp.mrg");
  *(MrgFile **)&g_bridge_panel_resources = new ("..\\bridge\\bridge.cpp", 0x5c5) MrgFile("sensor.mrg");
  cpputils_show_picture("bridge.rm", 0x23);
  screen_mark_dirty(0, 0, g_screen_width - 1, g_screen_height - 1);
  *(Sprite **)&g_bridge_right_door = new ("..\\bridge\\bridge.cpp", 0x5cb) Sprite("brdgdoor.spr", 0);
  *(Sprite **)&g_bridge_left_door = new ("..\\bridge\\bridge.cpp", 0x5cc) Sprite("brdgldor.spr", 0);
  undefined4 navigationResult;
  blit_set_transparent_color(0xd);
  bridge_create_controls(g_bridge_window);
  newwins_talk_set_position(0x53, 0x1da, g_bridge_advice_sprite);
  bridge_create_crew_sprites();
  sounds_load_ambient_track("bridgamb.rac", 1, 0, 0x3fff);
  WinHandler handler;
  bridge_on_arrival(&navigationResult);
  astro_journey_tick();
  g_vmstate->screen = -1;
  handler.event = WIN_POLL;
  handler.arg = 0;
  handler.callback = (void *)bridge_tick;
  handlerId = newwins_add_item(g_bridge_window, &handler);
  if (g_bridge_title_sprite != 0) {
    if (sounds_savegame_exists("savegame.idx")) {
      newwins_run_window_events(g_bridge_window, 0);
      newwins_run_window_events(g_bridge_window, 0);
      result = adminmnu_run(1);
      if (result == 0) {
        result = 0xfffffffe;
      }
    }
  }
  if (initialObject != 0) {
    object_perform_action(initialObject, 0, 0, -1, -1, -1);
  }
  if (toggleViewOnEntry != 0) {
    *(byte *)(g_bridge_view_button + 0x14) |= 4;
    bridge_toggle_viewscreen(g_bridge_view_button, (char *)&handler, 0);
  }
  if ((int)result < 0) {
    handler.event = WIN_DRAW;
    result = newwins_run_window_events(g_bridge_window, 2);
  }
  newwins_remove_item(g_bridge_window, handlerId);
  // The main window stays open until any viewscreen session returns.
  delete (Sprite *)g_bridge_right_door;
  delete (Sprite *)g_bridge_left_door;
  if (g_bridge_title_sprite != 0) {
    delete (Sprite *)g_bridge_title_sprite;
    g_bridge_title_sprite = 0;
  }
  do {
  } while (awaycurs_cursor_stack(0) != 0);
  awaycurs_select_cursor(0xffffffff, 0);
  if (result == 2 || result == 0x102) {
    bridge_cleanup_sprites(0);
    for (;;) {
      NewwinsWindow *window = (NewwinsWindow *)newwins_get_child(g_bridge_window);
      if (window == 0) {
        break;
      }
      delete window;
    }
    if (g_bridge_advice_sprite != 0) {
      sprite_hide(g_bridge_advice_sprite);
    }
    result = bridge_viewscreen_session(result == 2 ? (signed char)0 : (signed char)1, g_hail_target);
  }
  sounds_enable_ambient(0);
  delete (MrgFile *)g_bridge_transporter_resources;
  delete (MrgFile *)g_bridge_panel_resources;
  bridge_cleanup_sprites(0);
  newwins_talk_set_position(0xffffffff, 0xffffffff, 0);
  do {
  } while (awaycurs_cursor_stack(0) != 0);
  awaycurs_select_cursor(0xffffffff, 0);
  delete (NewwinsWindow *)g_bridge_window;
  g_bridge_window = 0;
  util_heap_check_stub();
  return result;
}

/** @brief Hide or destroy bridge sprites according to the cleanup mode.
 *  @note [dec] DOS STTNG.OVL 0x6231d.
 *  @note Mac TrekGame.ppc reference 0x17a088.
 */
void bridge_cleanup_sprites(short cleanupMode)
{
  int *crewObject;
  uint crewIndex;

  // Mode 1 releases the objects. Mode 0 also clears the root window when hiding them.
  if ((short)cleanupMode == 1) {
    for (crewIndex = 0; crewIndex < 5; crewIndex = crewIndex + 1) {
      if (g_bridge_crew_sprites[crewIndex].sprite != 0) {
        crewObject = object_find(g_bridge_crew_sprites[crewIndex].objectId);
        if ((crewObject != (int *)0x0) && ((Sprite *)crewObject[0x3a] == g_bridge_crew_sprites[crewIndex].sprite)) {
          crewObject[0x3a] = 0;
          crewObject[0x3b] = -1;
        }
        delete (Sprite *)g_bridge_crew_sprites[crewIndex].sprite;
        g_bridge_crew_sprites[crewIndex].sprite = 0;
      }
    }
    if (g_bridge_viewscreen_frame != 0) {
      delete (Sprite *)g_bridge_viewscreen_frame;
      g_bridge_viewscreen_frame = 0;
    }
    if (g_bridge_viewscan_sprite != 0) {
      delete (Sprite *)g_bridge_viewscan_sprite;
      g_bridge_viewscan_sprite = 0;
    }
    if (g_bridge_viewscreen_image != 0) {
      delete (Sprite *)g_bridge_viewscreen_image;
      g_bridge_viewscreen_image = 0;
    }
    if (g_bridge_advice_sprite != 0) {
      delete (Sprite *)g_bridge_advice_sprite;
      g_bridge_advice_sprite = 0;
    }
    g_bridge_view_animation = 0xffffffff;
  }
  else {
    for (crewIndex = 0; crewIndex < 5; crewIndex = crewIndex + 1) {
      if (g_bridge_crew_sprites[crewIndex].sprite != 0) {
        sprite_hide(g_bridge_crew_sprites[crewIndex].sprite);
      }
    }
    if (g_bridge_viewscreen_frame != 0) {
      sprite_hide(g_bridge_viewscreen_frame);
      sprite_hide(g_bridge_viewscan_sprite);
      sprite_hide(g_bridge_viewscreen_image);
    }
    if (g_bridge_advice_sprite != 0) {
      sprite_hide(g_bridge_advice_sprite);
    }
    if ((short)cleanupMode == 0) {
      newwins_discard_backgrounds(&g_main_window);
    }
  }
  if (g_bridge_sector_cue != 0) {
    sound_free_sample(g_bridge_sector_cue);
    g_bridge_sector_cue = (undefined4)((Menu *)0x0);
  }
  return;
}

extern char * PTR_s_fe090078_vac_00159e2c;
/** @brief Refresh navigation state, sector audio, and the viewscreen on arrival.
 *  @note [dec] DOS STTNG.OVL 0x625c7.
 *  @note Mac TrekGame.ppc reference 0x17a2c4.
 */
void bridge_on_arrival(undefined4 *nextEvent)
{
  int speedSetting;
  int sector;
  char event[20];

  sector = ((int *)g_ast_stat)[5] / 20 + ((int *)g_ast_stat)[6] / 20 * 8 + ((int *)g_ast_stat)[7] / 20 * 64;
  if (sector != g_bridge_current_sector) {
    g_bridge_current_sector = sector;
    universe_mark_sector(g_bridge_current_sector);
    *(byte *)(g_bridge_window_c + 0x14) |= 4;
    int music = universe_sector_music((int)(short)sector);
    if ((short)music != *(short *)((char *)&g_bridge_music_word + 2) || (short)music == 1) {
      astro_pick_remark((int)(short)music, (int)g_bridge_music_word >> 16);
    }
    if ((short)music != *(short *)((char *)&g_bridge_music_word + 2)) {
      *(short *)((char *)&g_bridge_music_word + 2) = (short)music;
      if (g_bridge_sector_cue != 0) {
        sound_free_sample(g_bridge_sector_cue);
        g_bridge_sector_cue = 0;
      }
      if (*(signed char *)(g_ast_stat + 0x23c) == (signed char)'\0') {
        g_bridge_sector_cue = (undefined4)sound_open_stream(0, (&PTR_s_fe090078_vac_00159e2c)[(short)music], (char)0, 0, g_sound_volume);
        if (g_bridge_sector_cue != 0) {
          while (sound_is_playing(g_bridge_sector_cue)) {
            newwins_run_window_events(&g_main_window, 0);
            screen_update_frame();
          }
          sound_free_sample(g_bridge_sector_cue);
          g_bridge_sector_cue = 0;
        }
      }
    }
    if (*(signed char *)(g_ast_stat + 0x23c) != (signed char)'\0') {
      *(char *)(g_ast_stat + 0x23c) = 0;
    }
  }
  speedSetting = ((int *)g_ast_stat)[4];
  if ((*(int *)((char *)&g_bridge_current_sector + 2) >> 16) != speedSetting) {
    *(short *)&g_bridge_speed_word = (short)speedSetting;
    *(byte *)(g_bridge_window_c + 0x14) |= 4;
  }
  if (*(signed char *)(g_ast_stat + 0xc) != (signed char)'\0') {
    if (g_bridge_flag_dc == 0) {
      int *ship = object_find(0x5f0100);
      if (ship != 0) {
        *(short *)(ship + 3) = -1;
      }
      g_viewscr_trigger_arg = 0xffffffff;
    }
    g_bridge_flag_dc = 1;
    if ((int)g_bridge_loop_flag < (int)g_game_clock) {
      *(byte *)(g_bridge_window_c + 0x14) |= 4;
      g_bridge_loop_flag = g_game_clock + 0x246;
      g_bridge_speed_setting = (unsigned short)g_bridge_speed_setting == (unsigned short)0;
      astro_journey_tick();
    }
  }
  else if (g_bridge_flag_dc != 0) {
    g_bridge_flag_dc = 0;
    g_bridge_speed_setting = 0;
    for (int i = 0; i < 4; i++) {
      *(byte *)((&g_bridge_row_buttons)[i] + 0x14) |= 4;
    }
    if (g_bridge_flag_334 != 0) {
      mem_free(g_bridge_flag_334, "..\\bridge\\bridge.cpp", 0x6e2);
      g_bridge_flag_334 = 0;
    }
    if (g_bridge_viewscreen_frame != 0 && (sprite_get_flags(g_bridge_viewscreen_frame) & 1) != 0) {
      event[0] = 3;
      bridge_toggle_viewscreen(g_bridge_view_button, event, 0);
      *nextEvent = 0xffffffff;
    }
  }
}

/** @brief Wait for a time interval while pumping window and sprite updates.
 *  @note [dec] DOS STTNG.OVL 0x628e0.
 *  @note Mac TrekGame.ppc reference 0x17a674.
 */
void bridge_wait_ticks(int seconds)
{
  int ticks;
  int deadline;

  ticks = seconds * 0x123;
  deadline = (int)g_game_clock + ticks;
  while ((int)g_game_clock < deadline) {
    newwins_run_window_events(&g_main_window,0);
    screen_update_frame();
  }
  return;
}

/** @brief Read the sprite data pointer stored at offset 0x40.
 *  @note [dec] DOS STTNG.OVL 0x62b7c.
 */
undefined4 bridge_sprite_get_data(int sprite)
{
  return *(undefined4 *)(sprite + 0x40);
}

/** @brief Attach an object to the sprite at offset 0xa4.
 *  @note [dec] DOS STTNG.OVL 0x62b9c.
 */
void bridge_sprite_set_object(int sprite,Object *object)
{
  *(Object **)(sprite + 0xa4) = object;
  return;
}

/** @brief Reset the sprite field at offset 0x8c to the engine sentinel.
 *  @note [dec] DOS STTNG.OVL 0x62bbc.
 */
void bridge_sprite_clear_field(int sprite)
{
  *(undefined4 *)(sprite + 0x8c) = 0xffffffff;
  return;
}

