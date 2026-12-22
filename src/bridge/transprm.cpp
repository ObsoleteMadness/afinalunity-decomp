/** @file transprm.cpp */

#define NOPROTO_awayteam_sprite_has_path
#define NOPROTO_resmgr_entry_ptr
#define NOPROTO_energize_run_sprite_effect
#define NOPROTO_awaycurs_idle_cursor_timer
#define NOPROTO_transprm_scroll_callback
#define NOPROTO_transprm_take_equipment
#define NOPROTO_transprm_pads_update
#define NOPROTO_transprm_walk_crew
#define NOPROTO_sound_load_sample
#define NOPROTO_transprm_draw_panels
#define NOPROTO_transprm_selection_up
#define NOPROTO_transprm_selection_down
#define NOPROTO_transprm_redraw_destination_slots
#define NOPROTO_transprm_scroll_destinations_up
#define NOPROTO_transprm_scroll_destinations_down
#define NOPROTO_transprm_equipment_clicked
#define NOPROTO_transprm_crew_clicked
#define NOPROTO_transprm_pad_clicked
#define NOPROTO_transprm_destination_clicked
#define NOPROTO_transprm_window_mouse
#define NOPROTO_transprm_energize_bar_mouse
#define NOPROTO_transprm_exit_menu
#define NOPROTO_transprm_map_tick
#define NOPROTO_transprm_map_swallow_click
#define NOPROTO_transprm_toggle_map
#define NOPROTO_transprm_beam_out
#define NOPROTO_transprm_animate_sliders
#define NOPROTO_transporter_room_loop
#define NOPROTO_transprm_sprite_obj

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
#include "newwins.h"
#include "win_handler.h"
#include "sprite.h"
#include "resmgr.h"
extern char *g_text_picard_spt;  /**< DOS 0x161324 */
extern char *g_text_bridge;  /**< DOS 0x161348 */
extern undefined4 g_transp_list_mode;
extern undefined4 g_transporter_crew_sel;
extern undefined4 g_transp_mrg;
extern undefined4 g_transporter_crew_list;
extern undefined4 g_transporter_crew_away;
extern undefined4 g_screen_width;
extern undefined4 g_screen_height;
/** One of the four transporter pad slots (0x20 bytes each, DOS 0x160f80). */
struct TranspPadSlot {
  int crew_obj_id;       /**< +0x00 object ID assigned to this pad (-1 = empty) */
  int pad_state;         /**< +0x04 pad state (-1 = idle) */
  int sprite_ptr;        /**< +0x08 active beam-out sprite handle (0 = none) */
  byte reserved[0x14];   /**< +0x0c..+0x1f */
};
extern TranspPadSlot g_transp_pads[];  /**< DOS 0x160f80: who stands on each transporter pad */

/** Sound volume setting (read by sound_get_volume / shiploop_get_sound_volume). Lives in the INI/options data area. [asm] (DOS 0x102ac4) */
extern undefined4 g_sound_volume;  /**< DOS 0x102ac4 */

/** Main screen window record pumped by newwins_run_window_events (boot legal screen, energize effect, ...). [inf] (DOS 0x18aa44) */
extern undefined1 g_main_window;  /**< DOS 0x18aa44 */

/** Sprite list/manager passed to sprite_update_all. [inf] (DOS 0x20fa10) */
extern undefined1 g_sprite_list;  /**< DOS 0x20fa10 */


/** Frame/state counter of the transporter room animation. [inf] (DOS 0x161314) */
extern undefined4 g_transporter_anim_state;  /**< DOS 0x161314 */

/** Sprite of the transporter room backdrop. [inf] (DOS 0x210a30) */
extern undefined4 g_transporter_sprite;  /**< DOS 0x210a30 */

/** Window/panel record of the transporter control screen. [inf] (DOS 0x210a4c) */
extern undefined4 g_transporter_panel;  /**< DOS 0x210a4c */

/** Destination-list button of the transporter screen. [inf] (DOS 0x210a84) */
extern undefined4 g_transporter_crew_scroll;  /**< DOS 0x210a84 */

/** Which of the source/destination lists is currently active. [inf] (DOS 0x16131c) */
extern undefined4 g_transporter_picked_row;  /**< DOS 0x16131c */

/** Head of the 'beam from' name list (TransporterListNode chain). [inf] (DOS 0x210a90) */
extern undefined4 g_transporter_src_list;  /**< DOS 0x210a90 */

/** Number of entries in the source list. [inf] (DOS 0x210a94) */
extern undefined4 g_transporter_src_count;  /**< DOS 0x210a94 */

/** Scroll offset of the source list. [inf] (DOS 0x210a98) */
extern undefined4 g_transporter_src_scroll;  /**< DOS 0x210a98 */

/** Selected row of the source list. [inf] (DOS 0x210a9c) */
extern undefined4 g_transporter_src_sel;  /**< DOS 0x210a9c */

/** Head of the 'beam to' name list. [inf] (DOS 0x210aa8) */
extern undefined4 g_transporter_dst_list;  /**< DOS 0x210aa8 */

/** Transporter flag set by the trigger 0x7004. [inf] (DOS 0x210ab8) */
extern undefined4 g_transporter_medkit_taken;  /**< DOS 0x210ab8 */

/** Transporter flag set by the trigger 0x7000. [inf] (DOS 0x210abc) */
extern undefined4 g_transporter_medtricorder_taken;  /**< DOS 0x210abc */

/** Value copied into the space environment record at +4 of its sub-record (index 0x29). [inf] (DOS 0x210924) */
extern undefined4 g_sound_click;  /**< DOS 0x210924 */

/** Value copied into the sub-record at +0xc. [inf] (DOS 0x21092c) */
extern undefined4 g_sound_button;  /**< DOS 0x21092c */

/** Sample "level21.mac". [dec] (DOS 0x210938) */
extern undefined4 g_bridge_level21;  /**< DOS 0x210938 */

/** Transporter pad slot table (stride 0x20), field at +0x0: x (hit-test left). [inf] (DOS 0x160f6c) */
extern undefined1 g_pad_slot_left;  /**< DOS 0x160f6c */

/** Transporter pad slot table (stride 0x20), field at +0x4: y (hit-test top). [inf] (DOS 0x160f70) */
extern undefined1 g_pad_slot_top;  /**< DOS 0x160f70 */

/** Transporter pad slot table (stride 0x20), field at +0x8: centre x. [inf] (DOS 0x160f74) */
extern undefined1 g_pad_slot_center_x;  /**< DOS 0x160f74 */

/** Transporter pad slot table (stride 0x20), field at +0xc: centre y. [inf] (DOS 0x160f78) */
extern undefined1 g_pad_slot_center_y;  /**< DOS 0x160f78 */

/** Transporter pad slot table (stride 0x20), field at +0x10: sprite scale, 256ths. [inf] (DOS 0x160f7c) */
extern undefined1 g_pad_slot_scale;  /**< DOS 0x160f7c */


/** Transporter pad slot table (stride 0x20), field at +0x18: occupant crew id. [inf] (DOS 0x160f84) */
extern undefined1 g_pad_slot_occupant;  /**< DOS 0x160f84 */

/** Transporter pad slot table (stride 0x20), field at +0x1c: sprite pointer. [inf] (DOS 0x160f88) */
extern undefined1 g_pad_slot_sprite;  /**< DOS 0x160f88 */

/** Counter of active transporter operations (decremented as they finish). [inf] (DOS 0x210a8c) */
extern undefined4 g_transporter_crew_count;  /**< DOS 0x210a8c */

/** Walk onto the pad: last point, x. [inf] (DOS 0x16103c) */
extern undefined4 g_pad_enter_end_x;  /**< DOS 0x16103c */

/** Walk onto the pad: last point, y. [inf] (DOS 0x161040) */
extern undefined4 g_pad_enter_end_y;  /**< DOS 0x161040 */

/** Walk onto the pad: direction at the fourth point. [inf] (DOS 0x161024) */
extern undefined2 g_pad_enter_step4_direction;  /**< DOS 0x161024 */

/** Walk onto the pad: direction at the fifth point. [inf] (DOS 0x161034) */
extern undefined2 g_pad_enter_step5_direction;  /**< DOS 0x161034 */

/** Walk onto the pad: direction at the last point. [inf] (DOS 0x161044) */
extern undefined2 g_pad_enter_end_direction;  /**< DOS 0x161044 */

/** Scale at the end of the walk onto the pad. [inf] (DOS 0x16104a) */
extern undefined2 g_pad_enter_end_scale;  /**< DOS 0x16104a */

/** Walk onto the pad: fifth point, x. [inf] (DOS 0x16102c) */
extern undefined4 g_pad_enter_step5_x;  /**< DOS 0x16102c */

/** Walk onto the pad: fourth point, x. [inf] (DOS 0x16101c) */
extern undefined4 g_pad_enter_step4_x;  /**< DOS 0x16101c */

/** Walk onto the pad: fifth point, y. [inf] (DOS 0x161030) */
extern undefined4 g_pad_enter_step5_y;  /**< DOS 0x161030 */

/** Walk onto the pad: fourth point, y. [inf] (DOS 0x161020) */
extern undefined4 g_pad_enter_step4_y;  /**< DOS 0x161020 */

/** Walk onto the pad: first of six SpriteWaypoints, x. [inf] (DOS 0x160fec) */
extern undefined4 g_pad_enter_path_x;  /**< DOS 0x160fec */

/** Walk onto the pad: first point, y. [inf] (DOS 0x160ff0) */
extern undefined4 g_pad_enter_path_y;  /**< DOS 0x160ff0 */

/** Walk off the pad: first of four SpriteWaypoints, x. [inf] (DOS 0x16104c) */
extern undefined4 g_pad_exit_path_x;  /**< DOS 0x16104c */

/** Walk off the pad: first point, y. [inf] (DOS 0x161050) */
extern undefined4 g_pad_exit_path_y;  /**< DOS 0x161050 */

/** Scale at the start of the walk off the pad. [inf] (DOS 0x16105a) */
extern undefined2 g_pad_exit_path_scale;  /**< DOS 0x16105a */

/** Walk off the pad: direction at the second point. [inf] (DOS 0x161064) */
extern undefined2 g_pad_exit_step2_direction;  /**< DOS 0x161064 */

/** Non-zero when the transporter room is operational. [inf] (DOS 0x161320) */
extern undefined4 g_transporter_enabled;  /**< DOS 0x161320 */

/** Row top coordinate table (dword per row). [inf] (DOS 0x161280) */
extern undefined1 g_transporter_row_top;  /**< DOS 0x161280 */

/** Row bottom coordinate table (dword per row). [inf] (DOS 0x161284) */
extern undefined1 g_transporter_row_bottom;  /**< DOS 0x161284 */

/** Non-zero while a beam is in progress. [inf] (DOS 0x210a3c) */
extern undefined4 g_transporter_active_flag;  /**< DOS 0x210a3c */

/** Transporter button A (flag +0x15 |= 0x10). [inf] (DOS 0x210a54) */
extern undefined4 g_transporter_selection_up_button;  /**< DOS 0x210a54 */

/** Transporter button B. [inf] (DOS 0x210a58) */
extern undefined4 g_transporter_selection_down_button;  /**< DOS 0x210a58 */

/** Destination slot icon ids (dword per column). [inf] (DOS 0x161298) */
extern undefined1 g_transporter_dst_icon_ids;  /**< DOS 0x161298 */

/** Destination slot icon Y positions (dword per column). [inf] (DOS 0x16129c) */
extern undefined1 g_transporter_dst_icon_y;  /**< DOS 0x16129c */

/** Transporter button C. [inf] (DOS 0x210a5c) */
extern undefined4 g_transporter_destinations_up_button;  /**< DOS 0x210a5c */

/** Transporter button D. [inf] (DOS 0x210a60) */
extern undefined4 g_transporter_destinations_down_button;  /**< DOS 0x210a60 */

/** Game clock of the last click on pad area A (debounce 0x7d ticks). [inf] (DOS 0x210ac0) */
extern undefined4 g_transporter_equipment_click_time;  /**< DOS 0x210ac0 */

/** Set to 1 when a transporter click is waiting to be handled. [inf] (DOS 0x210ab0) */
extern char g_transporter_click_pending;  /**< DOS 0x210ab0 */

/** Mouse X of the pending click (word). [inf] (DOS 0x210ab2) */
extern short g_transporter_click_x;  /**< DOS 0x210ab2 */

/** Mouse Y of the pending click (word). [inf] (DOS 0x210ab4) */
extern short g_transporter_click_y;  /**< DOS 0x210ab4 */

/** Cleared when a click has been processed. [inf] (DOS 0x210a7c) */
extern undefined4 g_transporter_click_handled;  /**< DOS 0x210a7c */

/** Game clock of the last click on area B. [inf] (DOS 0x210ac4) */
extern undefined4 g_transporter_crew_click_time;  /**< DOS 0x210ac4 */

/** Per-crew voice id table used for the "fe09%04x.vac" file name. [inf] (DOS 0x16125c) */
extern undefined1 g_transporter_crew_voice_ids;  /**< DOS 0x16125c */

/** Game clock of the last click on area C. [inf] (DOS 0x210ac8) */
extern undefined4 g_transporter_pad_click_time;  /**< DOS 0x210ac8 */

/** Hit-test left edge table (dword per area). [inf] (DOS 0x1612ac) */
extern undefined4 g_transporter_hit_left;  /**< DOS 0x1612ac */

/** Hit-test right edge table (dword per area). [inf] (DOS 0x1612b0) */
extern undefined4 g_transporter_hit_right;  /**< DOS 0x1612b0 */

/** Game clock of the last click on area D. [inf] (DOS 0x210acc) */
extern undefined4 g_transporter_destination_click_time;  /**< DOS 0x210acc */

/** Pad area window (position at +0x1e/+0x20). [inf] (DOS 0x210a50) */
extern undefined4 g_transporter_pad_window;  /**< DOS 0x210a50 */

/** Selected item id word (-1 = none, top word compared). [inf] (DOS 0x2109dc) */
extern undefined4 g_transporter_selected_id;  /**< DOS 0x2109dc */

/** Non-zero when an item is selected. [inf] (DOS 0x210a40) */
extern undefined4 g_transporter_selection_valid;  /**< DOS 0x210a40 */

/** Sound handle A tested by sprite_get_flags. [inf] (DOS 0x210a38) */
extern undefined4 g_transporter_blip_sprite;  /**< DOS 0x210a38 */

/** Sound handle B tested by sprite_get_flags. [inf] (DOS 0x210a24) */
extern undefined4 g_transporter_map_sprite;  /**< DOS 0x210a24 */

/** Deadline of the next animation step. [inf] (DOS 0x210ad0) */
extern undefined4 g_transporter_anim_deadline;  /**< DOS 0x210ad0 */

/** Source slot position. [inf] (DOS 0x210a64) */
extern undefined4 g_transporter_src_pos;  /**< DOS 0x210a64 */

/** Source slot target position. [inf] (DOS 0x210a68) */
extern undefined4 g_transporter_src_target;  /**< DOS 0x210a68 */

/** Source slot sprite. [inf] (DOS 0x210a34) */
extern undefined4 g_transporter_src_sprite;  /**< DOS 0x210a34 */

/** Slot position table (top word compared). [inf] (DOS 0x1612c0) */
extern undefined4 g_transporter_slot_pos_table;  /**< DOS 0x1612c0 */

/** Transporter animation flag A. [inf] (DOS 0x210a74) */
extern undefined4 g_transporter_src_marker_arrived;  /**< DOS 0x210a74 */

/** Transporter animation flag B. [inf] (DOS 0x210a78) */
extern undefined4 g_transporter_dst_marker_arrived;  /**< DOS 0x210a78 */

/** Destination slot position. [inf] (DOS 0x210a6c) */
extern undefined4 g_transporter_dst_pos;  /**< DOS 0x210a6c */

/** Destination slot target position. [inf] (DOS 0x210a70) */
extern undefined4 g_transporter_dst_target;  /**< DOS 0x210a70 */

/** Destination slot sprite. [inf] (DOS 0x210a28) */
extern undefined4 g_transporter_dst_sprite;  /**< DOS 0x210a28 */

/** Looping transporter sound handle. [inf] (DOS 0x1612ec) */
extern undefined4 g_transporter_loop_sound;  /**< DOS 0x1612ec */

/** Per-world position table (dword per world; top word used). [inf] (DOS 0x1612be) */
extern undefined1 g_transporter_world_pos_table;  /**< DOS 0x1612be */

/** Label window A (position at +0x1e/+0x20). [inf] (DOS 0x210a44) */
extern undefined4 g_transporter_map_left_button;  /**< DOS 0x210a44 */

/** Label window B. [inf] (DOS 0x210a48) */
extern undefined4 g_transporter_map_right_button;  /**< DOS 0x210a48 */

/** Room door button record. [inf] (DOS 0x210a2c) */
extern undefined4 g_transporter_room_door;  /**< DOS 0x210a2c */

/** Transporter state flag tested by transprm_animate_sliders. [inf] (DOS 0x161310) */
extern undefined4 g_transporter_slider_sound;  /**< DOS 0x161310 */

/** Name buffer of the selected crew member. [inf] (DOS 0x2109e0) */
extern undefined1 g_transporter_name_buf;  /**< DOS 0x2109e0 */
int awayteam_sprite_has_path(...);
undefined4 *sound_load_sample(char *name, char decode, signed char loop);   /**< DOS 0x21f54 */
int resmgr_entry_ptr(int archive, short index);
void energize_run_sprite_effect(int *sprites, int count, char beam_out, code *callback, char effect);
void awaycurs_idle_cursor_timer(char enable);
int transprm_scroll_callback(undefined4 window, undefined4 event_unused, undefined4 user_data);
void transprm_take_equipment(void);

extern int g_transporter_dst_scroll; /**< DOS 0x210aa0. First visible slot in the transporter destination list. */
extern int g_transporter_dst_count; /**< DOS 0x210aa4. Number of transporter destinations. */

int crt_sprintf(...);
int crt_abs(...);
void transprm_pads_update(void);
void transprm_walk_crew(int slot, char entering);
undefined4 transprm_draw_panels(void);
undefined4 transprm_selection_up(void);
undefined4 transprm_selection_down(void);
void transprm_redraw_destination_slots(void);
undefined4 transprm_scroll_destinations_up(void);
undefined4 transprm_scroll_destinations_down(void);
undefined4 transprm_equipment_clicked(undefined4 window, int control, int event);
undefined4 transprm_crew_clicked(undefined4 window, int control, int event);
undefined4 transprm_pad_clicked(undefined4 window, int control, int event);
undefined4 transprm_destination_clicked(undefined4 window, undefined4 control, int event);
int transprm_window_mouse(undefined4 window,WinHandler *handler,int mouse);
undefined4 transprm_energize_bar_mouse(undefined4 window,undefined1 *control,int event);
int transprm_exit_menu(void);
undefined4 transprm_map_tick(int tick_speech,undefined4 unused_a,undefined4 unused_b);
undefined4 transprm_map_swallow_click(void);
undefined4 transprm_toggle_map(int play_click,int control,undefined4 unused_event);
void transprm_beam_out(void);
void transprm_animate_sliders(void);
int transporter_room_loop(void);
void transprm_sprite_obj(void);

#ifndef HAVE_NEW_sprite
#define HAVE_NEW_sprite 1
struct NEW_sprite { char pad[184]; NEW_sprite(...); };
#endif

/** @brief Assigns a crew member from the available list onto a transporter pad slot and spawns their sprite.
 *  @note [asm] DOS VA 0x6659e, 492 bytes. */
void transprm_pad_assign_crew(undefined4 list_index, int pad_slot)
{
  void *list_node;
  Menu *crew_entry;
  Menu *copied_node;

  g_transporter_crew_count = (int)g_transporter_crew_count - 1;
  list_node = (void *)lists_nth(g_transporter_crew_list, list_index);
  crew_entry = *(Menu **)list_node;
  copied_node = (Menu *)lists_copy_node((Menu *)lists_find_node(g_transporter_crew_list, (Object *)crew_entry));
  g_transporter_crew_away = lists_concat(g_transporter_crew_away, copied_node);
  g_transporter_crew_list = (undefined4)((Menu *)lists_remove(g_transporter_crew_list, crew_entry));
  if ((int)g_transporter_crew_count <= (int)g_transporter_crew_scroll + 4) {
    g_transporter_crew_scroll = (int)g_transporter_crew_count - 5;
  }
  if ((int)g_transporter_crew_sel >= (int)g_transporter_crew_count) {
    g_transporter_crew_sel = (int)g_transporter_crew_count - 1;
  }
  *(undefined4 *)((undefined1 *)g_transp_pads + pad_slot * 0x20) = *(undefined4 *)crew_entry;
  if (g_vmstate->beamWorld != 6) {
    *(int **)(&g_pad_slot_sprite + pad_slot * 0x20) =
        (int *)new("..\\bridge\\transprm.cpp", 0x259) NEW_sprite((&g_text_picard_spt)[*(int *)crew_entry], 1);
    bridge_sprite_set_object(*(undefined4 *)(&g_pad_slot_sprite + pad_slot * 0x20), (Object *)crew_entry);
    sprite_place(*(undefined4 *)(&g_pad_slot_sprite + pad_slot * 0x20),
                 *(undefined4 *)(&g_pad_slot_center_x + pad_slot * 0x20),
                 *(undefined4 *)(&g_pad_slot_center_y + pad_slot * 0x20), 0);
    sprite_set_scale(*(undefined4 *)(&g_pad_slot_sprite + pad_slot * 0x20),
                 *(undefined4 *)(&g_pad_slot_scale + pad_slot * 0x20));
    sprite_set_animation(*(undefined4 *)(&g_pad_slot_sprite + pad_slot * 0x20), 0x18);
  }
  if (*(int *)crew_entry == 5) {
    if (g_transporter_medkit_taken == 0) {
      speeches_item_take_by_id(0x7004);
    }
    if (g_transporter_medtricorder_taken == 0) {
      speeches_item_take_by_id(0x7000);
    }
  }
  *(byte *)(g_transporter_panel + 0x14) |= 2;
}

/** @brief Removes a crew member from a transporter pad slot, destroys their sprite, and returns them to the crew list.
 *  @note [asm] DOS VA 0x6678a, 363 bytes. */
void transprm_pad_clear(int pad_slot)
{
  Menu *node;
  Menu *copied_node;
  int *crew_entry;
  int search_id;

  copied_node = (Menu *)0;
  g_transporter_crew_count = (int)g_transporter_crew_count + 1;
  search_id = (*(int *)((undefined1 *)g_transp_pads + pad_slot * 0x20) == -1)
                  ? *(int *)(&g_pad_slot_occupant + pad_slot * 0x20)
                  : *(int *)((undefined1 *)g_transp_pads + pad_slot * 0x20);
  for (node = (Menu *)g_transporter_crew_away; node != (Menu *)0; node = *(Menu **)((char *)node + 8)) {
    crew_entry = *(int **)node;
    if (*crew_entry == search_id) {
      copied_node = node;
      break;
    }
  }
  copied_node = (Menu *)lists_copy_node(node);
  g_transporter_crew_list = lists_concat(g_transporter_crew_list, copied_node);
  g_transporter_crew_away = (undefined4)((Menu *)lists_remove(g_transporter_crew_away, crew_entry));
  *(undefined4 *)(&g_pad_slot_occupant + pad_slot * 0x20) = 0xffffffff;
  *(undefined4 *)((undefined1 *)g_transp_pads + pad_slot * 0x20) = 0xffffffff;
  delete *(Sprite **)(&g_pad_slot_sprite + pad_slot * 0x20);
  *(undefined4 *)(&g_pad_slot_sprite + pad_slot * 0x20) = 0;
  if (*crew_entry == 5) {
    if (g_transporter_medkit_taken == 0) {
      speeches_item_return_by_id(0x7004);
    }
    if (g_transporter_medtricorder_taken == 0) {
      speeches_item_return_by_id(0x7000);
    }
  }
  *(byte *)(g_transporter_panel + 0x14) |= 2;
}

/** @brief Polls all four transporter pad slots to finalize walk-off removals or settle idle pad animations.
 *  @note [asm] DOS VA 0x668f5, 160 bytes. */
void transprm_pads_update(void)
{
  int pad_slot;

  for (pad_slot = 0; pad_slot < 4; ++pad_slot) {
    if (*(int *)((undefined1 *)g_transp_pads + pad_slot * 0x20) == -1) {
      if (*(int *)(&g_pad_slot_sprite + pad_slot * 0x20) != 0) {
        if (awayteam_sprite_has_path(*(undefined4 *)(&g_pad_slot_sprite + pad_slot * 0x20)) == 0) {
          transprm_pad_clear(pad_slot);
        }
      }
    } else {
      if (awayteam_sprite_has_path(*(undefined4 *)(&g_pad_slot_sprite + pad_slot * 0x20)) == 0) {
        sprite_set_animation(*(undefined4 *)(&g_pad_slot_sprite + pad_slot * 0x20), 0x18);
      }
    }
  }
}

/** @brief Walks a crew sprite onto or off a transporter pad slot along a waypoint path.
 *  @note [asm] DOS VA 0x66995, 584 bytes. */
void transprm_walk_crew(int slot, char entering)
{
  undefined4 pad_sprite;

  pad_sprite = *(undefined4 *)(&g_pad_slot_sprite + slot * 0x20);
  if (entering != '\0') {
    g_pad_enter_end_x = *(int *)(&g_pad_slot_center_x + slot * 0x20);
    g_pad_enter_end_y = *(int *)(&g_pad_slot_center_y + slot * 0x20);
    switch (slot) {
    case 0:
      g_pad_enter_step4_direction = 0;
      g_pad_enter_step5_direction = 9;
      g_pad_enter_end_direction = 9;
      break;
    case 1:
      g_pad_enter_step4_direction = 3;
      g_pad_enter_step5_direction = 3;
      g_pad_enter_end_direction = 3;
      break;
    case 2:
      g_pad_enter_step4_direction = 0;
      g_pad_enter_step5_direction = 9;
      g_pad_enter_end_direction = 9;
      break;
    case 3:
      g_pad_enter_step4_direction = 3;
      g_pad_enter_step5_direction = 3;
      g_pad_enter_end_direction = 3;
      break;
    }
    g_pad_enter_end_scale = (short)(short)(byte)(&g_pad_slot_scale)[slot * 0x20];
    g_pad_enter_step5_x = ((int)g_pad_enter_end_x - (int)g_pad_enter_step4_x) / 2 + (int)g_pad_enter_step4_x;
    g_pad_enter_step5_y = ((int)g_pad_enter_end_y - (int)g_pad_enter_step4_y) / 2 + (int)g_pad_enter_step4_y - 5;
    sprite_place(pad_sprite, g_pad_enter_path_x, g_pad_enter_path_y, 0);
    speeches_transporter_open();
    newwins_sprite_show(pad_sprite);
    sprite_set_path(pad_sprite, 6, &g_pad_enter_path_x, 0);
  } else {
    newwins_sprite_show(pad_sprite);
    sprite_set_animation(pad_sprite, 0);
    g_pad_exit_path_x = *(undefined4 *)(&g_pad_slot_center_x + slot * 0x20);
    g_pad_exit_path_y = *(undefined4 *)(&g_pad_slot_center_y + slot * 0x20);
    g_pad_exit_path_scale = (ushort)(byte)(&g_pad_slot_scale)[slot * 0x20];
    if (slot == 1 || slot == 3) {
      g_pad_exit_step2_direction = 9;
    } else {
      g_pad_exit_step2_direction = 3;
    }
    sprite_place(pad_sprite, g_pad_exit_path_x, g_pad_exit_path_y, 0);
    sprite_set_path(pad_sprite, 4, &g_pad_exit_path_x, 0);
  }
  sprite_set_path_callback(pad_sprite, 0, transprm_pads_update);
}

/** @brief Redraws the transporter room equipment and crew roster panels, portrait preview, and scroll buttons.
 *  @note [asm] DOS VA 0x66bdd, 1080 bytes. */
undefined4 transprm_draw_panels(void)
{
  int preview_sprite;
  int row;
  int *list_node;

  if (g_transporter_enabled != 0) {
    return 0xffffffff;
  }
  screen_save_text_state();
  cpputils_fill_rect(0xcf, 0x126, 0x104, 0x159, 0x80);
  screen_mark_dirty(0xcf, 0x126, 0x104, 0x159);
  for (row = 0; row < 5; ++row) {
    cpputils_fill_rect(0x32, *(undefined4 *)(&g_transporter_row_top + row * 4), 199,
                       *(int *)(&g_transporter_row_bottom + row * 4) - 2, 0x80);
    if (row < (int)g_transporter_src_count) {
      if ((int)g_transporter_src_scroll + row == (int)g_transporter_src_sel && g_transp_list_mode == 0x32) {
        list_node = (int *)lists_nth(g_transporter_src_list, (int)g_transporter_src_scroll + row);
        if (list_node != (int *)0) {
          preview_sprite = list_node[1];
          if (preview_sprite != 0) {
            sprite_place(preview_sprite, 0xeb, 0x159, 0);
            if (g_transporter_active_flag != 0) {
              sprite_hide(g_transporter_active_flag);
            }
            newwins_sprite_show(preview_sprite);
            g_transporter_active_flag = preview_sprite;
          }
        }
        screen_select_font(3);
      } else {
        screen_select_font(2);
      }
      screen_draw_text(0x37, *(int *)(&g_transporter_row_top + row * 4) + 5,
                     (Menu *)transprm_equipment_name((int)g_transporter_src_scroll + row));
    }
  }
  for (row = 0; row < 5; ++row) {
    cpputils_fill_rect(0x10b, *(undefined4 *)(&g_transporter_row_top + row * 4), 0x1a0,
                       *(int *)(&g_transporter_row_bottom + row * 4) - 2, 0x80);
    if (row < (int)g_transporter_crew_count) {
      if ((int)g_transporter_crew_scroll + row == (int)g_transporter_crew_sel && g_transp_list_mode == 0x10b) {
        list_node = (int *)lists_nth(g_transporter_crew_list, (int)g_transporter_crew_scroll + row);
        if (list_node != (int *)0) {
          int crew_record = list_node[0];
          preview_sprite = list_node[1];
          if (preview_sprite != 0) {
            sprite_place(preview_sprite, 0xe7, 0x159, 0);
            if (g_transporter_active_flag != 0) {
              sprite_hide(g_transporter_active_flag);
            }
            newwins_sprite_show(preview_sprite);
            g_transporter_active_flag = preview_sprite;
            awayteam_draw_health_bar(0xff, 0x126,
                           ((*(int *)(*(int *)(crew_record + 0x44) + 4) >> 0x18) * 100) /
                               (*(int *)(*(int *)(crew_record + 0x44) + 3) >> 0x18),
                           ((*(int *)(*(int *)(crew_record + 0x44) + 6) >> 0x18) * 100) /
                               (*(int *)(*(int *)(crew_record + 0x44) + 3) >> 0x18));
          }
        }
        screen_select_font(3);
      } else {
        screen_select_font(2);
      }
      screen_draw_text(0x110, *(int *)(&g_transporter_row_top + row * 4) + 5,
                     (Menu *)transprm_crew_name((int)g_transporter_crew_scroll + row));
    }
  }
  if (g_transp_list_mode == 0x10b) {
    if (g_transporter_crew_sel == 0) {
      *(byte *)(g_transporter_selection_up_button + 0x15) |= 0x10;
      if ((int)g_transporter_crew_count <= 1) {
        *(byte *)(g_transporter_selection_down_button + 0x15) |= 0x10;
      } else {
        *(byte *)(g_transporter_selection_down_button + 0x15) &= 0xef;
      }
    } else {
      *(byte *)(g_transporter_selection_up_button + 0x15) &= 0xef;
      if ((int)g_transporter_crew_count - 1 == (int)g_transporter_crew_sel) {
        *(byte *)(g_transporter_selection_down_button + 0x15) |= 0x10;
      } else {
        *(byte *)(g_transporter_selection_down_button + 0x15) &= 0xef;
      }
    }
  } else if (g_transporter_src_sel == 0) {
    *(byte *)(g_transporter_selection_up_button + 0x15) |= 0x10;
    if ((int)g_transporter_src_count <= 1) {
      *(byte *)(g_transporter_selection_down_button + 0x15) |= 0x10;
    } else {
      *(byte *)(g_transporter_selection_down_button + 0x15) &= 0xef;
    }
  } else {
    *(byte *)(g_transporter_selection_up_button + 0x15) &= 0xef;
    if ((int)g_transporter_src_count - 1 == (int)g_transporter_src_sel) {
      *(byte *)(g_transporter_selection_down_button + 0x15) |= 0x10;
    } else {
      *(byte *)(g_transporter_selection_down_button + 0x15) &= 0xef;
    }
  }
  *(byte *)(g_transporter_selection_up_button + 0x14) |= 4;
  *(byte *)(g_transporter_selection_down_button + 0x14) |= 4;
  screen_mark_dirty(0x32, 300, 0x1a1, 0x19e);
  screen_update_frame();
  screen_restore_text_state();
  return 0xffffffff;
}

/** @brief Moves the selection up one item in the active transporter crew or equipment list.
 *  @note [asm] DOS VA 0x67015, 227 bytes. */
undefined4 transprm_selection_up(void)
{
  int click_sound;

  click_sound = 0;
  if (g_transp_list_mode == 0x10b) {
    if (g_transporter_crew_sel == g_transporter_crew_scroll) {
      if ((int)g_transporter_crew_scroll > 0) {
        click_sound = g_sound_button;
        g_transporter_crew_sel = (int)g_transporter_crew_sel - 1;
        g_transporter_crew_scroll = (int)g_transporter_crew_scroll - 1;
      }
    } else {
      click_sound = g_sound_button;
      g_transporter_crew_sel = (int)g_transporter_crew_sel - 1;
    }
  } else {
    if (g_transporter_src_count == 0) {
      g_transp_list_mode = 0x10b;
      return 0xfffffffe;
    }
    if (g_transporter_src_sel == g_transporter_src_scroll) {
      if ((int)g_transporter_src_scroll > 0) {
        click_sound = g_sound_button;
        g_transporter_src_sel = (int)g_transporter_src_sel - 1;
        g_transporter_src_scroll = (int)g_transporter_src_scroll - 1;
      }
    } else {
      click_sound = g_sound_button;
      g_transporter_src_sel = (int)g_transporter_src_sel - 1;
    }
  }
  if (click_sound != 0) {
    sound_play(click_sound, sound_get_volume());
  }
  *(byte *)(g_transporter_panel + 0x14) |= 2;
  return 0xfffffffe;
}

/** @brief Moves the selection down one item in the active transporter crew or equipment list.
 *  @note [asm] DOS VA 0x670f8, 277 bytes. */
undefined4 transprm_selection_down(void)
{
  int click_sound;

  click_sound = 0;
  if (g_transp_list_mode == 0x10b) {
    if ((int)g_transporter_crew_scroll + 4 == (int)g_transporter_crew_sel) {
      if ((int)g_transporter_crew_sel < (int)g_transporter_crew_count - 1) {
        click_sound = g_sound_button;
        g_transporter_crew_sel = (int)g_transporter_crew_sel + 1;
        g_transporter_crew_scroll = (int)g_transporter_crew_scroll + 1;
      }
    } else if ((int)g_transporter_crew_sel < (int)g_transporter_crew_count - 1) {
      click_sound = g_sound_button;
      g_transporter_crew_sel = (int)g_transporter_crew_sel + 1;
    }
  } else {
    if (g_transporter_src_count == 0) {
      g_transp_list_mode = 0x10b;
      return 0xfffffffe;
    }
    if ((int)g_transporter_src_scroll + 4 == (int)g_transporter_src_sel) {
      if ((int)g_transporter_src_sel < (int)g_transporter_src_count - 1) {
        click_sound = g_sound_button;
        g_transporter_src_sel = (int)g_transporter_src_sel + 1;
        g_transporter_src_scroll = (int)g_transporter_src_scroll + 1;
      }
    } else if ((int)g_transporter_src_sel < (int)g_transporter_src_count - 1) {
      click_sound = g_sound_button;
      g_transporter_src_sel = (int)g_transporter_src_sel + 1;
    }
  }
  if (click_sound != 0) {
    sound_play(click_sound, sound_get_volume());
  }
  *(byte *)(g_transporter_panel + 0x14) |= 2;
  return 0xfffffffe;
}

/** @brief Redraws the visible transporter destination slots and updates their scroll button states.
 *  @note [asm] DOS VA 0x6720d, 427 bytes. */
void transprm_redraw_destination_slots(void)
{
  int icon_sprite;
  int node;
  int slot_idx;
  int col;
  int skipped;

  node = g_transporter_dst_list;
  skipped = 0;
  if (g_transporter_dst_count != 0) {
    while (skipped < g_transporter_dst_scroll) {
      sprite_hide(*(undefined4 *)(node + 4));
      node = *(int *)(node + 8);
      skipped++;
    }
  }
  col = 0;
  for (slot_idx = 0; slot_idx < 8; ++slot_idx, ++col) {
    if (slot_idx == 4) {
      col = 5;
    }
    screen_draw_image(*(undefined4 *)(&g_transporter_dst_icon_ids + col * 4), 0x1a8, resmgr_entry_ptr(g_transp_mrg, 0xd));
    screen_mark_dirty(*(undefined4 *)(&g_transporter_dst_icon_ids + col * 4), 0x1a8,
                                *(undefined4 *)(&g_transporter_dst_icon_y + col * 4), 0x1d8);
    if (node != 0) {
      icon_sprite = *(int *)(node + 4);
      if (icon_sprite != 0) {
        sprite_place(icon_sprite, *(int *)(&g_transporter_dst_icon_ids + col * 4) + 0x1a, 0x1d8, 0);
        newwins_sprite_show(icon_sprite);
      }
      node = *(int *)(node + 8);
    }
  }
  while (node != 0) {
    icon_sprite = *(int *)(node + 4);
    if (icon_sprite != 0) {
      sprite_hide(icon_sprite);
    }
    node = *(int *)(node + 8);
  }
  if (g_transporter_dst_scroll == 0) {
    *(byte *)(g_transporter_destinations_up_button + 0x15) |= 0x10;
  } else {
    *(byte *)(g_transporter_destinations_up_button + 0x15) &= 0xef;
  }
  if (g_transporter_dst_scroll >= g_transporter_dst_count - 8) {
    *(byte *)(g_transporter_destinations_down_button + 0x15) |= 0x10;
  } else {
    *(byte *)(g_transporter_destinations_down_button + 0x15) &= 0xef;
  }
  *(byte *)(g_transporter_destinations_up_button + 0x14) |= 4;
  *(byte *)(g_transporter_destinations_down_button + 0x14) |= 4;
}

/** @brief Scrolls the transporter destination list up one slot.
 *  @note DOS VA 0x673b8, 69 bytes. */
undefined4 transprm_scroll_destinations_up(void)

{
  
  if (0 < g_transporter_dst_scroll) {
    sound_play(g_sound_button,sound_get_volume());
    g_transporter_dst_scroll = g_transporter_dst_scroll + -1;
    transprm_redraw_destination_slots();
  }
  return 0xffffffff;
}

/** @brief Scrolls the transporter destination list down one slot when more slots remain.
 *  @note DOS VA 0x673fd, 76 bytes. */
undefined4 transprm_scroll_destinations_down(void)

{
  
  if (g_transporter_dst_scroll < g_transporter_dst_count + -8) {
    sound_play(g_sound_button,sound_get_volume());
    g_transporter_dst_scroll = g_transporter_dst_scroll + 1;
    transprm_redraw_destination_slots();
  }
  return 0xffffffff;
}

/** @brief Handles clicks and double-clicks on an equipment row in the transporter room.
 *  @note [asm] DOS VA 0x67449, 288 bytes. */
undefined4 transprm_equipment_clicked(undefined4 window, int control, int event)
{
  int mouse_event;

  mouse_event = event;
  if (*(int *)(control + 0xc) >= (int)g_transporter_src_count) {
    return 0xffffffff;
  }
  sound_play(g_sound_click, sound_get_volume());
  if (g_transp_list_mode != 0x32) {
    g_transp_list_mode = 0x32;
  }
  if ((int)(g_game_clock - g_transporter_equipment_click_time) < 0x7d) {
    if (g_transporter_src_count != 0) {
      speeches_item_take((int)g_transporter_src_scroll + *(int *)(control + 0xc), 0);
    }
    g_transporter_equipment_click_time = -1;
    return 0xfffffffe;
  }
  if ((int)g_transporter_src_scroll + *(int *)(control + 0xc) < (int)g_transporter_src_count) {
    (*(int *)&g_transporter_src_sel) = g_transporter_src_scroll + *(int *)(control + 0xc);
  }
  g_transporter_click_pending = 1;
  *(byte *)(g_transporter_panel + 0x14) |= 2;
  (*(int *)&g_transporter_picked_row) = g_transporter_src_scroll + *(int *)(control + 0xc);
  g_transporter_click_x = *(ushort *)(mouse_event + 0xc);
  g_transporter_click_y = *(undefined2 *)(mouse_event + 0x10);
  g_transporter_click_handled = 0;
  g_transporter_equipment_click_time = g_game_clock;
  return 0xffffffff;
}

/** @brief Handles clicks and double-clicks on a crew row in the transporter room, assigning double-clicked crew to an open pad.
 *  @note [asm] DOS VA 0x67569, 470 bytes. */
undefined4 transprm_crew_clicked(undefined4 window, int control, int event)
{
  int mouse_event;

  mouse_event = event;
  if (*(int *)(control + 0xc) >= (int)g_transporter_crew_count) {
    return 0xffffffff;
  }
  sound_play((*(unsigned *)&g_sound_click), sound_get_volume());
  if (g_transp_list_mode != 0x10b) {
    g_transp_list_mode = 0x10b;
  }
  if ((int)(g_game_clock - g_transporter_crew_click_time) < 0x7d) {
    if (g_transporter_crew_count != 0) {
      for (int pad_slot = 0; pad_slot < 4; ++pad_slot) {
        int *crew_entry;
        int crew_id;

        if (*(int *)((undefined1 *)g_transp_pads + pad_slot * 0x20) == -1 &&
            *(int *)(&g_pad_slot_occupant + pad_slot * 0x20) == -1) {
          undefined4 *list_node;
          int crew_index;
          char voice_file[20];

          crew_index = (int)g_transporter_crew_scroll + *(int *)(control + 0xc);
          list_node = (undefined4 *)lists_nth(g_transporter_crew_list, crew_index);
          crew_entry = (int *)*list_node;
          crew_id = *crew_entry;
          crt_sprintf(voice_file, "fe09%04x.vac", *(undefined4 *)(&g_transporter_crew_voice_ids + crew_id * 4));
          voice_play(voice_file, 1);
          transprm_pad_assign_crew(crew_index, pad_slot);
          transprm_walk_crew(pad_slot, 1);
          break;
        }
      }
    }
    g_transporter_crew_click_time = -1;
    return 0xffffffff;
  }
  if ((int)g_transporter_crew_scroll + *(int *)(control + 0xc) < (int)g_transporter_crew_count) {
    (*(int *)&g_transporter_crew_sel) = g_transporter_crew_scroll + *(int * )(control + 0xc);
  }
  g_transporter_click_pending = 0;
  *(byte *)(g_transporter_panel + 0x14) |= 2;
  (*(int *)&g_transporter_picked_row) = g_transporter_crew_scroll + *(int * )(control + 0xc);
  g_transporter_click_x = *(ushort *)(mouse_event + 0xc);
  g_transporter_click_y = *(undefined2 *)(mouse_event + 0x10);
  g_transporter_click_handled = 0;
  g_transporter_crew_click_time = g_game_clock;
  return 0xffffffff;
}

/** active list panel (0x10b = crew, 0x32 = equipment). (DOS 0x161318) */
extern undefined4 g_transp_list_mode;  /**< DOS 0x161318: active list panel (0x10b = crew, 0x32 = equipment) */
/** Destination-list button of the transporter screen. [inf] (DOS 0x210a84) */

/** crew list scroll end index. (DOS 0x210a88) */
extern undefined4 g_transporter_crew_sel;  /**< DOS 0x210a88: crew list scroll end index */
/** Scroll offset of the source list. [inf] (DOS 0x210a98) */

/** Selected row of the source list. [inf] (DOS 0x210a9c) */


enum {
  TRANSP_PANEL_CREW      = 0x10b,
  TRANSP_PANEL_EQUIPMENT = 0x32
};
/** @brief Transporter list scroll callback: computes the visible span for the active panel
 *  (crew = 0x10b, equipment = 0x32) and forwards to transprm_crew_clicked or transprm_equipment_clicked.
 *  @return Callback result, or -2 if no recognized list panel is active.
 *  @note [asm] DOS VA 0x6773f, 128 bytes. */
int transprm_scroll_callback(undefined4 window, undefined4 event_unused, undefined4 user_data)

{
  {
    // The scroll callbacks read the visible row span at offset 12.
    struct ScrollEvent {
      int reserved[3];
      int visible_span;
      int reserved_tail;
    } scroll_event;
    if (g_transp_list_mode == TRANSP_PANEL_CREW) {
      scroll_event.visible_span = g_transporter_crew_sel - g_transporter_crew_scroll;
      return transprm_crew_clicked(window, (int)&scroll_event, user_data);
    }
    else if (g_transp_list_mode == TRANSP_PANEL_EQUIPMENT) {
      scroll_event.visible_span = g_transporter_src_sel - g_transporter_src_scroll;
      return transprm_equipment_clicked(window, (int)&scroll_event, user_data);
    }
  }
  return -2;
}

/** @brief Handles clicks and double-clicks on a transporter pad slot, walking double-clicked crew off the pad.
 *  @note [asm] DOS VA 0x677bf, 257 bytes. */
undefined4 transprm_pad_clicked(undefined4 window, int control, int event)
{
  int mouse_event;

  mouse_event = event;
  if (*(int *)((undefined1 *)g_transp_pads + *(int *)(control + 0xc) * 0x20) == -1) {
    return 0xffffffff;
  }
  if ((int)(g_game_clock - g_transporter_pad_click_time) < 0x7d) {
    if (awayteam_sprite_has_path(*(undefined4 *)(&g_pad_slot_sprite + *(int *)(control + 0xc) * 0x20)) == 0) {
      transprm_walk_crew(*(int *)(control + 0xc), 0);
      *(undefined4 *)(&g_pad_slot_occupant + *(int *)(control + 0xc) * 0x20) =
          *(undefined4 *)((undefined1 *)g_transp_pads + *(int *)(control + 0xc) * 0x20);
      *(undefined4 *)((undefined1 *)g_transp_pads + *(int *)(control + 0xc) * 0x20) = 0xffffffff;
    }
    g_transporter_pad_click_time = -1;
    return 0xffffffff;
  }
  g_transporter_click_pending = 2;
  g_transporter_picked_row = *(undefined4 *)(control + 0xc);
  g_transporter_click_x = *(ushort *)(mouse_event + 0xc);
  g_transporter_click_y = *(undefined2 *)(mouse_event + 0x10);
  g_transporter_click_handled = 0;
  g_transporter_pad_click_time = g_game_clock;
  return 0xffffffff;
}

/** @brief Handles clicks and double-clicks on the transporter destination strip.
 *  @note [asm] DOS VA 0x678c0, 345 bytes. */
undefined4 transprm_destination_clicked(undefined4 window, undefined4 control, int event)
{
  int mouse_event;
  int idx;
  int selected_slot;

  mouse_event = event;
  selected_slot = -1;
  for (idx = 0; idx < 4; ++idx) {
    if (*(int *)(mouse_event + 0xc) >= *(int *)(&g_transporter_dst_icon_ids + idx * 4) &&
        *(int *)(mouse_event + 0xc) < *(int *)(&g_transporter_dst_icon_y + idx * 4)) {
      selected_slot = idx;
    }
  }
  for (idx = 0; idx < 4; ++idx) {
    if (*(int *)(mouse_event + 0xc) >= (int)(&g_transporter_hit_left)[idx] &&
        *(int *)(mouse_event + 0xc) < (int)(&g_transporter_hit_right)[idx]) {
      selected_slot = idx + 4;
    }
  }
  if (selected_slot == -1 || selected_slot >= g_transporter_dst_count) {
    return 0xffffffff;
  }
  sound_play(g_sound_click, sound_get_volume());
  if ((int)(g_game_clock - g_transporter_destination_click_time) < 0x7d) {
    speeches_item_return(g_transporter_dst_scroll + selected_slot, 0);
    g_transporter_destination_click_time = -1;
    return 0xffffffff;
  }
  g_transporter_click_pending = 3;
  g_transporter_picked_row = selected_slot;
  g_transporter_click_x = *(ushort *)(mouse_event + 0xc);
  g_transporter_click_y = *(undefined2 *)(mouse_event + 0x10);
  g_transporter_click_handled = 0;
  g_transporter_destination_click_time = g_game_clock;
  return 0xffffffff;
}

/** A transporter pad (DOS 0x160f6c, 4 records of 0x20 bytes): where it is on the screen, and who stands on it. */
struct TransporterPad {
  int x, y;                /**< +0x00 its hotspot is 0x32 x 0x91 */
  int reserved_08[3];
  int crew_id;             /**< +0x14 object on the pad, -1 for none */
  int crew_coming;         /**< +0x18 object walking to it, -1 for none */
  int sprite;              /**< +0x1c */
};
#define g_pads ((TransporterPad *)&g_pad_slot_left)

/** What the beam-down to a world needs (DOS 0x16119c, 0x18 bytes each): used to fill the pads and the hands automatically. */
struct MissionParty {
  int crew[5];             /**< +0x00 object ids, ended by -1 */
  int *equipment;          /**< +0x14 object ids, ended by -1 */
};
#define g_mission_parties ((MissionParty *)&g_mission_crew)

/** @brief Mouse handler of the transporter room window: drops the dragged crew member or item on a pad or a list when the button
 *  is released, and starts a drag once the mouse has moved 15 pixels from the click.
 *  @note DOS VA 0x67a19, 1109 bytes. */
int transprm_window_mouse(undefined4 window,WinHandler *handler,int mouse)
{
  WinInput *event;
  int pad;
  int empty;
  int handled;

  event = (WinInput *)mouse;
  handled = 0;
  if (g_transporter_picked_row == -1) {
    return -1;
  }
  if (handler->event == WIN_RELEASE) {
    awaycurs_install_cursor(0,-1);
    for (pad = 0; pad < 4; ++pad) {
      if (event->x > g_pads[pad].x && g_pads[pad].x + 0x32 > event->x && event->y > g_pads[pad].y && g_pads[pad].y + 0x91 > event->y) {
        if (g_transporter_click_pending == '\0') {
          if (g_pads[pad].crew_id != -1 || g_pads[pad].crew_coming != -1) {
            for (empty = 0; empty < 4; ++empty) {
              if (g_pads[empty].crew_id == -1 && g_pads[empty].crew_coming == -1) {
                break;
              }
            }
            if (empty == 4) {
              break;
            }
            pad = empty;
          }
          transprm_pad_assign_crew(g_transporter_picked_row,pad);
        }
        handled = 1;
        break;
      }
    }
    if (!handled) {
      if (event->x > 0x32 && event->x < 0x1a1 && event->y > 300 && event->y < 0x19e) {
        handled = 1;
        if (g_transporter_click_pending == '\x02') {
          if (g_pads[g_transporter_picked_row].crew_id != -1) {
            transprm_pad_clear(g_transporter_picked_row);
          }
        }
        else if (g_transporter_click_pending == '\x03') {
          speeches_item_return(g_transporter_dst_scroll + g_transporter_picked_row,0);
        }
        handled = 1;
      }
      else if (((NewwinsWindow *)g_transporter_pad_window)->rect.left < event->x && ((NewwinsWindow *)g_transporter_pad_window)->rect.right > event->x &&
               ((NewwinsWindow *)g_transporter_pad_window)->rect.top < event->y && ((NewwinsWindow *)g_transporter_pad_window)->rect.bottom > event->y) {
        if (g_transporter_click_pending == '\x01') {
          speeches_item_take(g_transporter_picked_row,0);
        }
        handled = 1;
      }
    }
    g_transporter_click_x = -1;
    g_transporter_click_y = -1;
    g_transporter_picked_row = -1;
  }
  else if (g_transporter_click_x != -1 && g_transporter_click_handled == 0 && g_transporter_enabled == 0) {
    ListNode *node;
    if (crt_abs(g_transporter_click_x - event->x) > 0xf || crt_abs(g_transporter_click_y - event->y) > 0xf) {
      int object_id;

      switch (g_transporter_click_pending) {
        case 0:
          node = (ListNode *)lists_nth(g_transporter_crew_list,g_transporter_picked_row);
          object_id = *(int *)node->data;
          break;
        case 1:
          node = (ListNode *)lists_nth(g_transporter_src_list,g_transporter_picked_row);
          object_id = *(int *)node->data;
          break;
        case 2:
          object_id = g_pads[g_transporter_picked_row].crew_id;
          break;
        case 3:
          node = (ListNode *)lists_nth(g_transporter_dst_list,g_transporter_picked_row);
          object_id = *(int *)node->data;
          break;
      }
      Sprite *sprite = new ("..\\bridge\\transprm.cpp",0x589) Sprite((void *)newwins_icon_file(object_id),0);
      sprite_update_all(&g_sprite_list,1);
      awaycurs_install_cursor(sprite,object_id);
      delete sprite;
      g_transporter_click_handled = 1;
    }
  }
  return -1;
}

/** @brief Handles mouse press, drag, and hover events on the transporter energize console bar.
 *  @note [asm] DOS VA 0x67e6e, 456 bytes. */
undefined4 transprm_energize_bar_mouse(undefined4 window, undefined1 *control, int event)
{
  int mouse_event;
  int pad_slot;

  mouse_event = event;
  switch (*control) {
  case 6:
    *(short *)&g_transporter_selected_id = -1;
    *((short *)&g_transporter_selected_id + 1) = -1;
    awaycurs_select_cursor(3, 1);
    return 0xffffffff;
  case 7:
    *(short *)&g_transporter_selected_id = -1;
    *((short *)&g_transporter_selected_id + 1) = -1;
    awaycurs_select_cursor(0xffffffff, 0);
    return 0xffffffff;
  case 1:
    if (((int)g_transporter_selected_id >> 0x10) != -1 && g_transporter_selection_valid != 0) {
      if (g_transporter_enabled == 0 || (g_transporter_blip_sprite != 0 && (sprite_get_flags(g_transporter_blip_sprite) & 1) != 0)) {
        if (crt_abs(((int)g_transporter_selected_id >> 0x10) - *(int *)(mouse_event + 0x10)) > 0x14) {
          for (pad_slot = 0; pad_slot < 4; ++pad_slot) {
            if (*(int *)((undefined1 *)g_transp_pads + pad_slot * 0x20) != -1) {
              if (awayteam_sprite_has_path(*(undefined4 *)(&g_pad_slot_sprite + pad_slot * 0x20)) != 0) {
                return 0xfffffffe;
              }
            }
          }
          for (pad_slot = 0; pad_slot < 4; ++pad_slot) {
            if (*(int *)((undefined1 *)g_transp_pads + pad_slot * 0x20) != -1) {
              return 0xb;
            }
          }
        }
      }
    }
    return 0xffffffff;
  case 3:
    *(short *)&g_transporter_selected_id = *(short *)(mouse_event + 0xc);
    *((short *)&g_transporter_selected_id + 1) = *(short *)(mouse_event + 0x10);
    return 0xffffffff;
  }
  return 0xfffffffe;
}

/** A menu at (x, y) with one row per PopupMenuRow (the same window as bridge.cpp's ReplayMenu). */
class RoomMenu {
public:
  RoomMenu(int x, int y, PopupMenuRow *rows, int count);   /**< DOS 0x1da38 */
  ~RoomMenu();                                             /**< DOS 0x1dece */
  void *operator new(size_t size, const char *file, int line) { return util_alloc_zeroed(size, file, line); }
  void operator delete(void *p) { util_free(p); }
  byte data[0x90];
};

/** @brief Click on the transporter console: pops up the menu with the ways out of the room.
 *  @return the chosen row, or -2 to stay.
 *  @note DOS VA 0x68036, 212 bytes. */
int transprm_exit_menu(void)
{
  int choice;
  RoomMenu *menu;

  speeches_transporter_open();
  menu = new ("..\\bridge\\transprm.cpp",0x5e7) RoomMenu(0, 0x6f, (PopupMenuRow *)&g_text_bridge, 3);
  choice = (short)newwins_run_window_events(menu, 1);
  delete menu;
  if (choice == -3) {
    choice = -2;
  }
  speeches_transporter_close();
  if (choice != -2) {
    awaycurs_select_cursor(0xffffffff, 0);
  }
  return choice;
}

/** @brief Per-frame tick for the transporter map scanlines and ambient speech cues.
 *  @note [asm] DOS VA 0x6810a, 514 bytes. */
undefined4 transprm_map_tick(int tick_speech, undefined4 unused_a, undefined4 unused_b)
{
  int scan_complete;

  scan_complete = 0;
  if (g_transporter_map_sprite != 0 && (sprite_get_flags(g_transporter_map_sprite) & 1) != 0) {
    if ((int)g_transporter_anim_deadline < (int)g_game_clock) {
      if ((int)g_transporter_src_pos < (int)g_transporter_src_target) {
        sprite_place(g_transporter_src_sprite, 0xeb, g_transporter_src_pos, 0);
        g_transporter_src_pos = (int)g_transporter_src_pos + 2;
      } else if (((int)g_transporter_slot_pos_table >> 0x10) == (int)g_transporter_src_target) {
        g_transporter_src_pos = 0x129;
      } else {
        if (g_transporter_src_marker_arrived == 0) {
          sprite_place(g_transporter_src_sprite, 0xeb, g_transporter_src_target, 0);
          g_transporter_src_marker_arrived = 1;
          if (g_transporter_dst_marker_arrived != 0) {
            scan_complete = 1;
          }
        }
        if ((int)g_transporter_dst_pos < (int)g_transporter_dst_target) {
          sprite_place(g_transporter_dst_sprite, g_transporter_dst_pos, 0x19e, 0);
          g_transporter_dst_pos = (int)g_transporter_dst_pos + 3;
        } else if (g_transporter_dst_marker_arrived == 0) {
          sprite_place(g_transporter_dst_sprite, g_transporter_dst_target, 0x19e, 0);
          g_transporter_dst_marker_arrived = 1;
          if (g_transporter_src_marker_arrived != 0) {
            scan_complete = 1;
          }
        }
      }
      g_transporter_anim_deadline = g_game_clock + 0x14;
    }
    if (scan_complete) {
      sprite_place(g_transporter_blip_sprite, g_transporter_dst_target, (int)g_transporter_src_target + 0x12, 0);
      newwins_sprite_show(g_transporter_blip_sprite);
      sprite_set_animation(g_transporter_blip_sprite, 1);
      sound_stop(g_transporter_loop_sound);
      voice_play("fe0900b3.vac", 1);
    }
  }
  if (tick_speech == 0) {
    return 0xffffffff;
  }
  switch (speeches_transporter_mode()) {
  case 1:
    speeches_transporter_open();
    break;
  case 3:
    speeches_transporter_close();
    break;
  }
  return 0xffffffff;
}

/** @brief Event filter that swallows clicks while the destination planet map overlay is visible.
 *  @note [asm] DOS VA 0x6830c, 73 bytes. */
undefined4 transprm_map_swallow_click(void)
{
  return (g_transporter_map_sprite != 0 && (sprite_get_flags(g_transporter_map_sprite) & 1) != 0) ? 0xfffffffe : 0xffffffff;
}

/** @brief Switches the transporter console between the crew/equipment roster and the destination map view.
 *  @note [asm] DOS VA 0x68355, 1371 bytes. */
undefined4 transprm_toggle_map(int play_click, int control, undefined4 unused_event)
{
  int btn_left_art;
  int btn_right_art;

  if (play_click != 0) {
    sound_play(g_bridge_level21, sound_get_volume());
  }
  sound_stop(g_transporter_loop_sound);
  g_transporter_enabled = *(int *)(control + 0xc);
  if (g_transporter_enabled == 0) {
    btn_left_art = resmgr_entry_ptr(g_transp_mrg, 0xf);
    btn_right_art = resmgr_entry_ptr(g_transp_mrg, 0x10);
    if (g_transporter_map_sprite != 0) {
      sprite_hide(g_transporter_src_sprite);
      sprite_hide(g_transporter_dst_sprite);
      sprite_hide(g_transporter_blip_sprite);
      newwins_run_window_events(&g_main_window, 0);
      sprite_hide(g_transporter_map_sprite);
    }
    *(byte *)(g_transporter_panel + 0x14) |= 2;
  } else {
    btn_left_art = resmgr_entry_ptr(g_transp_mrg, 0xe);
    btn_right_art = resmgr_entry_ptr(g_transp_mrg, 0x11);
    int world_idx = g_vmstate->beamWorld;
    if (world_idx == -1) {
      world_idx = 0;
    }
    if (g_transporter_map_sprite == 0) {
      byte event_item[12];
      undefined4 event_arg;
      code *event_cb;
      g_transporter_map_sprite = (undefined4)new("..\\bridge\\transprm.cpp", 0x664) NEW_sprite("tmaps.spr", 1);
      *(byte *)(g_transporter_map_sprite + 0x15) |= 0x20;
      event_item[0] = 3;
      event_arg = 0;
      event_cb = (code *)transprm_map_swallow_click;
      newwins_add_item(g_transporter_map_sprite, event_item);
      event_item[0] = 4;
      event_arg = 0;
      event_cb = (code *)transprm_map_swallow_click;
      newwins_add_item(g_transporter_map_sprite, event_item);
      event_item[0] = 1;
      event_arg = 0;
      event_cb = (code *)transprm_map_swallow_click;
      newwins_add_item(g_transporter_map_sprite, event_item);
      sprite_set_animation(g_transporter_map_sprite, world_idx);
      g_transporter_dst_sprite = (undefined4)new("..\\bridge\\transprm.cpp", 0x66d) NEW_sprite("beamvert.spr", 1);
      *(byte *)(g_transporter_dst_sprite + 0x15) |= 4;
      g_transporter_src_sprite = (undefined4)new("..\\bridge\\transprm.cpp", 0x66f) NEW_sprite("beamhori.spr", 1);
      *(byte *)(g_transporter_src_sprite + 0x15) |= 4;
      g_transporter_blip_sprite = (undefined4)new("..\\bridge\\transprm.cpp", 0x671) NEW_sprite("tranblip.spr", 1);
      *(byte *)(g_transporter_blip_sprite + 0x15) |= 0x20;
      adminmnu_set_layer(g_transporter_map_sprite, 0xfffffc13);
      adminmnu_set_layer(g_transporter_blip_sprite, 0xfffffc12);
      adminmnu_set_layer(g_transporter_src_sprite, 0xfffffc11);
      adminmnu_set_layer(g_transporter_dst_sprite, 0xfffffc11);
    }
    sprite_hide(g_transporter_blip_sprite);
    sprite_hide(g_transporter_dst_sprite);
    sprite_hide(g_transporter_src_sprite);
    sprite_place(g_transporter_src_sprite, 0xeb, 0x129, 0);
    sprite_place(g_transporter_dst_sprite, 0x33, 0x19e, 0);
    sprite_set_animation(g_transporter_map_sprite, world_idx);
    newwins_sprite_show(g_transporter_map_sprite);
    newwins_run_window_events(&g_main_window, 0);
    newwins_sprite_show(g_transporter_dst_sprite);
    newwins_sprite_show(g_transporter_src_sprite);
    g_transporter_src_marker_arrived = 0;
    g_transporter_dst_marker_arrived = 0;
    g_transporter_src_pos = 0x129;
    g_transporter_dst_pos = 0x33;
    g_transporter_src_target = ((int *)&g_transporter_slot_pos_table)[world_idx] >> 0x10;
    g_transporter_dst_target = *(int *)(&g_transporter_world_pos_table + world_idx * 4) >> 0x10;
    if (g_transporter_loop_sound != 0) {
      sound_play(g_transporter_loop_sound, (int)g_sound_volume / 3);
    }
    if (((int)g_transporter_slot_pos_table >> 0x10) == (int)g_transporter_src_target) {
      voice_play("fe0900b0.vac", 0);
    }
  }
  screen_draw_image(*(int *)(g_transporter_map_left_button + 0x1e) >> 0x10, *(int *)(g_transporter_map_left_button + 0x20) >> 0x10, btn_left_art);
  screen_draw_image(*(int *)(g_transporter_map_right_button + 0x1e) >> 0x10, *(int *)(g_transporter_map_right_button + 0x20) >> 0x10, btn_right_art);
  screen_mark_dirty(*(int *)(g_transporter_map_left_button + 0x1e) >> 0x10, *(int *)(g_transporter_map_left_button + 0x20) >> 0x10,
                              *(int *)(g_transporter_map_left_button + 0x22) >> 0x10, *(int *)(g_transporter_map_left_button + 0x24) >> 0x10);
  screen_mark_dirty(*(int *)(g_transporter_map_right_button + 0x1e) >> 0x10, *(int *)(g_transporter_map_right_button + 0x20) >> 0x10,
                              *(int *)(g_transporter_map_right_button + 0x22) >> 0x10, *(int *)(g_transporter_map_right_button + 0x24) >> 0x10);
  return 0xfffffffe;
}

struct MrgArchive;
void *resmgr_entry_ptr(MrgArchive *archive, short entry_index);

/** Build the transporter room's panes, hotspots, list buttons, and door sprites.
 *  @note DOS VA 0x688b0, 3115 bytes. */
void transprm_build_room_controls(undefined4 screen_window)
{
  WinHandler handler;
  NewwinsWindow *child;
  NewwinsWindow *pad_pane;
  NewwinsWindow *control_pane;
  int unused;
  int i;

  handler.event = WIN_DRAG;
  handler.arg = 0;
  handler.callback = (void *)(transprm_window_mouse);
  newwins_add_item(screen_window,&handler);
  handler.event = WIN_RELEASE;
  handler.arg = 0;
  handler.callback = (void *)(transprm_window_mouse);
  newwins_add_item(screen_window,&handler);
  handler.event = WIN_POLL;
  handler.arg = 0;
  handler.callback = (void *)(transprm_map_tick);
  newwins_add_item(screen_window,&handler);
  /* Create the upper pane and the four transporter pad hotspots. */
  pad_pane = new ("..\\bridge\\transprm.cpp",0x6c0) NewwinsWindow((void *)screen_window,0,0,g_screen_width - 1,0x11f,0);
  for (i = 0; i < 4; ++i) {
    child = new ("..\\bridge\\transprm.cpp",0x6c3) NewwinsWindow((void *)pad_pane, *(undefined4 *)(&g_pad_slot_left + i * 0x20), *(undefined4 *)(&g_pad_slot_top + i * 0x20), *(int *)(&g_pad_slot_left + i * 0x20) + 0x32, *(int *)(&g_pad_slot_top + i * 0x20) + 0x91, 0);
    handler.event = WIN_PRESS;
    handler.arg = (undefined4)i;
    handler.callback = (void *)(transprm_pad_clicked);
    newwins_add_item(child,&handler);
  }
  /* Create the lower pane with list selectors, rows, and scroll controls. */
  control_pane = new ("..\\bridge\\transprm.cpp",0x6ca) NewwinsWindow((void *)screen_window,0,0x120,g_screen_width - 1,g_screen_height - 1,0);
  g_transporter_panel = (int)new ("..\\bridge\\transprm.cpp",0x6d3) NewwinsWindow((void *)control_pane,1,0x120,2,0x121,0);
  handler.event = WIN_DRAW;
  handler.arg = 0;
  handler.callback = (void *)(transprm_draw_panels);
  newwins_add_item(g_transporter_panel,&handler);
  g_transporter_map_right_button = (int)new ("..\\bridge\\transprm.cpp",0x6d6) NewwinsWindow((void *)control_pane,7,0x47,0x34,0x86,0);
  handler.event = WIN_PRESS;
  handler.arg = 1;
  handler.callback = (void *)(transprm_toggle_map);
  newwins_add_item(g_transporter_map_right_button,&handler);
  g_transporter_map_left_button = (int)new ("..\\bridge\\transprm.cpp",0x6d9) NewwinsWindow((void *)control_pane,7,0xc,0x34,0x4b,0);
  handler.event = WIN_PRESS;
  handler.arg = 0;
  handler.callback = (void *)(transprm_toggle_map);
  newwins_add_item(g_transporter_map_left_button,&handler);
  for (i = 0; i < 5; ++i) {
    child = new ("..\\bridge\\transprm.cpp",0x6dd) NewwinsWindow((void *)control_pane,0x3c,i * 0x17 + 0xc,0xc4,i * 0x17 + 0x22 ,0);
    handler.event = WIN_PRESS;
    handler.arg = (undefined4)i;
    handler.callback = (void *)(transprm_equipment_clicked);
    newwins_add_item(child,&handler);
    child = new ("..\\bridge\\transprm.cpp",0x6df) NewwinsWindow((void *)control_pane,0x107,i * 0x17 + 0xc,399,i * 0x17 + 0x22 ,0);
    handler.event = WIN_PRESS;
    handler.arg = (undefined4)i;
    handler.callback = (void *)(transprm_crew_clicked);
    newwins_add_item(child,&handler);
  }
  child = new ("..\\bridge\\transprm.cpp",0x6e2) NewwinsWindow((void *)control_pane,0xd0,5,0x104,0x39,0);
  handler.event = WIN_PRESS;
  handler.arg = 0;
  handler.callback = (void *)(transprm_scroll_callback);
  newwins_add_item(child,&handler);
  child = new ("..\\bridge\\transprm.cpp",0x6e5) NewwinsWindow((void *)control_pane,0xcb,7,0xff,0x38,0);
  g_transporter_selection_up_button = (int)new ("..\\bridge\\transprm.cpp",0x6e6) NewwinsButton((void *)control_pane,0xd2,0x47,0x101,0x5e,(long)resmgr_entry_ptr((MrgArchive *)g_transp_mrg, (short)0),(long)resmgr_entry_ptr((MrgArchive *)g_transp_mrg, (short)1),(long)resmgr_entry_ptr((MrgArchive *)g_transp_mrg, (short)2), (void *)transprm_selection_up);
  g_transporter_selection_down_button = (int)new ("..\\bridge\\transprm.cpp",0x6ed) NewwinsButton((void *)control_pane,0xd2,0x5f,0x101,0x76,(long)resmgr_entry_ptr((MrgArchive *)g_transp_mrg, (short)3),(long)resmgr_entry_ptr((MrgArchive *)g_transp_mrg, (short)4),(long)resmgr_entry_ptr((MrgArchive *)g_transp_mrg, (short)5), (void *)transprm_selection_down);
  /* Install the coordinate controls and destination selector. */
  child = new ("..\\bridge\\transprm.cpp",0x6f5) NewwinsWindow((void *)control_pane,0x1a2,3,0x21e,0x77,0);
  handler.event = WIN_PRESS;
  handler.arg = 0;
  handler.callback = (void *)(transprm_energize_bar_mouse);
  newwins_add_item(child,&handler);
  handler.event = WIN_ENTER;
  handler.arg = 0;
  handler.callback = (void *)(transprm_energize_bar_mouse);
  newwins_add_item(child,&handler);
  handler.event = WIN_LEAVE;
  handler.arg = 0;
  handler.callback = (void *)(transprm_energize_bar_mouse);
  newwins_add_item(child,&handler);
  handler.event = WIN_DRAG;
  handler.arg = 0;
  handler.callback = (void *)(transprm_energize_bar_mouse);
  newwins_add_item(child,&handler);
  g_transporter_pad_window = (int)new ("..\\bridge\\transprm.cpp",0x6fd) NewwinsWindow((void *)control_pane,0x47,0x88,0x23a,0xb7,0);
  handler.event = WIN_PRESS;
  handler.arg = (undefined4)i;
  handler.callback = (void *)(transprm_destination_clicked);
  newwins_add_item(g_transporter_pad_window,&handler);
  g_transporter_destinations_up_button = (int)new ("..\\bridge\\transprm.cpp",0x700) NewwinsButton((void *)control_pane,0x129,0x88,0x140,0xbc,(long)resmgr_entry_ptr((MrgArchive *)g_transp_mrg, (short)6),(long)resmgr_entry_ptr((MrgArchive *)g_transp_mrg, (short)7),(long)resmgr_entry_ptr((MrgArchive *)g_transp_mrg, (short)8), (void *)transprm_scroll_destinations_up);
  g_transporter_destinations_down_button = (int)new ("..\\bridge\\transprm.cpp",0x707) NewwinsButton((void *)control_pane,0x141,0x88,0x15a,0xbc,(long)resmgr_entry_ptr((MrgArchive *)g_transp_mrg, (short)9),(long)resmgr_entry_ptr((MrgArchive *)g_transp_mrg, (short)10),(long)resmgr_entry_ptr((MrgArchive *)g_transp_mrg, (short)0xb), (void *)transprm_scroll_destinations_down);
  /* The door sprites participate in the window animation and event loop. */
  g_transporter_room_door = (int)new ("..\\bridge\\transprm.cpp",0x70e) Sprite("tdoor.spr",0);
  adminmnu_set_layer(g_transporter_room_door,0xfffffc18);
  newwins_sprite_show(g_transporter_room_door);
  g_transporter_sprite = (int)new ("..\\bridge\\transprm.cpp",0x712) Sprite("trnsdoor.spr",0);
  handler.event = WIN_PRESS;
  handler.arg = 0;
  handler.callback = (void *)(transprm_exit_menu);
  newwins_add_item(g_transporter_sprite,&handler);
  handler.event = WIN_ENTER;
  handler.arg = (undefined4)(g_transporter_sprite);
  handler.callback = (void *)(speeches_toggle_team_cursor);
  newwins_add_item(g_transporter_sprite,&handler);
  handler.event = WIN_LEAVE;
  handler.arg = 0;
  handler.callback = (void *)(speeches_toggle_team_cursor);
  newwins_add_item(g_transporter_sprite,&handler);
  newwins_sprite_show(g_transporter_sprite);
}

/** @brief Collects all occupied transporter pad sprites and runs the beam-out energize effect.
 *  @note [asm] DOS VA 0x694db, 129 bytes. Mac TrekGame.ppc: 0x180460. */
void transprm_beam_out(void)
{
  undefined4 pad_sprites[4];
  int sprite_count;
  int pad_slot;

  sprite_count = 0;
  newwins_run_window_events(&g_main_window, 0);
  for (pad_slot = 0; pad_slot < 4; ++pad_slot) {
    if (*(int *)((undefined1 *)g_transp_pads + pad_slot * 0x20) != -1) {
      pad_sprites[sprite_count++] = *(undefined4 *)(&g_pad_slot_sprite + pad_slot * 0x20);
    }
  }
  energize_run_sprite_effect((int *)pad_sprites, sprite_count, 1, (code *)0, 0);
}

/** @brief Animates the three transporter console energy sliders upward while playing the energize sound.
 *  @note [asm] DOS VA 0x6955c, 279 bytes. */
void transprm_animate_sliders(void)
{
  int slider_idx;
  int slider_y;
  int next_tick;

  if (g_transporter_slider_sound != 0) {
    sound_play(g_transporter_slider_sound, g_sound_volume);
  }
  next_tick = g_game_clock + 3;
  slider_y = 0x18c;
  while (slider_y > 0x124) {
    if (next_tick < (int)g_game_clock) {
      for (slider_idx = 0; slider_idx < 3; ++slider_idx) {
        screen_draw_image(slider_idx * 0x2e + 0x1a6, slider_y, resmgr_entry_ptr(g_transp_mrg, 0xc));
      }
      screen_mark_dirty(0x1a6, slider_y, 0x230, slider_y + 3);
      slider_y -= 3;
      if (slider_y < 0x169 && slider_y > 0x15a) {
        slider_y = 0x15a;
      }
      newwins_run_window_events(&g_main_window, 0);
      screen_update_frame();
      next_tick = g_game_clock + 3;
    }
  }
  while (sound_is_playing(g_transporter_slider_sound)) {
    sounds_service();
  }
}

/** @brief Destroys and clears all preview sprites attached to a transporter list.
 *  @note [asm] DOS VA 0x69673, 104 bytes. */
void transprm_free_previews(Menu *node)
{
  while (node != (Menu *)0) {
    if (*(Sprite **)&node->previous != (Sprite *)0) {
      delete *(Sprite **)&node->previous;
    }
    *(undefined4 *)&node->previous = 0;
    node = node->next;
  }
}


/** Transporter room sound-effect table entry (0x0c bytes each, DOS 0x1612e4). */
struct TranspSoundEntry {
  char *filename;        /**< +0x00 .rac/.voc filename */
  signed char flag;      /**< +0x04 load flag passed to sound_load_sample */
  byte pad[3];
  undefined4 handle;     /**< +0x08 loaded sample handle (DOS 0x1612ec + i*0xc) */
};

/** Global transp sounds. [inf] (DOS 0x1612e4) */
extern TranspSoundEntry g_transp_sounds[];  /**< DOS 0x1612e4 */
/** opened transp.mrg resource archive. (DOS 0x210a20) */
extern undefined4 g_transp_mrg;  /**< DOS 0x210a20: opened transp.mrg resource archive */
/** crew remaining on ship. (DOS 0x210a80) */
extern undefined4 g_transporter_crew_list;  /**< DOS 0x210a80: crew remaining on ship */
/** crew selected for away team. (DOS 0x210aac) */
extern undefined4 g_transporter_crew_away;  /**< DOS 0x210aac: crew selected for away team */
/** Head of the 'beam from' name list (TransporterListNode chain). [inf] (DOS 0x210a90) */

/** Head of the 'beam to' name list. [inf] (DOS 0x210aa8) */

/** active list panel (0x10b = crew, 0x32 = equipment). (DOS 0x161318) */

/** Framebuffer width in pixels (used for the clip span in result_general/result_ship). [asm] (DOS 0x105340) */
extern undefined4 g_screen_width;  /**< DOS 0x105340: framebuffer width */
/** Framebuffer height in pixels. [asm] (DOS 0x105344) */
extern undefined4 g_screen_height;  /**< DOS 0x105344: framebuffer height */

enum {
  TRANSP_RESULT_BEAM_DOWN  = 0x0b,
  TRANSP_WORLD_NO_TRICORD  = 3,
  TRANSP_WORLD_AUTO_BEAM   = 6,
  TRANSP_OBJ_TRICORDER     = 0x7003,
  TRANSP_PAD_COUNT         = 4,
  TRANSP_SOUND_COUNT       = 4
};
/** @brief Transporter room main mode handler: allocates the full-screen window and opens transp.mrg,
 *  resets transporter pad/UI state, updates the tricorder's availability, runs the transporter UI
 *  loop (or auto-beam path for world 6), commits the chosen away team and equipment to g_vmstate on
 *  beam-down (result 0x0b) or restores ship lists on cancel, and tears down all allocated resources.
 *  @return Mode exit code (0x0b = beam down to away mission).
 *  @note [dec] DOS VA 0x696db, 2590 bytes. */
int transporter_room_loop(void)
{
  NewwinsWindow *screen_win;
  int result_code;
  int slot;

  /* 1. Allocate the full-screen transporter window and open transp.mrg. */
  screen_win = new ("..\\bridge\\transprm.cpp",0x768) NewwinsWindow(&g_main_window,0,0,g_screen_width - 1,g_screen_height - 1,0);
  g_transp_mrg = (int)new ("..\\bridge\\transprm.cpp",0x76a) MrgFile("transp.mrg");
  blit_set_transparent_color(0xd);

  /* 2. Reset transporter pads, scroll positions, and UI selection state. */
  for (slot = 0; slot < TRANSP_PAD_COUNT; ++slot) {
    g_transp_pads[slot].crew_obj_id = -1;
    g_transp_pads[slot].pad_state = -1;
    g_transp_pads[slot].sprite_ptr = 0;
  }
  *(undefined4 *)&g_transporter_equipment_click_time = 0;
  *(undefined4 *)&g_transporter_crew_click_time = 0;
  g_transporter_anim_deadline = 0;
  *(undefined4 *)&g_transporter_pad_click_time = 0xffffffff;
  *(undefined4 *)&g_transporter_destination_click_time = 0xffffffff;
  g_transporter_src_scroll = 0;
  g_transporter_src_sel = 0;
  g_transporter_crew_scroll = 0;
  g_transporter_crew_sel = 0;
  g_transporter_dst_scroll = 0;
  g_transporter_dst_count = 0;
  g_transporter_active_flag = 0;
  g_transporter_anim_state = 3;
  g_transporter_medkit_taken = 0;
  g_transporter_medtricorder_taken = 0;
  g_transp_list_mode = 0x10b;
  g_transporter_picked_row = 0xffffffff;
  g_transporter_click_x = 0xffff;
  g_transporter_click_y = 0xffff;
  awaycurs_install_cursor(0,0xffffffff);

  /* 3. Ensure object 0x7003 (tricorder) is absent in world 3 and present in all other worlds. */
  Object *tricorder = (Object *)object_find(TRANSP_OBJ_TRICORDER);
  if (tricorder != 0) {
    tricorder->flags |= 0x20;
  }
  if (g_vmstate->beamWorld == TRANSP_WORLD_NO_TRICORD) {
    g_vmstate->shipInventory = lists_remove(g_vmstate->shipInventory, tricorder);
  }
  else if (lists_find_node(g_vmstate->shipInventory, tricorder) == 0) {
    g_vmstate->shipInventory = lists_append(g_vmstate->shipInventory, tricorder);
  }

  /* 4. Run either the world-6 auto-beam path or the full interactive transporter room UI. */
  if (g_vmstate->beamWorld == TRANSP_WORLD_AUTO_BEAM) {
    g_transporter_panel = 0;
    g_transporter_map_right_button = 0;
    g_transporter_map_left_button = 0;
    g_transporter_selection_down_button = 0;
    g_transporter_pad_window = 0;
    g_transporter_destinations_up_button = 0;
    g_transporter_room_door = 0;
    g_transporter_sprite = 0;
    transprm_sprite_obj();
    away_ui_build();
    result_code = transprm_apply_mission_team(0);
  }
  else {
    cpputils_show_picture("transp.rm",0x23);
    screen_mark_dirty(0,0,g_screen_width - 1,g_screen_height - 1);
    sounds_load_ambient_track("bridgamb.rac",1,0,0x3fff);
    for (slot = 0; (unsigned int)slot < TRANSP_SOUND_COUNT; ++slot) {
      g_transp_sounds[slot].handle = (undefined4)sound_load_sample(g_transp_sounds[slot].filename,0,g_transp_sounds[slot].flag);
    }
    transprm_build_room_controls(screen_win);
    transprm_sprite_obj();
    away_ui_build();
    WinHandler event;
    event.arg = 1;
    transprm_toggle_map(0, (int)&event, 0);
    result_code = transprm_apply_mission_team(g_difficulty);
    if (g_difficulty != 0 || result_code == 1) {
      result_code = newwins_run_window_events(screen_win, 2);
    }
    else if (g_difficulty == 0) {
      /* Let the Ensign briefing animation finish before beaming. */
      while (g_transporter_enabled == 1 && (g_transporter_blip_sprite != 0 && (sprite_get_flags(g_transporter_blip_sprite) & 1) == 0)) {
        newwins_run_window_events(&g_main_window, 0);
        screen_update_frame();
        transprm_map_tick(0, 0, 0);
        sounds_service();
      }
    }
  }

  /* 5. Commit the away team on beam-down (0x0b), or merge lists back into ship inventory on cancel. */
  if (result_code == TRANSP_RESULT_BEAM_DOWN) {
    for (slot = 0; slot < TRANSP_PAD_COUNT; ++slot) {
      while ((g_transp_pads[slot].sprite_ptr != 0 &&
             awayteam_sprite_has_path(g_transp_pads[slot].sprite_ptr) != 0)) {
        newwins_run_window_events(&g_main_window,0);
        transprm_map_tick(0,0,0);
        screen_update_frame();
      }
    }
    if (g_vmstate->beamWorld != TRANSP_WORLD_AUTO_BEAM) {
      transprm_animate_sliders();
    }
    awaycurs_select_cursor(0xffffffff,0);
    awaycurs_idle_cursor_timer(1);
    g_vmstate->selectedId = object_first_crew(g_transporter_crew_away);
    g_vmstate->selected = (Object *)object_find(g_vmstate->selectedId);

    /* On Lieutenant difficulty, missing a recommended crew member raises away difficulty. */
    if (g_difficulty == 1) {
      int *required_crew = (int *)((char *)&g_mission_crew + (g_vmstate->beamWorld - 1) * 0x18);
      while (*required_crew != -1) {
        if (lists_find_node((void *)g_transporter_crew_away, object_find(*required_crew)) == 0) {
          break;
        }
        required_crew++;
      }
      if (*required_crew == -1) {
        *(int *)&g_vmstate->hintLevel = 0;
      }
      else {
        *(int *)&g_vmstate->hintLevel = 2;
      }
    }
    else {
      *(int *)&g_vmstate->hintLevel = g_difficulty;
    }

    if (g_vmstate->beamWorld != TRANSP_WORLD_AUTO_BEAM) {
      transprm_beam_out();
    }
    transprm_take_equipment();
    transprm_free_previews(g_transporter_crew_list);
    transprm_free_previews(g_transporter_crew_away);
    transprm_free_previews(g_transporter_dst_list);
    transprm_free_previews(g_transporter_src_list);
    g_vmstate->crewAboard = (void *)g_transporter_crew_list;
    g_vmstate->awayTeam = (void *)g_transporter_crew_away;
    g_vmstate->inventory = (void *)g_transporter_dst_list;
    g_vmstate->shipInventory = (void *)g_transporter_src_list;
    ListNode *away_equip_node = (ListNode *)g_vmstate->inventory;
    while (away_equip_node != 0) {
      Object *carried_item = (Object *)away_equip_node->data;
      carried_item->flags |= 0x40;
      away_equip_node = away_equip_node->next;
    }
  }
  else {
    transprm_free_previews(g_transporter_crew_list);
    transprm_free_previews(g_transporter_crew_away);
    transprm_free_previews(g_transporter_dst_list);
    transprm_free_previews(g_transporter_src_list);
    /* Preserve the DOS cancellation check before merging the inventories. */
    if ((result_code & 0xff) != 0xff00) {
      g_vmstate->crewAboard = (void *)lists_concat((void *)g_transporter_crew_list,(void *)g_transporter_crew_away);
      g_vmstate->shipInventory = (void *)lists_concat((void *)g_transporter_src_list,(void *)g_transporter_dst_list);
    }
  }

  /* Clear the carried bit (0x40) on all equipment left on the ship. */
  for (ListNode *ship_equip_node = (ListNode *)g_vmstate->shipInventory; ship_equip_node != 0;
      ship_equip_node = ship_equip_node->next) {
    Object *stowed_item = (Object *)ship_equip_node->data;
    stowed_item->flags &= 0xbf;
  }

  /* 6. Release transporter UI sprites, pad sprites, sound samples, transp.mrg, and window. */
  if (g_transporter_map_sprite != 0) {
    delete (Sprite *)g_transporter_map_sprite;
    delete (Sprite *)g_transporter_dst_sprite;
    delete (Sprite *)g_transporter_src_sprite;
    delete (Sprite *)g_transporter_blip_sprite;
    g_transporter_map_sprite = 0;
    g_transporter_dst_sprite = 0;
    g_transporter_src_sprite = 0;
    g_transporter_blip_sprite = 0;
  }
  g_transporter_crew_list = g_transporter_src_list = g_transporter_dst_list = g_transporter_crew_away = 0;

  for (slot = 0; slot < TRANSP_PAD_COUNT; ++slot) {
    if (g_transp_pads[slot].sprite_ptr != 0) {
      for (ListNode *party_node = (ListNode *)g_vmstate->awayTeam; party_node != 0;
          party_node = party_node->next) {
        int *party_member = (int *)party_node->data;
        if (g_transp_pads[slot].crew_obj_id == *party_member) {
          *(unsigned int *)&party_node->previous = slot;
          break;
        }
      }
      delete (Sprite *)g_transp_pads[slot].sprite_ptr;
      g_transp_pads[slot].sprite_ptr = 0;
    }
  }
  for (slot = 0; (unsigned int)slot < TRANSP_SOUND_COUNT; ++slot) {
    if (g_transp_sounds[slot].handle != 0) {
      sound_free_sample(g_transp_sounds[slot].handle);
    }
    g_transp_sounds[slot].handle = 0;
  }
  if (g_transporter_room_door != 0) {
    delete (Sprite *)g_transporter_room_door;
  }
  if (g_transporter_sprite != 0) {
    delete (Sprite *)g_transporter_sprite;
  }
  if (g_transp_mrg != 0) {
    delete (MrgFile *)g_transp_mrg;
    g_transp_mrg = 0;
  }
  delete screen_win;
  return (short)result_code;
}

/** @brief Copies a name and cuts it until it is narrower than 150 pixels.
 *  @note DOS VA 0x6a0f9, 106 bytes. */
undefined * transprm_truncate_name(char *name)

{
  
  strcpy(&g_transporter_name_buf,name);
  while( true ) {
    if ((int)text_pixel_width((Menu *)&g_transporter_name_buf,strlen(&g_transporter_name_buf)) < 0x96) break;
    *(undefined1 *)((int)&g_transporter_selected_id + strlen(&g_transporter_name_buf) + 3) = 0;
  }
  return &g_transporter_name_buf;
}

/** @brief Populates the transporter equipment and crew lists, creates their preview sprites, and updates phaser charge.
 *  @note [asm] DOS VA 0x6a163, 876 bytes. */
void transprm_sprite_obj(void)
{
  int i;
  Menu *list_node;
  Object *crew;
  int *phaser_map;
  int hide_tricorder;
  Menu *obj_handle;

  g_transporter_src_list = (undefined4)(g_vmstate->shipInventory);
  g_transporter_src_count = 0;
  obj_handle = (Menu *)object_find(0x7002);
  if (lists_find_node(g_transporter_src_list, (Object *)obj_handle) != (int *)0) {
    g_transporter_src_list = (undefined4)((Menu *)lists_remove(g_transporter_src_list, obj_handle));
  }
  hide_tricorder = 1;
  phaser_map = loader_load_phaser_map(g_vmstate->beamWorld);
  if (phaser_map != (int *)0) {
    for (i = 0; i < *phaser_map; ++i) {
      if (phaser_map[i + 1] >> 0x10 != 0) {
        hide_tricorder = 0;
        break;
      }
    }
    mem_free(phaser_map, "..\\bridge\\transprm.cpp", 0x889);
  }
  if (hide_tricorder) {
    Menu *tricorder = (Menu *)object_find(0x7003);
    if (lists_find_node(g_transporter_src_list, (Object *)tricorder) != (int *)0) {
      g_transporter_src_list = (undefined4)((Menu *)lists_remove(g_transporter_src_list, tricorder));
    }
  }
  for (list_node = (Menu *)g_transporter_src_list; list_node != (Menu *)0;
       list_node = list_node->next) {
    crew = *(Object **)list_node;
    *(undefined1 *)((undefined4 *)crew + 0xc) = 0xff;
    *(byte *)((undefined4 *)crew + 1) |= 0x40;
    g_transporter_src_count = (int)g_transporter_src_count + 1;
    *(int **)&list_node->previous =
        (int *)new("..\\bridge\\transprm.cpp", 0x89a) NEW_sprite(newwins_icon_file(*(undefined4 *)crew), 0);
    sprite_hide(*(undefined4 *)&list_node->previous);
    mono_print("SPRITE FOR OBJ: %x\n", **(undefined4 **)list_node);
  }
  g_transporter_crew_count = 0;
  g_transporter_crew_list = (undefined4)(g_vmstate->crewAboard);
  for (list_node = (Menu *)g_transporter_crew_list; list_node != (Menu *)0;
       list_node = *(Menu **)((char *)list_node + 8)) {
    crew = *(Object **)list_node;
    g_transporter_crew_count = (int)g_transporter_crew_count + 1;
    *(int **)((char *)list_node + 4) =
        (int *)new("..\\bridge\\transprm.cpp", 0x8a9) NEW_sprite(newwins_icon_file(crew->id), 0);
    sprite_hide(*(undefined4 *)((char *)list_node + 4));
    crew->region = 0xffffffff;
    if (crew->phaser != (void *)0) {
      if (*(signed char *)((char *)crew->phaser + 7) < *(signed char *)((char *)crew->phaser + 6)) {
        int recharge = (int)(g_game_clock - *(int *)((char *)crew->phaser + 0x20)) / 0x4434;
        if (recharge + (*(int * )((char * )crew->phaser + 4) >> 0x18) > *(int * )((char * )crew->phaser + 6) >> 0x18) {
          *(signed char *)((char *)crew->phaser + 7) += (signed char)recharge;
        }
        else {
          *(signed char *)((char *)crew->phaser + 7) = *(signed char *)((char *)crew->phaser + 9) + 3;
        }
        if (g_vmstate->beamWorld == 6) {
          *(undefined1 *)((char *)crew->phaser + 7) = *(undefined1 *)((char *)crew->phaser + 6);
        }
        if (*(signed char * )((char * )crew->phaser + 7) > *(signed char * )((char * )crew->phaser + 6)) {
          *(undefined1 *)((char *)crew->phaser + 7) = *(undefined1 *)((char *)crew->phaser + 6);
        }
        diff_record_phaser(crew);
      }
      *(int *)((char *)crew->phaser + 0x20) = g_game_clock;
    }
  }
}

/** @brief Returns the truncated display name of the Nth item in the available equipment list.
 *  @note [asm] DOS VA 0x6a4cf, 69 bytes. */
undefined * transprm_equipment_name(undefined4 index)
{
  int obj;
  int *node;

  node = (int *)lists_nth(g_transporter_src_list, index);
  obj = *node;
  return transprm_truncate_name((char *)(obj + 0x48));
}

/** @brief Returns the truncated display name of the Nth member in the available crew list.
 *  @note [asm] DOS VA 0x6a514, 69 bytes. */
undefined * transprm_crew_name(undefined4 index)
{
  int obj;
  int *node;

  node = (int *)lists_nth(g_transporter_crew_list, index);
  obj = *node;
  return transprm_truncate_name((char *)(obj + 0x48));
}

/** @brief Puts the crew and the equipment that the current mission calls for on the pads and in the away team's hands.
 *  @param difficulty 2: only plays the scene, the player chooses.
 *  @return 1 when there is no mission to beam down to, else 0xb.
 *  @note DOS VA 0x6a559, 677 bytes. */
int transprm_apply_mission_team(int difficulty)
{
  ListNode *node;
  int *id;
  int world;
  int index;

  speeches_item_take_by_id(0x7003);
  speeches_item_take_by_id(0x7001);
  world = g_vmstate->beamWorld;
  if (world == -1 || g_vmstate->beamWorld == 0) {
    g_transporter_selection_valid = 0;
    return 1;
  }
  g_transporter_selection_valid = 1;
  awaycurs_idle_cursor_timer(1);
  if (difficulty != 2) {
    int slot = 0;
    id = g_mission_parties[world - 1].crew;
    while (*id != -1) {
      index = 0;
      for (node = (ListNode *)g_transporter_crew_list; node != 0; node = node->next) {
        if (*(int *)node->data == *id) {
          transprm_pad_assign_crew(index,slot);
          if (g_pads[slot].sprite != 0) {
            sprite_hide(g_pads[slot].sprite);
            slot++;
          }
          break;
        }
        index++;
      }
      id++;
    }
    slot = 0;
    id = g_mission_parties[world - 1].crew;
    while (*id != -1) {
      if (g_pads[slot].sprite != 0) {
        transprm_walk_crew(slot,1);
        int frame = transprm_sprite_frame(g_pads[slot].sprite);
        int tries = 0;
        while (1) {
          if (transprm_sprite_frame(g_pads[slot].sprite) != frame) {
            frame = transprm_sprite_frame(g_pads[slot].sprite);
            if (tries++ >= 0x14) {
              break;
            }
            if (awayteam_sprite_has_path(g_pads[slot].sprite) == 0) {
              sprite_set_animation(g_pads[slot].sprite,0x18);
              break;
            }
          }
          newwins_run_window_events(&g_main_window,0);
          transprm_map_tick(0,0,0);
        }
      }
      slot++;
      id++;
    }
    id = g_mission_parties[world - 1].equipment;
    while (*id != -1) {
      index = 0;
      for (node = (ListNode *)g_transporter_src_list; node != 0; node = node->next) {
        if (*(int *)node->data == *id) {
          speeches_item_take(index,0);
          break;
        }
        index++;
      }
      id++;
    }
  }
  awaycurs_idle_cursor_timer(0);
  return 0xb;
}

/** @brief Adds the chosen equipment to the away team's inventory, then puts the communicator (object 0x7002) on the list. [inf]
 *  @note Mac TrekGame.ppc: 0x181688.
 *  @note DOS VA 0x6a7fe, 100 bytes. */
void transprm_take_equipment(void)

{
  Menu *node;
  int *communicator;
  
  for (node = (Menu *)(g_transporter_dst_list); node != (Menu *)0x0;
      node = node->next) {
    awayteam_inventory_add(**(undefined4 **)node);
  }
  communicator = object_find(0x7002);
  g_transporter_dst_list = (undefined4)((Menu *)lists_append(g_transporter_dst_list,communicator));
  return;
}

/** @brief Returns the sprite's current animation frame (+0x90).
 *  @note DOS VA 0x6a910, 34 bytes. */
undefined4 transprm_sprite_frame(int sprite)

{
  return *(undefined4 *)(sprite + 0x90);
}
