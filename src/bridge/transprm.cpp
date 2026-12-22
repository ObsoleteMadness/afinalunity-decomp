/** @file transprm.cpp */

#define NOPROTO_awayteam_sprite_has_path
#define NOPROTO_resmgr_entry_ptr
#define NOPROTO_energize_run_sprite_effect
#define NOPROTO_awaycurs_idle_cursor_timer
#define NOPROTO_transprm_scroll_callback
#define NOPROTO_transprm_6a7fe
#define NOPROTO_transprm_668f5
#define NOPROTO_transprm_66995
#define NOPROTO_transprm_66bdd
#define NOPROTO_transprm_67015
#define NOPROTO_transprm_670f8
#define NOPROTO_transprm_redraw_destination_slots
#define NOPROTO_transprm_scroll_destinations_up
#define NOPROTO_transprm_scroll_destinations_down
#define NOPROTO_transprm_67449
#define NOPROTO_transprm_67569
#define NOPROTO_transprm_677bf
#define NOPROTO_transprm_678c0
#define NOPROTO_transprm_67a19
#define NOPROTO_transprm_67e6e
#define NOPROTO_transprm_68036
#define NOPROTO_transprm_6810a
#define NOPROTO_transprm_6830c
#define NOPROTO_transprm_68355
#define NOPROTO_transprm_694db
#define NOPROTO_transprm_6955c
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

/** Sound volume setting (read by adminmnu_get_dat_102ac4 / shiploop_get_dat_102ac4). Lives in the INI/options data area. [asm] Was Ghidra DAT_00102ac4 (DOS 0x102ac4). */
#define g_sound_volume (DAT_00102ac4)

/** Main screen window record pumped by newwins_run_window_events (boot legal screen, energize effect, ...). [inf] Was Ghidra DAT_0018aa44 (DOS 0x18aa44). */
#define g_main_window (DAT_0018aa44)

/** Sprite list/manager passed to sprite_update_all. [inf] Was Ghidra DAT_0020fa10 (DOS 0x20fa10). */
#define g_sprite_list (DAT_0020fa10)

/** Array of away-team member slots shown by the transporter screen. [inf] Was Ghidra DAT_00160f80 (DOS 0x160f80). */
#define g_away_team_slots (DAT_00160f80)

/** Frame/state counter of the transporter room animation. [inf] Was Ghidra DAT_00161314 (DOS 0x161314). */
#define g_transporter_anim_state (DAT_00161314)

/** Sprite of the transporter room backdrop. [inf] Was Ghidra DAT_00210a30 (DOS 0x210a30). */
#define g_transporter_sprite (DAT_00210a30)

/** Window/panel record of the transporter control screen. [inf] Was Ghidra DAT_00210a4c (DOS 0x210a4c). */
#define g_transporter_panel (DAT_00210a4c)

/** Destination-list button of the transporter screen. [inf] Was Ghidra DAT_00210a84 (DOS 0x210a84). */
#define g_transporter_dst_btn (DAT_00210a84)

/** Which of the source/destination lists is currently active. [inf] Was Ghidra DAT_0016131c (DOS 0x16131c). */
#define g_transporter_active_list (DAT_0016131c)

/** Head of the 'beam from' name list (TransporterListNode chain). [inf] Was Ghidra DAT_00210a90 (DOS 0x210a90). */
#define g_transporter_src_list (DAT_00210a90)

/** Number of entries in the source list. [inf] Was Ghidra DAT_00210a94 (DOS 0x210a94). */
#define g_transporter_src_count (DAT_00210a94)

/** Scroll offset of the source list. [inf] Was Ghidra DAT_00210a98 (DOS 0x210a98). */
#define g_transporter_src_scroll (DAT_00210a98)

/** Selected row of the source list. [inf] Was Ghidra DAT_00210a9c (DOS 0x210a9c). */
#define g_transporter_src_sel (DAT_00210a9c)

/** Head of the 'beam to' name list. [inf] Was Ghidra DAT_00210aa8 (DOS 0x210aa8). */
#define g_transporter_dst_list (DAT_00210aa8)

/** Transporter flag set by the trigger 0x7004. [inf] Was Ghidra DAT_00210ab8 (DOS 0x210ab8). */
#define g_transporter_flag_7004 (DAT_00210ab8)

/** Transporter flag set by the trigger 0x7000. [inf] Was Ghidra DAT_00210abc (DOS 0x210abc). */
#define g_transporter_flag_7000 (DAT_00210abc)

/** Value copied into the space environment record at +4 of its sub-record (index 0x29). [inf] Was Ghidra DAT_00210924 (DOS 0x210924). */
#define g_space_env_a (DAT_00210924)

/** Value copied into the sub-record at +0xc. [inf] Was Ghidra DAT_0021092c (DOS 0x21092c). */
#define g_space_env_c (DAT_0021092c)

/** Sample "level21.mac". [dec] Was Ghidra DAT_00210938 (DOS 0x210938). */
#define g_bridge_level21 (DAT_00210938)

/** Transporter pad slot table (stride 0x20), field at +0x0: x (hit-test left). [inf] Was Ghidra DAT_00160f6c (DOS 0x160f6c). */
#define g_pad_slot_6c (DAT_00160f6c)

/** Transporter pad slot table (stride 0x20), field at +0x4: y (hit-test top). [inf] Was Ghidra DAT_00160f70 (DOS 0x160f70). */
#define g_pad_slot_70 (DAT_00160f70)

/** Transporter pad slot table (stride 0x20), field at +0x8: centre x. [inf] Was Ghidra DAT_00160f74 (DOS 0x160f74). */
#define g_pad_slot_74 (DAT_00160f74)

/** Transporter pad slot table (stride 0x20), field at +0xc: centre y. [inf] Was Ghidra DAT_00160f78 (DOS 0x160f78). */
#define g_pad_slot_78 (DAT_00160f78)

/** Transporter pad slot table (stride 0x20), field at +0x10: crew id byte. [inf] Was Ghidra DAT_00160f7c (DOS 0x160f7c). */
#define g_pad_slot_7c (DAT_00160f7c)

/** Transporter pad slot table (stride 0x20), field at +0x14: occupant (-1 = free). [inf] Was Ghidra DAT_00160f80 (DOS 0x160f80). */
#define g_pad_slot_80 (DAT_00160f80)

/** Transporter pad slot table (stride 0x20), field at +0x18: occupant crew id. [inf] Was Ghidra DAT_00160f84 (DOS 0x160f84). */
#define g_pad_slot_84 (DAT_00160f84)

/** Transporter pad slot table (stride 0x20), field at +0x1c: sprite pointer. [inf] Was Ghidra DAT_00160f88 (DOS 0x160f88). */
#define g_pad_slot_88 (DAT_00160f88)

/** Counter of active transporter operations (decremented as they finish). [inf] Was Ghidra DAT_00210a8c (DOS 0x210a8c). */
#define g_transporter_busy_count (DAT_00210a8c)

/** Pad beam effect centre X copied from the slot. [inf] Was Ghidra DAT_0016103c (DOS 0x16103c). */
#define g_pad_effect_x (DAT_0016103c)

/** Pad beam effect centre Y copied from the slot. [inf] Was Ghidra DAT_00161040 (DOS 0x161040). */
#define g_pad_effect_y (DAT_00161040)

/** Pad beam effect phase, cleared at start. [inf] Was Ghidra DAT_00161024 (DOS 0x161024). */
#define g_pad_effect_phase (DAT_00161024)

/** Frame count (9) of beam effect A. [inf] Was Ghidra DAT_00161034 (DOS 0x161034). */
#define g_pad_effect_frames_a (DAT_00161034)

/** Frame count (9) of beam effect B. [inf] Was Ghidra DAT_00161044 (DOS 0x161044). */
#define g_pad_effect_frames_b (DAT_00161044)

/** Crew id word for beam effect A. [inf] Was Ghidra DAT_0016104a (DOS 0x16104a). */
#define g_pad_effect_crew_a (DAT_0016104a)

/** Midpoint X of beam effect A. [inf] Was Ghidra DAT_0016102c (DOS 0x16102c). */
#define g_pad_effect_mid_x (DAT_0016102c)

/** Left edge of the beam effect. [inf] Was Ghidra DAT_0016101c (DOS 0x16101c). */
#define g_pad_effect_left (DAT_0016101c)

/** Midpoint Y of beam effect A (minus 5). [inf] Was Ghidra DAT_00161030 (DOS 0x161030). */
#define g_pad_effect_mid_y (DAT_00161030)

/** Top edge of the beam effect. [inf] Was Ghidra DAT_00161020 (DOS 0x161020). */
#define g_pad_effect_top (DAT_00161020)

/** X position of the pad sprite. [inf] Was Ghidra DAT_00160fec (DOS 0x160fec). */
#define g_pad_sprite_x (DAT_00160fec)

/** Y position of the pad sprite. [inf] Was Ghidra DAT_00160ff0 (DOS 0x160ff0). */
#define g_pad_sprite_y (DAT_00160ff0)

/** Pad beam effect B centre X. [inf] Was Ghidra DAT_0016104c (DOS 0x16104c). */
#define g_pad_effect2_x (DAT_0016104c)

/** Pad beam effect B centre Y. [inf] Was Ghidra DAT_00161050 (DOS 0x161050). */
#define g_pad_effect2_y (DAT_00161050)

/** Crew id word for beam effect B. [inf] Was Ghidra DAT_0016105a (DOS 0x16105a). */
#define g_pad_effect_crew_b (DAT_0016105a)

/** Frame count of beam effect B (9). [inf] Was Ghidra DAT_00161064 (DOS 0x161064). */
#define g_pad_effect2_frames (DAT_00161064)

/** Non-zero when the transporter room is operational. [inf] Was Ghidra DAT_00161320 (DOS 0x161320). */
#define g_transporter_enabled (DAT_00161320)

/** Row top coordinate table (dword per row). [inf] Was Ghidra DAT_00161280 (DOS 0x161280). */
#define g_transporter_row_top (DAT_00161280)

/** Row bottom coordinate table (dword per row). [inf] Was Ghidra DAT_00161284 (DOS 0x161284). */
#define g_transporter_row_bottom (DAT_00161284)

/** Non-zero while a beam is in progress. [inf] Was Ghidra DAT_00210a3c (DOS 0x210a3c). */
#define g_transporter_active_flag (DAT_00210a3c)

/** Transporter button A (flag +0x15 |= 0x10). [inf] Was Ghidra DAT_00210a54 (DOS 0x210a54). */
#define g_transporter_button_a (DAT_00210a54)

/** Transporter button B. [inf] Was Ghidra DAT_00210a58 (DOS 0x210a58). */
#define g_transporter_button_b (DAT_00210a58)

/** Destination slot icon ids (dword per column). [inf] Was Ghidra DAT_00161298 (DOS 0x161298). */
#define g_transporter_dst_icon_ids (DAT_00161298)

/** Destination slot icon Y positions (dword per column). [inf] Was Ghidra DAT_0016129c (DOS 0x16129c). */
#define g_transporter_dst_icon_y (DAT_0016129c)

/** Transporter button C. [inf] Was Ghidra DAT_00210a5c (DOS 0x210a5c). */
#define g_transporter_button_c (DAT_00210a5c)

/** Transporter button D. [inf] Was Ghidra DAT_00210a60 (DOS 0x210a60). */
#define g_transporter_button_d (DAT_00210a60)

/** Game clock of the last click on pad area A (debounce 0x7d ticks). [inf] Was Ghidra DAT_00210ac0 (DOS 0x210ac0). */
#define g_transporter_click_time_a (DAT_00210ac0)

/** Set to 1 when a transporter click is waiting to be handled. [inf] Was Ghidra DAT_00210ab0 (DOS 0x210ab0). */
#define g_transporter_click_pending (DAT_00210ab0)

/** Mouse X of the pending click (word). [inf] Was Ghidra DAT_00210ab2 (DOS 0x210ab2). */
#define g_transporter_click_x (DAT_00210ab2)

/** Mouse Y of the pending click (word). [inf] Was Ghidra DAT_00210ab4 (DOS 0x210ab4). */
#define g_transporter_click_y (DAT_00210ab4)

/** Cleared when a click has been processed. [inf] Was Ghidra DAT_00210a7c (DOS 0x210a7c). */
#define g_transporter_click_handled (DAT_00210a7c)

/** Game clock of the last click on area B. [inf] Was Ghidra DAT_00210ac4 (DOS 0x210ac4). */
#define g_transporter_click_time_b (DAT_00210ac4)

/** Per-crew voice id table used for the "fe09%04x.vac" file name. [inf] Was Ghidra DAT_0016125c (DOS 0x16125c). */
#define g_transporter_crew_voice_ids (DAT_0016125c)

/** Game clock of the last click on area C. [inf] Was Ghidra DAT_00210ac8 (DOS 0x210ac8). */
#define g_transporter_click_time_c (DAT_00210ac8)

/** Hit-test left edge table (dword per area). [inf] Was Ghidra DAT_001612ac (DOS 0x1612ac). */
#define g_transporter_hit_left (DAT_001612ac)

/** Hit-test right edge table (dword per area). [inf] Was Ghidra DAT_001612b0 (DOS 0x1612b0). */
#define g_transporter_hit_right (DAT_001612b0)

/** Game clock of the last click on area D. [inf] Was Ghidra DAT_00210acc (DOS 0x210acc). */
#define g_transporter_click_time_d (DAT_00210acc)

/** Pad area window (position at +0x1e/+0x20). [inf] Was Ghidra DAT_00210a50 (DOS 0x210a50). */
#define g_transporter_pad_window (DAT_00210a50)

/** Selected item id word (-1 = none, top word compared). [inf] Was Ghidra DAT_002109dc (DOS 0x2109dc). */
#define g_transporter_selected_id (DAT_002109dc)

/** Non-zero when an item is selected. [inf] Was Ghidra DAT_00210a40 (DOS 0x210a40). */
#define g_transporter_selection_valid (DAT_00210a40)

/** Sound handle A tested by sttng_142c8. [inf] Was Ghidra DAT_00210a38 (DOS 0x210a38). */
#define g_transporter_sound_a (DAT_00210a38)

/** Sound handle B tested by sttng_142c8. [inf] Was Ghidra DAT_00210a24 (DOS 0x210a24). */
#define g_transporter_sound_b (DAT_00210a24)

/** Deadline of the next animation step. [inf] Was Ghidra DAT_00210ad0 (DOS 0x210ad0). */
#define g_transporter_anim_deadline (DAT_00210ad0)

/** Source slot position. [inf] Was Ghidra DAT_00210a64 (DOS 0x210a64). */
#define g_transporter_src_pos (DAT_00210a64)

/** Source slot target position. [inf] Was Ghidra DAT_00210a68 (DOS 0x210a68). */
#define g_transporter_src_target (DAT_00210a68)

/** Source slot sprite. [inf] Was Ghidra DAT_00210a34 (DOS 0x210a34). */
#define g_transporter_src_sprite (DAT_00210a34)

/** Slot position table (top word compared). [inf] Was Ghidra DAT_001612c0 (DOS 0x1612c0). */
#define g_transporter_slot_pos_table (DAT_001612c0)

/** Transporter animation flag A. [inf] Was Ghidra DAT_00210a74 (DOS 0x210a74). */
#define g_transporter_flag_74 (DAT_00210a74)

/** Transporter animation flag B. [inf] Was Ghidra DAT_00210a78 (DOS 0x210a78). */
#define g_transporter_flag_78 (DAT_00210a78)

/** Destination slot position. [inf] Was Ghidra DAT_00210a6c (DOS 0x210a6c). */
#define g_transporter_dst_pos (DAT_00210a6c)

/** Destination slot target position. [inf] Was Ghidra DAT_00210a70 (DOS 0x210a70). */
#define g_transporter_dst_target (DAT_00210a70)

/** Destination slot sprite. [inf] Was Ghidra DAT_00210a28 (DOS 0x210a28). */
#define g_transporter_dst_sprite (DAT_00210a28)

/** Looping transporter sound handle. [inf] Was Ghidra DAT_001612ec (DOS 0x1612ec). */
#define g_transporter_loop_sound (DAT_001612ec)

/** Per-world position table (dword per world; top word used). [inf] Was Ghidra DAT_001612be (DOS 0x1612be). */
#define g_transporter_world_pos_table (DAT_001612be)

/** Label window A (position at +0x1e/+0x20). [inf] Was Ghidra DAT_00210a44 (DOS 0x210a44). */
#define g_transporter_label_a (DAT_00210a44)

/** Label window B. [inf] Was Ghidra DAT_00210a48 (DOS 0x210a48). */
#define g_transporter_label_b (DAT_00210a48)

/** Room door button record. [inf] Was Ghidra DAT_00210a2c (DOS 0x210a2c). */
#define g_transporter_room_door (DAT_00210a2c)

/** Transporter state flag tested by transprm_6955c. [inf] Was Ghidra DAT_00161310 (DOS 0x161310). */
#define g_transporter_flag_310 (DAT_00161310)

/** Name buffer of the selected crew member. [inf] Was Ghidra DAT_002109e0 (DOS 0x2109e0). */
#define g_transporter_name_buf (DAT_002109e0)
class Sprite { public: ~Sprite(); byte data[0xb8]; };
int awayteam_sprite_has_path(...);
int resmgr_entry_ptr(int archive, short index);
void energize_run_sprite_effect(int *sprites, int count, char beam_out, code *callback, char effect);
void awaycurs_idle_cursor_timer(char enable);
int transprm_scroll_callback(undefined4 window, undefined4 event_unused, undefined4 user_data);
void transprm_6a7fe(void);

extern int g_transporter_dst_scroll; /**< DOS 0x210aa0. First visible slot in the transporter destination list. */
extern int g_transporter_dst_count; /**< DOS 0x210aa4. Number of transporter destinations. */

int runtime_b0b03(...);
int runtime_b595a(...);
void transprm_668f5(void);
void transprm_66995(int slot, char entering);
undefined4 transprm_66bdd(void);
undefined4 transprm_67015(void);
undefined4 transprm_670f8(void);
void transprm_redraw_destination_slots(void);
undefined4 transprm_scroll_destinations_up(void);
undefined4 transprm_scroll_destinations_down(void);
undefined4 transprm_67449(undefined4 window, int control, int event);
undefined4 transprm_67569(undefined4 window, int control, int event);
undefined4 transprm_677bf(undefined4 window, int control, int event);
undefined4 transprm_678c0(undefined4 window, undefined4 control, int event);
undefined4 transprm_67a19(undefined4 param_1,char *param_2,int param_3);
undefined4 transprm_67e6e(undefined4 param_1,undefined1 *param_2,int param_3);
int transprm_68036(void);
undefined4 transprm_6810a(int param_1,undefined4 param_2,undefined4 param_3);
undefined4 transprm_6830c(void);
undefined4 transprm_68355(int param_1,int param_2,undefined4 param_3);
void transprm_694db(void);
void transprm_6955c(void);
int transporter_room_loop(void);
void transprm_sprite_obj(void);

extern char * PTR_s_Picard_spt_00161324;
#ifndef HAVE_NEW_sprite_23ce6_b8
#define HAVE_NEW_sprite_23ce6_b8 1
struct NEW_sprite_23ce6_b8 { char pad[184]; NEW_sprite_23ce6_b8(...); };
#endif

/** @brief Assigns a crew member from the available list onto a transporter pad slot and spawns their sprite.
 *  @note [asm] DOS VA 0x6659e, 492 bytes. */
void transprm_picard_spt(undefined4 list_index, int pad_slot)
{
  void *list_node;
  Menu *crew_entry;
  Menu *copied_node;

  g_transporter_busy_count = (int)g_transporter_busy_count - 1;
  list_node = (void *)lists_nth(DAT_00210a80, list_index);
  crew_entry = *(Menu **)list_node;
  copied_node = (Menu *)lists_copy_node((Menu *)lists_find_node(DAT_00210a80, (Object *)crew_entry));
  DAT_00210aac = lists_concat(DAT_00210aac, copied_node);
  DAT_00210a80 = (undefined4)((Menu *)lists_remove(DAT_00210a80, crew_entry));
  if ((int)g_transporter_busy_count <= (int)g_transporter_dst_btn + 4) {
    g_transporter_dst_btn = (int)g_transporter_busy_count - 5;
  }
  if ((int)DAT_00210a88 >= (int)g_transporter_busy_count) {
    DAT_00210a88 = (int)g_transporter_busy_count - 1;
  }
  *(undefined4 *)(&g_away_team_slots + pad_slot * 0x20) = *(undefined4 *)crew_entry;
  if (g_vmstate->beamWorld != 6) {
    *(int **)(&g_pad_slot_88 + pad_slot * 0x20) =
        (int *)new("..\\bridge\\transprm.cpp", 0x259) NEW_sprite_23ce6_b8((&PTR_s_Picard_spt_00161324)[*(int *)crew_entry], 1);
    bridge_62b9c(*(undefined4 *)(&g_pad_slot_88 + pad_slot * 0x20), (Object *)crew_entry);
    sprite_place(*(undefined4 *)(&g_pad_slot_88 + pad_slot * 0x20),
                 *(undefined4 *)(&g_pad_slot_74 + pad_slot * 0x20),
                 *(undefined4 *)(&g_pad_slot_78 + pad_slot * 0x20), 0);
    sprite_set_scale(*(undefined4 *)(&g_pad_slot_88 + pad_slot * 0x20),
                 *(undefined4 *)(&g_pad_slot_7c + pad_slot * 0x20));
    sprite_set_animation(*(undefined4 *)(&g_pad_slot_88 + pad_slot * 0x20), 0x18);
  }
  if (*(int *)crew_entry == 5) {
    if (g_transporter_flag_7004 == 0) {
      speeches_663e5(0x7004);
    }
    if (g_transporter_flag_7000 == 0) {
      speeches_663e5(0x7000);
    }
  }
  *(byte *)(g_transporter_panel + 0x14) |= 2;
}

/** @brief Removes a crew member from a transporter pad slot, destroys their sprite, and returns them to the crew list.
 *  @note [asm] DOS VA 0x6678a, 363 bytes. */
void transprm_6678a(int pad_slot)
{
  Menu *node;
  Menu *copied_node;
  int *crew_entry;
  int search_id;

  copied_node = (Menu *)0;
  g_transporter_busy_count = (int)g_transporter_busy_count + 1;
  search_id = (*(int *)(&g_away_team_slots + pad_slot * 0x20) == -1)
                  ? *(int *)(&g_pad_slot_84 + pad_slot * 0x20)
                  : *(int *)(&g_away_team_slots + pad_slot * 0x20);
  for (node = (Menu *)DAT_00210aac; node != (Menu *)0; node = *(Menu **)((char *)node + 8)) {
    crew_entry = *(int **)node;
    if (*crew_entry == search_id) {
      copied_node = node;
      break;
    }
  }
  copied_node = (Menu *)lists_copy_node(node);
  DAT_00210a80 = lists_concat(DAT_00210a80, copied_node);
  DAT_00210aac = (undefined4)((Menu *)lists_remove(DAT_00210aac, crew_entry));
  *(undefined4 *)(&g_pad_slot_84 + pad_slot * 0x20) = 0xffffffff;
  *(undefined4 *)(&g_away_team_slots + pad_slot * 0x20) = 0xffffffff;
  delete *(Sprite **)(&g_pad_slot_88 + pad_slot * 0x20);
  *(undefined4 *)(&g_pad_slot_88 + pad_slot * 0x20) = 0;
  if (*crew_entry == 5) {
    if (g_transporter_flag_7004 == 0) {
      speeches_66541(0x7004);
    }
    if (g_transporter_flag_7000 == 0) {
      speeches_66541(0x7000);
    }
  }
  *(byte *)(g_transporter_panel + 0x14) |= 2;
}

/** @brief Polls all four transporter pad slots to finalize walk-off removals or settle idle pad animations.
 *  @note [asm] DOS VA 0x668f5, 160 bytes. */
void transprm_668f5(void)
{
  int pad_slot;

  for (pad_slot = 0; pad_slot < 4; ++pad_slot) {
    if (*(int *)(&g_away_team_slots + pad_slot * 0x20) == -1) {
      if (*(int *)(&g_pad_slot_88 + pad_slot * 0x20) != 0) {
        if (awayteam_sprite_has_path(*(undefined4 *)(&g_pad_slot_88 + pad_slot * 0x20)) == 0) {
          transprm_6678a(pad_slot);
        }
      }
    } else {
      if (awayteam_sprite_has_path(*(undefined4 *)(&g_pad_slot_88 + pad_slot * 0x20)) == 0) {
        sprite_set_animation(*(undefined4 *)(&g_pad_slot_88 + pad_slot * 0x20), 0x18);
      }
    }
  }
}

/** @brief Walks a crew sprite onto or off a transporter pad slot along a waypoint path.
 *  @note [asm] DOS VA 0x66995, 584 bytes. */
void transprm_66995(int slot, char entering)
{
  undefined4 pad_sprite;

  pad_sprite = *(undefined4 *)(&g_pad_slot_88 + slot * 0x20);
  if (entering != '\0') {
    g_pad_effect_x = *(int *)(&g_pad_slot_74 + slot * 0x20);
    g_pad_effect_y = *(int *)(&g_pad_slot_78 + slot * 0x20);
    switch (slot) {
    case 0:
      g_pad_effect_phase = 0;
      g_pad_effect_frames_a = 9;
      g_pad_effect_frames_b = 9;
      break;
    case 1:
      g_pad_effect_phase = 3;
      g_pad_effect_frames_a = 3;
      g_pad_effect_frames_b = 3;
      break;
    case 2:
      g_pad_effect_phase = 0;
      g_pad_effect_frames_a = 9;
      g_pad_effect_frames_b = 9;
      break;
    case 3:
      g_pad_effect_phase = 3;
      g_pad_effect_frames_a = 3;
      g_pad_effect_frames_b = 3;
      break;
    }
    g_pad_effect_crew_a = (short)(short)(byte)(&g_pad_slot_7c)[slot * 0x20];
    g_pad_effect_mid_x = ((int)g_pad_effect_x - (int)g_pad_effect_left) / 2 + (int)g_pad_effect_left;
    g_pad_effect_mid_y = ((int)g_pad_effect_y - (int)g_pad_effect_top) / 2 + (int)g_pad_effect_top - 5;
    sprite_place(pad_sprite, g_pad_sprite_x, g_pad_sprite_y, 0);
    speeches_66154();
    newwins_sprite_show(pad_sprite);
    sprite_set_path(pad_sprite, 6, &g_pad_sprite_x, 0);
  } else {
    newwins_sprite_show(pad_sprite);
    sprite_set_animation(pad_sprite, 0);
    g_pad_effect2_x = *(undefined4 *)(&g_pad_slot_74 + slot * 0x20);
    g_pad_effect2_y = *(undefined4 *)(&g_pad_slot_78 + slot * 0x20);
    g_pad_effect_crew_b = (ushort)(byte)(&g_pad_slot_7c)[slot * 0x20];
    if (slot == 1 || slot == 3) {
      g_pad_effect2_frames = 9;
    } else {
      g_pad_effect2_frames = 3;
    }
    sprite_place(pad_sprite, g_pad_effect2_x, g_pad_effect2_y, 0);
    sprite_set_path(pad_sprite, 4, &g_pad_effect2_x, 0);
  }
  sprite_set_path_callback(pad_sprite, 0, transprm_668f5);
}

/** @brief Redraws the transporter room equipment and crew roster panels, portrait preview, and scroll buttons.
 *  @note [asm] DOS VA 0x66bdd, 1080 bytes. */
undefined4 transprm_66bdd(void)
{
  int preview_sprite;
  int row;
  int *list_node;

  if (g_transporter_enabled != 0) {
    return 0xffffffff;
  }
  awayteam_save_draw_state();
  cpputils_fill_rect(0xcf, 0x126, 0x104, 0x159, 0x80);
  awayteam_update_span_bounds(0xcf, 0x126, 0x104, 0x159);
  for (row = 0; row < 5; ++row) {
    cpputils_fill_rect(0x32, *(undefined4 *)(&g_transporter_row_top + row * 4), 199,
                       *(int *)(&g_transporter_row_bottom + row * 4) - 2, 0x80);
    if (row < (int)g_transporter_src_count) {
      if ((int)g_transporter_src_scroll + row == (int)g_transporter_src_sel && DAT_00161318 == 0x32) {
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
        awayteam_select_font(3);
      } else {
        awayteam_select_font(2);
      }
      screen_draw_text(0x37, *(int *)(&g_transporter_row_top + row * 4) + 5,
                     (Menu *)transprm_6a4cf((int)g_transporter_src_scroll + row));
    }
  }
  for (row = 0; row < 5; ++row) {
    cpputils_fill_rect(0x10b, *(undefined4 *)(&g_transporter_row_top + row * 4), 0x1a0,
                       *(int *)(&g_transporter_row_bottom + row * 4) - 2, 0x80);
    if (row < (int)g_transporter_busy_count) {
      if ((int)g_transporter_dst_btn + row == (int)DAT_00210a88 && DAT_00161318 == 0x10b) {
        list_node = (int *)lists_nth(DAT_00210a80, (int)g_transporter_dst_btn + row);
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
        awayteam_select_font(3);
      } else {
        awayteam_select_font(2);
      }
      screen_draw_text(0x110, *(int *)(&g_transporter_row_top + row * 4) + 5,
                     (Menu *)transprm_6a514((int)g_transporter_dst_btn + row));
    }
  }
  if (DAT_00161318 == 0x10b) {
    if (DAT_00210a88 == 0) {
      *(byte *)(g_transporter_button_a + 0x15) |= 0x10;
      if ((int)g_transporter_busy_count <= 1) {
        *(byte *)(g_transporter_button_b + 0x15) |= 0x10;
      } else {
        *(byte *)(g_transporter_button_b + 0x15) &= 0xef;
      }
    } else {
      *(byte *)(g_transporter_button_a + 0x15) &= 0xef;
      if ((int)g_transporter_busy_count - 1 == (int)DAT_00210a88) {
        *(byte *)(g_transporter_button_b + 0x15) |= 0x10;
      } else {
        *(byte *)(g_transporter_button_b + 0x15) &= 0xef;
      }
    }
  } else if (g_transporter_src_sel == 0) {
    *(byte *)(g_transporter_button_a + 0x15) |= 0x10;
    if ((int)g_transporter_src_count <= 1) {
      *(byte *)(g_transporter_button_b + 0x15) |= 0x10;
    } else {
      *(byte *)(g_transporter_button_b + 0x15) &= 0xef;
    }
  } else {
    *(byte *)(g_transporter_button_a + 0x15) &= 0xef;
    if ((int)g_transporter_src_count - 1 == (int)g_transporter_src_sel) {
      *(byte *)(g_transporter_button_b + 0x15) |= 0x10;
    } else {
      *(byte *)(g_transporter_button_b + 0x15) &= 0xef;
    }
  }
  *(byte *)(g_transporter_button_a + 0x14) |= 4;
  *(byte *)(g_transporter_button_b + 0x14) |= 4;
  awayteam_update_span_bounds(0x32, 300, 0x1a1, 0x19e);
  sprite_2769f();
  awayteam_restore_draw_state();
  return 0xffffffff;
}

/** @brief Moves the selection up one item in the active transporter crew or equipment list.
 *  @note [asm] DOS VA 0x67015, 227 bytes. */
undefined4 transprm_67015(void)
{
  int click_sound;

  click_sound = 0;
  if (DAT_00161318 == 0x10b) {
    if (DAT_00210a88 == g_transporter_dst_btn) {
      if ((int)g_transporter_dst_btn > 0) {
        click_sound = g_space_env_c;
        DAT_00210a88 = (int)DAT_00210a88 - 1;
        g_transporter_dst_btn = (int)g_transporter_dst_btn - 1;
      }
    } else {
      click_sound = g_space_env_c;
      DAT_00210a88 = (int)DAT_00210a88 - 1;
    }
  } else {
    if (g_transporter_src_count == 0) {
      DAT_00161318 = 0x10b;
      return 0xfffffffe;
    }
    if (g_transporter_src_sel == g_transporter_src_scroll) {
      if ((int)g_transporter_src_scroll > 0) {
        click_sound = g_space_env_c;
        g_transporter_src_sel = (int)g_transporter_src_sel - 1;
        g_transporter_src_scroll = (int)g_transporter_src_scroll - 1;
      }
    } else {
      click_sound = g_space_env_c;
      g_transporter_src_sel = (int)g_transporter_src_sel - 1;
    }
  }
  if (click_sound != 0) {
    sound_play(click_sound, adminmnu_get_dat_102ac4());
  }
  *(byte *)(g_transporter_panel + 0x14) |= 2;
  return 0xfffffffe;
}

/** @brief Moves the selection down one item in the active transporter crew or equipment list.
 *  @note [asm] DOS VA 0x670f8, 277 bytes. */
undefined4 transprm_670f8(void)
{
  int click_sound;

  click_sound = 0;
  if (DAT_00161318 == 0x10b) {
    if ((int)g_transporter_dst_btn + 4 == (int)DAT_00210a88) {
      if ((int)DAT_00210a88 < (int)g_transporter_busy_count - 1) {
        click_sound = g_space_env_c;
        DAT_00210a88 = (int)DAT_00210a88 + 1;
        g_transporter_dst_btn = (int)g_transporter_dst_btn + 1;
      }
    } else if ((int)DAT_00210a88 < (int)g_transporter_busy_count - 1) {
      click_sound = g_space_env_c;
      DAT_00210a88 = (int)DAT_00210a88 + 1;
    }
  } else {
    if (g_transporter_src_count == 0) {
      DAT_00161318 = 0x10b;
      return 0xfffffffe;
    }
    if ((int)g_transporter_src_scroll + 4 == (int)g_transporter_src_sel) {
      if ((int)g_transporter_src_sel < (int)g_transporter_src_count - 1) {
        click_sound = g_space_env_c;
        g_transporter_src_sel = (int)g_transporter_src_sel + 1;
        g_transporter_src_scroll = (int)g_transporter_src_scroll + 1;
      }
    } else if ((int)g_transporter_src_sel < (int)g_transporter_src_count - 1) {
      click_sound = g_space_env_c;
      g_transporter_src_sel = (int)g_transporter_src_sel + 1;
    }
  }
  if (click_sound != 0) {
    sound_play(click_sound, adminmnu_get_dat_102ac4());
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
    screen_draw_image(*(undefined4 *)(&g_transporter_dst_icon_ids + col * 4), 0x1a8, resmgr_entry_ptr(DAT_00210a20, 0xd));
    awayteam_update_span_bounds(*(undefined4 *)(&g_transporter_dst_icon_ids + col * 4), 0x1a8,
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
    *(byte *)(g_transporter_button_c + 0x15) |= 0x10;
  } else {
    *(byte *)(g_transporter_button_c + 0x15) &= 0xef;
  }
  if (g_transporter_dst_scroll >= g_transporter_dst_count - 8) {
    *(byte *)(g_transporter_button_d + 0x15) |= 0x10;
  } else {
    *(byte *)(g_transporter_button_d + 0x15) &= 0xef;
  }
  *(byte *)(g_transporter_button_c + 0x14) |= 4;
  *(byte *)(g_transporter_button_d + 0x14) |= 4;
}

/** @brief Scrolls the transporter destination list up one slot.
 *  @note DOS VA 0x673b8, 69 bytes. */
undefined4 transprm_scroll_destinations_up(void)

{
  
  if (0 < g_transporter_dst_scroll) {
    sound_play(g_space_env_c,adminmnu_get_dat_102ac4());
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
    sound_play(g_space_env_c,adminmnu_get_dat_102ac4());
    g_transporter_dst_scroll = g_transporter_dst_scroll + 1;
    transprm_redraw_destination_slots();
  }
  return 0xffffffff;
}

/** @brief Handles clicks and double-clicks on an equipment row in the transporter room.
 *  @note [asm] DOS VA 0x67449, 288 bytes. */
undefined4 transprm_67449(undefined4 window, int control, int event)
{
  int mouse_event;

  mouse_event = event;
  if (*(int *)(control + 0xc) >= (int)g_transporter_src_count) {
    return 0xffffffff;
  }
  sound_play(g_space_env_a, adminmnu_get_dat_102ac4());
  if (DAT_00161318 != 0x32) {
    DAT_00161318 = 0x32;
  }
  if ((int)(g_game_clock - g_transporter_click_time_a) < 0x7d) {
    if (g_transporter_src_count != 0) {
      speeches_662a2((int)g_transporter_src_scroll + *(int *)(control + 0xc), 0);
    }
    g_transporter_click_time_a = -1;
    return 0xfffffffe;
  }
  if ((int)g_transporter_src_scroll + *(int *)(control + 0xc) < (int)g_transporter_src_count) {
    g_transporter_src_sel = *(int * )(control + 0xc) + (short)g_transporter_src_scroll;
  }
  g_transporter_click_pending = 1;
  *(byte *)(g_transporter_panel + 0x14) |= 2;
  g_transporter_active_list = *(int * )(control + 0xc) + (short)g_transporter_src_scroll;
  *(ushort *)&g_transporter_click_x = *(ushort *)(mouse_event + 0xc);
  g_transporter_click_y = *(undefined2 *)(mouse_event + 0x10);
  g_transporter_click_handled = 0;
  g_transporter_click_time_a = g_game_clock;
  return 0xffffffff;
}

/** @brief Handles clicks and double-clicks on a crew row in the transporter room, assigning double-clicked crew to an open pad.
 *  @note [asm] DOS VA 0x67569, 470 bytes. */
undefined4 transprm_67569(undefined4 window, int control, int event)
{
  int mouse_event;

  mouse_event = event;
  if (*(int *)(control + 0xc) >= (int)g_transporter_busy_count) {
    return 0xffffffff;
  }
  sound_play(g_space_env_a, adminmnu_get_dat_102ac4());
  if (DAT_00161318 != 0x10b) {
    DAT_00161318 = 0x10b;
  }
  if ((int)(g_game_clock - g_transporter_click_time_b) < 0x7d) {
    if (g_transporter_busy_count != 0) {
      for (int pad_slot = 0; pad_slot < 4; ++pad_slot) {
        int *crew_entry;
        int crew_id;

        if (*(int *)(&g_away_team_slots + pad_slot * 0x20) == -1 &&
            *(int *)(&g_pad_slot_84 + pad_slot * 0x20) == -1) {
          undefined4 *list_node;
          int crew_index;
          char voice_file[20];

          crew_index = (int)g_transporter_dst_btn + *(int *)(control + 0xc);
          list_node = (undefined4 *)lists_nth(DAT_00210a80, crew_index);
          crew_entry = (int *)*list_node;
          crew_id = *crew_entry;
          runtime_b0b03(voice_file, "fe09%04x.vac", *(undefined4 *)(&g_transporter_crew_voice_ids + crew_id * 4));
          voice_play(voice_file, 1);
          transprm_picard_spt(crew_index, pad_slot);
          transprm_66995(pad_slot, 1);
          break;
        }
      }
    }
    g_transporter_click_time_b = -1;
    return 0xffffffff;
  }
  if ((int)g_transporter_dst_btn + *(int *)(control + 0xc) < (int)g_transporter_busy_count) {
    DAT_00210a88 = *(int * )(control + 0xc) + (short)g_transporter_dst_btn;
  }
  g_transporter_click_pending = 0;
  *(byte *)(g_transporter_panel + 0x14) |= 2;
  g_transporter_active_list = *(int * )(control + 0xc) + (short)g_transporter_dst_btn;
  *(ushort *)&g_transporter_click_x = *(ushort *)(mouse_event + 0xc);
  g_transporter_click_y = *(undefined2 *)(mouse_event + 0x10);
  g_transporter_click_handled = 0;
  g_transporter_click_time_b = g_game_clock;
  return 0xffffffff;
}

/** active list panel (0x10b = crew, 0x32 = equipment). Was Ghidra DAT_00161318 (DOS 0x161318). */
#define g_transp_list_mode    DAT_00161318 /**< DOS 0x161318: active list panel (0x10b = crew, 0x32 = equipment) */
/** Destination-list button of the transporter screen. [inf] Was Ghidra DAT_00210a84 (DOS 0x210a84). */
#define g_crew_scroll_top     DAT_00210a84 /**< DOS 0x210a84: crew list scroll start index */
/** crew list scroll end index. Was Ghidra DAT_00210a88 (DOS 0x210a88). */
#define g_crew_scroll_bottom  DAT_00210a88 /**< DOS 0x210a88: crew list scroll end index */
/** Scroll offset of the source list. [inf] Was Ghidra DAT_00210a98 (DOS 0x210a98). */
#define g_equip_scroll_top    DAT_00210a98 /**< DOS 0x210a98: equipment list scroll start index */
/** Selected row of the source list. [inf] Was Ghidra DAT_00210a9c (DOS 0x210a9c). */
#define g_equip_scroll_bottom DAT_00210a9c /**< DOS 0x210a9c: equipment list scroll end index */

enum {
  TRANSP_PANEL_CREW      = 0x10b,
  TRANSP_PANEL_EQUIPMENT = 0x32
};
/** @brief Transporter list scroll callback: computes the visible span for the active panel
 *  (crew = 0x10b, equipment = 0x32) and forwards to transprm_67569 or transprm_67449.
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
      scroll_event.visible_span = g_crew_scroll_bottom - g_crew_scroll_top;
      return transprm_67569(window, (int)&scroll_event, user_data);
    }
    else if (g_transp_list_mode == TRANSP_PANEL_EQUIPMENT) {
      scroll_event.visible_span = g_equip_scroll_bottom - g_equip_scroll_top;
      return transprm_67449(window, (int)&scroll_event, user_data);
    }
  }
  return -2;
}

/** @brief Handles clicks and double-clicks on a transporter pad slot, walking double-clicked crew off the pad.
 *  @note [asm] DOS VA 0x677bf, 257 bytes. */
undefined4 transprm_677bf(undefined4 window, int control, int event)
{
  int mouse_event;

  mouse_event = event;
  if (*(int *)(&g_away_team_slots + *(int *)(control + 0xc) * 0x20) == -1) {
    return 0xffffffff;
  }
  if ((int)(g_game_clock - g_transporter_click_time_c) < 0x7d) {
    if (awayteam_sprite_has_path(*(undefined4 *)(&g_pad_slot_88 + *(int *)(control + 0xc) * 0x20)) == 0) {
      transprm_66995(*(int *)(control + 0xc), 0);
      *(undefined4 *)(&g_pad_slot_84 + *(int *)(control + 0xc) * 0x20) =
          *(undefined4 *)(&g_away_team_slots + *(int *)(control + 0xc) * 0x20);
      *(undefined4 *)(&g_away_team_slots + *(int *)(control + 0xc) * 0x20) = 0xffffffff;
    }
    g_transporter_click_time_c = -1;
    return 0xffffffff;
  }
  g_transporter_click_pending = 2;
  g_transporter_active_list = *(undefined4 *)(control + 0xc);
  *(ushort *)&g_transporter_click_x = *(ushort *)(mouse_event + 0xc);
  g_transporter_click_y = *(undefined2 *)(mouse_event + 0x10);
  g_transporter_click_handled = 0;
  g_transporter_click_time_c = g_game_clock;
  return 0xffffffff;
}

/** @brief Handles clicks and double-clicks on the transporter destination strip.
 *  @note [asm] DOS VA 0x678c0, 345 bytes. */
undefined4 transprm_678c0(undefined4 window, undefined4 control, int event)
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
  sound_play(g_space_env_a, adminmnu_get_dat_102ac4());
  if ((int)(g_game_clock - g_transporter_click_time_d) < 0x7d) {
    speeches_66442(g_transporter_dst_scroll + selected_slot, 0);
    g_transporter_click_time_d = -1;
    return 0xffffffff;
  }
  g_transporter_click_pending = 3;
  g_transporter_active_list = selected_slot;
  *(ushort *)&g_transporter_click_x = *(ushort *)(mouse_event + 0xc);
  g_transporter_click_y = *(undefined2 *)(mouse_event + 0x10);
  g_transporter_click_handled = 0;
  g_transporter_click_time_d = g_game_clock;
  return 0xffffffff;
}

undefined4 transprm_67a19(undefined4 param_1,char *param_2,int param_3)

{
  Menu *self;
  void *pvVar4;
  int local_4c;
  int *local_48;
  int local_44;
  undefined4 local_40;
  int local_3c;
  int local_38;
  int local_34;
  int local_30;
  int local_2c;
  int local_28;
  int local_24;
  int local_20;
  int local_1c;
  int local_18;
  uint local_14;

  local_20 = param_3;
  local_14 = false;
  if (g_transporter_active_list != -1) {
    if (*param_2 == '\x04') {
      awaycurs_install_cursor(0,0xffffffff);
      for (local_1c = 0;  true ; local_1c = local_1c + 1) {
        if (3 < local_1c) {
          goto transprm_loop_67b64;
        }
        if ((((*(int * )(&g_pad_slot_6c + local_1c * 0x20) < *(int * )(local_20 + 0xc)) && (*(int * )(local_20 + 0xc) < *(int * )(&g_pad_slot_6c + local_1c * 0x20) + 0x32)) && (*(int * )(local_20 + 0x10) > *(int * )(&g_pad_slot_70 + local_1c * 0x20))) && (*(int * )(local_20 + 0x10) < *(int * )(&g_pad_slot_70 + local_1c * 0x20) + 0x91)) {
          break;
        }
      }
      if (!!(g_transporter_click_pending)) {
        goto transprm_loop_67b56;
      }
      if ((*(int *)(&g_away_team_slots + local_1c * 0x20) == -1) && (*(int *)(&g_pad_slot_84 + local_1c * 0x20) == -1)) {
        goto transprm_loop_67b44;
      }
      for (local_18 = 0;
          (local_18 < 4 && ((*(int *)(&g_away_team_slots + local_18 * 0x20) != -1 || (*(int *)(&g_pad_slot_84 + local_18 * 0x20) != -1)))); local_18 = local_18 + 1) {
      }
      if (local_18 != 4) {
        local_1c = local_18;
      transprm_loop_67b44:
        transprm_picard_spt(g_transporter_active_list,local_1c);
      transprm_loop_67b56:
        local_14 = true;
      }
    transprm_loop_67b64:
      if (!local_14) {
        if ((!((((*(int * )(local_20 + 0xc) <= 0x32) || (0x1a0 < *(int * )(local_20 + 0xc))) || (*(int * )(local_20 + 0x10) <= 0x12c)))) && !((0x19d < *(int * )(local_20 + 0x10)))) {
          if (g_transporter_click_pending == '\x02') {
            if (*(int *)(&g_away_team_slots + g_transporter_active_list * 0x20) != -1) {
              transprm_6678a(g_transporter_active_list);
            }
          }
          else if (g_transporter_click_pending == '\x03') {
            speeches_66442(g_transporter_dst_scroll + g_transporter_active_list,0);
          }
        }
        else if (((*(int *)(g_transporter_pad_window + 0x1e) >> 0x10 < *(int *)(local_20 + 0xc)) && (*(int *)(local_20 + 0xc) < *(int *)(g_transporter_pad_window + 0x22) >> 0x10)) && ((*(int *)(g_transporter_pad_window + 0x20) >> 0x10 < *(int *)(local_20 + 0x10) && ((*(int *)(local_20 + 0x10) < *(int *)(g_transporter_pad_window + 0x24) >> 0x10 && (g_transporter_click_pending == '\x01')))))) {
          speeches_662a2(g_transporter_active_list,0);
        }
      }
      g_transporter_active_list = 0xffffffff;
      g_transporter_click_x = 0xffff;
      g_transporter_click_y = 0xffff;
      return 0xffffffff;
    }
    if ((((g_transporter_click_x != -1) && (g_transporter_click_handled == 0)) && (g_transporter_enabled == 0)) && ((0xf < runtime_b595a((signed char)g_transporter_click_x - *(int *)(local_20 + 0xc)) || (0xf < runtime_b595a((short)g_transporter_click_y - *(int *)(local_20 + 0x10)))))) {
      switch (g_transporter_click_pending) {
        case '\0':
          local_40 = *(undefined4 *)*(undefined4 *)lists_nth(DAT_00210a80,g_transporter_active_list);
          break;
        case '\x01':
          local_40 = *(undefined4 *)*(undefined4 *)lists_nth(g_transporter_src_list,g_transporter_active_list);
          break;
        case '\x02':
          local_40 = *(undefined4 *)(&g_away_team_slots + g_transporter_active_list * 0x20);
          break;
        case '\x03':
          local_40 = *(undefined4 *)*(undefined4 *)lists_nth(g_transporter_dst_list,g_transporter_active_list);
      }
      pvVar4 = util_alloc_zeroed(0xb8,"..\\bridge\\transprm.cpp",0x589);
      if (pvVar4 != (void *)0x0) {
        local_48 = sprite_init(pvVar4,newwins_icon_file(local_40),0);
      }
      else {
        local_48 = (int *)0x0;
      }
      sprite_update_all(&g_sprite_list,1);
      awaycurs_install_cursor(local_48,local_40);
      if (local_48 != (int *)0x0) {
        self = (Menu *)sprite_destroy(local_48,0);
        util_free(self);
      }
      g_transporter_click_handled = 1;
    }
  }
  return 0xffffffff;
}

/** @brief Handles mouse press, drag, and hover events on the transporter energize console bar.
 *  @note [asm] DOS VA 0x67e6e, 456 bytes. */
undefined4 transprm_67e6e(undefined4 window, undefined1 *control, int event)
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
      if (g_transporter_enabled == 0 || (g_transporter_sound_a != 0 && (sttng_142c8(g_transporter_sound_a) & 1) != 0)) {
        if (runtime_b595a(((int)g_transporter_selected_id >> 0x10) - *(int *)(mouse_event + 0x10)) > 0x14) {
          for (pad_slot = 0; pad_slot < 4; ++pad_slot) {
            if (*(int *)(&g_away_team_slots + pad_slot * 0x20) != -1) {
              if (awayteam_sprite_has_path(*(undefined4 *)(&g_pad_slot_88 + pad_slot * 0x20)) != 0) {
                return 0xfffffffe;
              }
            }
          }
          for (pad_slot = 0; pad_slot < 4; ++pad_slot) {
            if (*(int *)(&g_away_team_slots + pad_slot * 0x20) != -1) {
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

extern char * PTR_s_Bridge_00161348;
/** @brief (not yet identified)
 *  @note DOS VA 0x68036, 212 bytes. */
int transprm_68036(void)

{
  void *pvVar1;
  int local_30;
  int local_2c;
  int local_28;
  int local_24;
  int local_20;
  int local_1c;
  int *local_18;
  int local_14;

  speeches_66154();
  pvVar1 = util_alloc_zeroed(0x90,"..\\bridge\\transprm.cpp",0x5e7);
  if (pvVar1 != (void *)0x0) {
    local_18 = newwins_build_popup_menu((PopupMenu *)pvVar1, 0, 0x6f,
                                     (PopupMenuRow *)&PTR_s_Bridge_00161348, 3);
  }
  else {
    local_18 = (int *)0x0;
  }
  local_2c = (int)(short)newwins_run_window_events(local_18,1);
  if (local_18 != (int *)0x0) {
    util_free(((Menu *)newwins_popup_destroy(local_18,0)));
  }
  if (local_2c == -3) {
    local_2c = -2;
  }
  speeches_661f2();
  if (local_2c != -2) {
    awaycurs_select_cursor(0xffffffff,0);
  }
  return local_2c;
}

/** @brief Per-frame tick for the transporter map scanlines and ambient speech cues.
 *  @note [asm] DOS VA 0x6810a, 514 bytes. */
undefined4 transprm_6810a(int tick_speech, undefined4 unused_a, undefined4 unused_b)
{
  int scan_complete;

  scan_complete = 0;
  if (g_transporter_sound_b != 0 && (sttng_142c8(g_transporter_sound_b) & 1) != 0) {
    if ((int)g_transporter_anim_deadline < (int)g_game_clock) {
      if ((int)g_transporter_src_pos < (int)g_transporter_src_target) {
        sprite_place(g_transporter_src_sprite, 0xeb, g_transporter_src_pos, 0);
        g_transporter_src_pos = (int)g_transporter_src_pos + 2;
      } else if (((int)g_transporter_slot_pos_table >> 0x10) == (int)g_transporter_src_target) {
        g_transporter_src_pos = 0x129;
      } else {
        if (g_transporter_flag_74 == 0) {
          sprite_place(g_transporter_src_sprite, 0xeb, g_transporter_src_target, 0);
          g_transporter_flag_74 = 1;
          if (g_transporter_flag_78 != 0) {
            scan_complete = 1;
          }
        }
        if ((int)g_transporter_dst_pos < (int)g_transporter_dst_target) {
          sprite_place(g_transporter_dst_sprite, g_transporter_dst_pos, 0x19e, 0);
          g_transporter_dst_pos = (int)g_transporter_dst_pos + 3;
        } else if (g_transporter_flag_78 == 0) {
          sprite_place(g_transporter_dst_sprite, g_transporter_dst_target, 0x19e, 0);
          g_transporter_flag_78 = 1;
          if (g_transporter_flag_74 != 0) {
            scan_complete = 1;
          }
        }
      }
      g_transporter_anim_deadline = g_game_clock + 0x14;
    }
    if (scan_complete) {
      sprite_place(g_transporter_sound_a, g_transporter_dst_target, (int)g_transporter_src_target + 0x12, 0);
      newwins_sprite_show(g_transporter_sound_a);
      sprite_set_animation(g_transporter_sound_a, 1);
      sound_stop(g_transporter_loop_sound);
      voice_play("fe0900b3.vac", 1);
    }
  }
  if (tick_speech == 0) {
    return 0xffffffff;
  }
  switch (speeches_66098()) {
  case 1:
    speeches_66154();
    break;
  case 3:
    speeches_661f2();
    break;
  }
  return 0xffffffff;
}

/** @brief Event filter that swallows clicks while the destination planet map overlay is visible.
 *  @note [asm] DOS VA 0x6830c, 73 bytes. */
undefined4 transprm_6830c(void)
{
  return (g_transporter_sound_b != 0 && (sttng_142c8(g_transporter_sound_b) & 1) != 0) ? 0xfffffffe : 0xffffffff;
}

/** @brief Switches the transporter console between the crew/equipment roster and the destination map view.
 *  @note [asm] DOS VA 0x68355, 1371 bytes. */
undefined4 transprm_68355(int play_click, int control, undefined4 unused_event)
{
  int btn_left_art;
  int btn_right_art;

  if (play_click != 0) {
    sound_play(g_bridge_level21, adminmnu_get_dat_102ac4());
  }
  sound_stop(g_transporter_loop_sound);
  g_transporter_enabled = *(int *)(control + 0xc);
  if (g_transporter_enabled == 0) {
    btn_left_art = resmgr_entry_ptr(DAT_00210a20, 0xf);
    btn_right_art = resmgr_entry_ptr(DAT_00210a20, 0x10);
    if (g_transporter_sound_b != 0) {
      sprite_hide(g_transporter_src_sprite);
      sprite_hide(g_transporter_dst_sprite);
      sprite_hide(g_transporter_sound_a);
      newwins_run_window_events(&g_main_window, 0);
      sprite_hide(g_transporter_sound_b);
    }
    *(byte *)(g_transporter_panel + 0x14) |= 2;
  } else {
    btn_left_art = resmgr_entry_ptr(DAT_00210a20, 0xe);
    btn_right_art = resmgr_entry_ptr(DAT_00210a20, 0x11);
    int world_idx = g_vmstate->beamWorld;
    if (world_idx == -1) {
      world_idx = 0;
    }
    if (g_transporter_sound_b == 0) {
      byte event_item[12];
      undefined4 event_arg;
      code *event_cb;
      g_transporter_sound_b = (undefined4)new("..\\bridge\\transprm.cpp", 0x664) NEW_sprite_23ce6_b8("tmaps.spr", 1);
      *(byte *)(g_transporter_sound_b + 0x15) |= 0x20;
      event_item[0] = 3;
      event_arg = 0;
      event_cb = (code *)transprm_6830c;
      newwins_add_item(g_transporter_sound_b, event_item);
      event_item[0] = 4;
      event_arg = 0;
      event_cb = (code *)transprm_6830c;
      newwins_add_item(g_transporter_sound_b, event_item);
      event_item[0] = 1;
      event_arg = 0;
      event_cb = (code *)transprm_6830c;
      newwins_add_item(g_transporter_sound_b, event_item);
      sprite_set_animation(g_transporter_sound_b, world_idx);
      g_transporter_dst_sprite = (undefined4)new("..\\bridge\\transprm.cpp", 0x66d) NEW_sprite_23ce6_b8("beamvert.spr", 1);
      *(byte *)(g_transporter_dst_sprite + 0x15) |= 4;
      g_transporter_src_sprite = (undefined4)new("..\\bridge\\transprm.cpp", 0x66f) NEW_sprite_23ce6_b8("beamhori.spr", 1);
      *(byte *)(g_transporter_src_sprite + 0x15) |= 4;
      g_transporter_sound_a = (undefined4)new("..\\bridge\\transprm.cpp", 0x671) NEW_sprite_23ce6_b8("tranblip.spr", 1);
      *(byte *)(g_transporter_sound_a + 0x15) |= 0x20;
      adminmnu_set_layer(g_transporter_sound_b, 0xfffffc13);
      adminmnu_set_layer(g_transporter_sound_a, 0xfffffc12);
      adminmnu_set_layer(g_transporter_src_sprite, 0xfffffc11);
      adminmnu_set_layer(g_transporter_dst_sprite, 0xfffffc11);
    }
    sprite_hide(g_transporter_sound_a);
    sprite_hide(g_transporter_dst_sprite);
    sprite_hide(g_transporter_src_sprite);
    sprite_place(g_transporter_src_sprite, 0xeb, 0x129, 0);
    sprite_place(g_transporter_dst_sprite, 0x33, 0x19e, 0);
    sprite_set_animation(g_transporter_sound_b, world_idx);
    newwins_sprite_show(g_transporter_sound_b);
    newwins_run_window_events(&g_main_window, 0);
    newwins_sprite_show(g_transporter_dst_sprite);
    newwins_sprite_show(g_transporter_src_sprite);
    g_transporter_flag_74 = 0;
    g_transporter_flag_78 = 0;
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
  screen_draw_image(*(int *)(g_transporter_label_a + 0x1e) >> 0x10, *(int *)(g_transporter_label_a + 0x20) >> 0x10, btn_left_art);
  screen_draw_image(*(int *)(g_transporter_label_b + 0x1e) >> 0x10, *(int *)(g_transporter_label_b + 0x20) >> 0x10, btn_right_art);
  awayteam_update_span_bounds(*(int *)(g_transporter_label_a + 0x1e) >> 0x10, *(int *)(g_transporter_label_a + 0x20) >> 0x10,
                              *(int *)(g_transporter_label_a + 0x22) >> 0x10, *(int *)(g_transporter_label_a + 0x24) >> 0x10);
  awayteam_update_span_bounds(*(int *)(g_transporter_label_b + 0x1e) >> 0x10, *(int *)(g_transporter_label_b + 0x20) >> 0x10,
                              *(int *)(g_transporter_label_b + 0x22) >> 0x10, *(int *)(g_transporter_label_b + 0x24) >> 0x10);
  return 0xfffffffe;
}

/** A window event and its callback argument as stored by the DOS window manager. */
struct TransportWindowEvent {
  unsigned char kind;
  unsigned char reserved_01[3];
  unsigned int registration;
  unsigned int reserved_08;
  undefined4 argument;
  code *callback;
};

/** Raw storage and the saved null check used for constructing each control. */
struct TransportControlStorage {
  int *checked;
  int *allocated;
};

/** Window construction scratch for the transporter room. */
struct TransportPanelFrame {
  int *transporterDoor;
  int *roomDoor;
  int *nextDestination;
  int *previousDestination;
  int *destinationPane;
  int *coordinates;
  int *lowerListButton;
  int *upperListButton;
  int *listBackdrop;
  int *listScrollArea;
  int *rightListRow;
  TransportControlStorage rightListRowStorage;
  int *leftListRow;
  TransportControlStorage leftListRowStorage;
  int *equipmentSelector;
  int *crewSelector;
  int *background;
  int *bottomPane;
  int *padHotspot;
  TransportControlStorage padHotspotStorage;
  TransportWindowEvent event;
  int *childWindow;
  int *padPane;
  int *controlPane;
  unsigned int reserved_84;
  int index;
  TransportControlStorage topPaneStorage;
  TransportControlStorage bottomPaneStorage;
  TransportControlStorage backgroundStorage;
  TransportControlStorage crewSelectorStorage;
  TransportControlStorage equipmentSelectorStorage;
  TransportControlStorage listScrollAreaStorage;
  TransportControlStorage listBackdropStorage;
  TransportControlStorage upperListButtonStorage;
  TransportControlStorage lowerListButtonStorage;
  TransportControlStorage coordinatesStorage;
  TransportControlStorage destinationPaneStorage;
  TransportControlStorage previousDestinationStorage;
  TransportControlStorage nextDestinationStorage;
  TransportControlStorage roomDoorStorage;
  TransportControlStorage transporterDoorStorage;
  int *topPane;
};

struct MrgArchive;
void *resmgr_entry_ptr(MrgArchive *archive, short entry_index);

/** Build the transporter room's panes, hotspots, list buttons, and door sprites.
 *  @note DOS VA 0x688b0, 3115 bytes. */
void transprm_build_room_controls(undefined4 screen_window)
{
  TransportPanelFrame frame;
  frame.event.reserved_01[0] = 0;
  frame.event.reserved_01[1] = 0;
  frame.event.reserved_01[2] = 0;
  frame.event.registration = 0;
  frame.event.reserved_08 = 0;

  frame.event.kind = 1;
  frame.event.argument = 0;
  frame.event.callback = (code *)(transprm_67a19);
  newwins_add_item(screen_window,(byte *)&frame.event);
  frame.event.kind = 4;
  frame.event.argument = 0;
  frame.event.callback = (code *)(transprm_67a19);
  newwins_add_item(screen_window,(byte *)&frame.event);
  frame.event.kind = 10;
  frame.event.argument = 0;
  frame.event.callback = (code *)(transprm_6810a);
  newwins_add_item(screen_window,(byte *)&frame.event);
  /* Create the upper pane and the four transporter pad hotspots. */
  frame.topPaneStorage.allocated = (int *)util_alloc_zeroed(0x38,"..\\bridge\\transprm.cpp",0x6c0);
  frame.topPaneStorage.checked = frame.topPaneStorage.allocated;
  if (frame.topPaneStorage.checked) {
    frame.topPane = newwins_window_init(frame.topPaneStorage.allocated,screen_window,0,0,DAT_00105340 - 1,0x11f,0);
  }
  else {
    frame.topPane = frame.topPaneStorage.checked;
  }
  frame.padPane = frame.topPane;
  for (frame.index = 0; frame.index < 4; ++frame.index) {
    frame.padHotspotStorage.allocated = (int *)util_alloc_zeroed(0x38,"..\\bridge\\transprm.cpp",0x6c3);
    frame.padHotspotStorage.checked = frame.padHotspotStorage.allocated;
    if (frame.padHotspotStorage.checked) {
      frame.padHotspot = newwins_window_init(
        frame.padHotspotStorage.allocated, frame.padPane,
        *(undefined4 *)(&g_pad_slot_6c + frame.index * 0x20),
        *(undefined4 *)(&g_pad_slot_70 + frame.index * 0x20),
        *(int *)(&g_pad_slot_6c + frame.index * 0x20) + 0x32,
        *(int *)(&g_pad_slot_70 + frame.index * 0x20) + 0x91, 0);
    }
    else {
      frame.padHotspot = frame.padHotspotStorage.checked;
    }
    frame.childWindow = frame.padHotspot;
    frame.event.kind = 3;
    frame.event.argument = (undefined4)frame.index;
    frame.event.callback = (code *)(transprm_677bf);
    newwins_add_item(frame.childWindow,(byte *)&frame.event);
  }
  /* Create the lower pane with list selectors, rows, and scroll controls. */
  frame.bottomPaneStorage.allocated = (int *)util_alloc_zeroed(0x38,"..\\bridge\\transprm.cpp",0x6ca);
  frame.bottomPaneStorage.checked = frame.bottomPaneStorage.allocated;
  if (frame.bottomPaneStorage.checked) {
    frame.bottomPane = newwins_window_init(frame.bottomPaneStorage.allocated,screen_window,0,0x120,DAT_00105340 - 1,DAT_00105344 - 1,0);
  }
  else {
    frame.bottomPane = frame.bottomPaneStorage.checked;
  }
  frame.controlPane = frame.bottomPane;
  frame.backgroundStorage.allocated = (int *)util_alloc_zeroed(0x38,"..\\bridge\\transprm.cpp",0x6d3);
  frame.backgroundStorage.checked = frame.backgroundStorage.allocated;
  if (frame.backgroundStorage.checked) {
    frame.background = newwins_window_init(frame.backgroundStorage.allocated,frame.controlPane,1,0x120,2,0x121,0);
  }
  else {
    frame.background = frame.backgroundStorage.checked;
  }
  g_transporter_panel = (undefined4)(frame.background);
  frame.event.kind = 8;
  frame.event.argument = 0;
  frame.event.callback = (code *)(transprm_66bdd);
  newwins_add_item(g_transporter_panel,(byte *)&frame.event);
  frame.crewSelectorStorage.allocated = (int *)util_alloc_zeroed(0x38,"..\\bridge\\transprm.cpp",0x6d6);
  frame.crewSelectorStorage.checked = frame.crewSelectorStorage.allocated;
  if (frame.crewSelectorStorage.checked) {
    frame.crewSelector = newwins_window_init(frame.crewSelectorStorage.allocated,frame.controlPane,7,0x47,0x34,0x86,0);
  }
  else {
    frame.crewSelector = frame.crewSelectorStorage.checked;
  }
  g_transporter_label_b = (undefined4)(frame.crewSelector);
  frame.event.kind = 3;
  frame.event.argument = 1;
  frame.event.callback = (code *)(transprm_68355);
  newwins_add_item(g_transporter_label_b,(byte *)&frame.event);
  frame.equipmentSelectorStorage.allocated = (int *)util_alloc_zeroed(0x38,"..\\bridge\\transprm.cpp",0x6d9);
  frame.equipmentSelectorStorage.checked = frame.equipmentSelectorStorage.allocated;
  if (frame.equipmentSelectorStorage.checked) {
    frame.equipmentSelector = newwins_window_init(frame.equipmentSelectorStorage.allocated,frame.controlPane,7,0xc,0x34,0x4b,0);
  }
  else {
    frame.equipmentSelector = frame.equipmentSelectorStorage.checked;
  }
  g_transporter_label_a = (undefined4)(frame.equipmentSelector);
  frame.event.kind = 3;
  frame.event.argument = 0;
  frame.event.callback = (code *)(transprm_68355);
  newwins_add_item(g_transporter_label_a,(byte *)&frame.event);
  for (frame.index = 0; frame.index < 5; ++frame.index) {
    frame.leftListRowStorage.allocated = (int *)util_alloc_zeroed(0x38,"..\\bridge\\transprm.cpp",0x6dd);
    frame.leftListRowStorage.checked = frame.leftListRowStorage.allocated;
    if (frame.leftListRowStorage.checked) {
      frame.leftListRow = newwins_window_init(frame.leftListRowStorage.allocated,frame.controlPane,0x3c,frame.index * 0x17 + 0xc,0xc4,frame.index * 0x17 + 0x22 ,0);
    }
    else {
      frame.leftListRow = frame.leftListRowStorage.checked;
    }
    frame.childWindow = frame.leftListRow;
    frame.event.kind = 3;
    frame.event.argument = (undefined4)frame.index;
    frame.event.callback = (code *)(transprm_67449);
    newwins_add_item(frame.childWindow,(byte *)&frame.event);
    frame.rightListRowStorage.allocated = (int *)util_alloc_zeroed(0x38,"..\\bridge\\transprm.cpp",0x6df);
    frame.rightListRowStorage.checked = frame.rightListRowStorage.allocated;
    if (frame.rightListRowStorage.checked) {
      frame.rightListRow = newwins_window_init(frame.rightListRowStorage.allocated,frame.controlPane,0x107,frame.index * 0x17 + 0xc,399,frame.index * 0x17 + 0x22 ,0);
    }
    else {
      frame.rightListRow = frame.rightListRowStorage.checked;
    }
    frame.childWindow = frame.rightListRow;
    frame.event.kind = 3;
    frame.event.argument = (undefined4)frame.index;
    frame.event.callback = (code *)(transprm_67569);
    newwins_add_item(frame.childWindow,(byte *)&frame.event);
  }
  frame.listScrollAreaStorage.allocated = (int *)util_alloc_zeroed(0x38,"..\\bridge\\transprm.cpp",0x6e2);
  frame.listScrollAreaStorage.checked = frame.listScrollAreaStorage.allocated;
  if (frame.listScrollAreaStorage.checked) {
    frame.listScrollArea = newwins_window_init(frame.listScrollAreaStorage.allocated,frame.controlPane,0xd0,5,0x104,0x39,0);
  }
  else {
    frame.listScrollArea = frame.listScrollAreaStorage.checked;
  }
  frame.childWindow = frame.listScrollArea;
  frame.event.kind = 3;
  frame.event.argument = 0;
  frame.event.callback = (code *)(transprm_scroll_callback);
  newwins_add_item(frame.childWindow,(byte *)&frame.event);
  frame.listBackdropStorage.allocated = (int *)util_alloc_zeroed(0x38,"..\\bridge\\transprm.cpp",0x6e5);
  frame.listBackdropStorage.checked = frame.listBackdropStorage.allocated;
  if (frame.listBackdropStorage.checked) {
    frame.listBackdrop = newwins_window_init(frame.listBackdropStorage.allocated,frame.controlPane,0xcb,7,0xff,0x38,0);
  }
  else {
    frame.listBackdrop = frame.listBackdropStorage.checked;
  }
  frame.childWindow = frame.listBackdrop;
  frame.upperListButtonStorage.allocated = (int *)util_alloc_zeroed(0x4c,"..\\bridge\\transprm.cpp",0x6e6);
  frame.upperListButtonStorage.checked = frame.upperListButtonStorage.allocated;
  if (frame.upperListButtonStorage.checked) {
    frame.upperListButton = newwins_button_init(frame.upperListButtonStorage.allocated,frame.controlPane,0xd2,0x47,0x101,0x5e,(int)resmgr_entry_ptr((MrgArchive *)DAT_00210a20, (short)0),(int)resmgr_entry_ptr((MrgArchive *)DAT_00210a20, (short)1),(int)resmgr_entry_ptr((MrgArchive *)DAT_00210a20, (short)2),transprm_67015);
  }
  else {
    frame.upperListButton = frame.upperListButtonStorage.checked;
  }
  g_transporter_button_a = (undefined4)(frame.upperListButton);
  frame.lowerListButtonStorage.allocated = (int *)util_alloc_zeroed(0x4c,"..\\bridge\\transprm.cpp",0x6ed);
  frame.lowerListButtonStorage.checked = frame.lowerListButtonStorage.allocated;
  if (frame.lowerListButtonStorage.checked) {
    frame.lowerListButton = newwins_button_init(frame.lowerListButtonStorage.allocated,frame.controlPane,0xd2,0x5f,0x101,0x76,(int)resmgr_entry_ptr((MrgArchive *)DAT_00210a20, (short)3),(int)resmgr_entry_ptr((MrgArchive *)DAT_00210a20, (short)4),(int)resmgr_entry_ptr((MrgArchive *)DAT_00210a20, (short)5),transprm_670f8);
  }
  else {
    frame.lowerListButton = frame.lowerListButtonStorage.checked;
  }
  g_transporter_button_b = (undefined4)(frame.lowerListButton);
  /* Install the coordinate controls and destination selector. */
  frame.coordinatesStorage.allocated = (int *)util_alloc_zeroed(0x38,"..\\bridge\\transprm.cpp",0x6f5);
  frame.coordinatesStorage.checked = frame.coordinatesStorage.allocated;
  if (frame.coordinatesStorage.checked) {
    frame.coordinates = newwins_window_init(frame.coordinatesStorage.allocated,frame.controlPane,0x1a2,3,0x21e,0x77,0);
  }
  else {
    frame.coordinates = frame.coordinatesStorage.checked;
  }
  frame.childWindow = frame.coordinates;
  frame.event.kind = 3;
  frame.event.argument = 0;
  frame.event.callback = (code *)(transprm_67e6e);
  newwins_add_item(frame.childWindow,(byte *)&frame.event);
  frame.event.kind = 6;
  frame.event.argument = 0;
  frame.event.callback = (code *)(transprm_67e6e);
  newwins_add_item(frame.childWindow,(byte *)&frame.event);
  frame.event.kind = 7;
  frame.event.argument = 0;
  frame.event.callback = (code *)(transprm_67e6e);
  newwins_add_item(frame.childWindow,(byte *)&frame.event);
  frame.event.kind = 1;
  frame.event.argument = 0;
  frame.event.callback = (code *)(transprm_67e6e);
  newwins_add_item(frame.childWindow,(byte *)&frame.event);
  frame.destinationPaneStorage.allocated = (int *)util_alloc_zeroed(0x38,"..\\bridge\\transprm.cpp",0x6fd);
  frame.destinationPaneStorage.checked = frame.destinationPaneStorage.allocated;
  if (frame.destinationPaneStorage.checked) {
    frame.destinationPane = newwins_window_init(frame.destinationPaneStorage.allocated,frame.controlPane,0x47,0x88,0x23a,0xb7,0);
  }
  else {
    frame.destinationPane = frame.destinationPaneStorage.checked;
  }
  g_transporter_pad_window = (undefined4)(frame.destinationPane);
  frame.event.kind = 3;
  frame.event.argument = (undefined4)frame.index;
  frame.event.callback = (code *)(transprm_678c0);
  newwins_add_item(g_transporter_pad_window,(byte *)&frame.event);
  frame.previousDestinationStorage.allocated = (int *)util_alloc_zeroed(0x4c,"..\\bridge\\transprm.cpp",0x700);
  frame.previousDestinationStorage.checked = frame.previousDestinationStorage.allocated;
  if (frame.previousDestinationStorage.checked) {
    frame.previousDestination = newwins_button_init(frame.previousDestinationStorage.allocated,frame.controlPane,0x129,0x88,0x140,0xbc,(int)resmgr_entry_ptr((MrgArchive *)DAT_00210a20, (short)6),(int)resmgr_entry_ptr((MrgArchive *)DAT_00210a20, (short)7),(int)resmgr_entry_ptr((MrgArchive *)DAT_00210a20, (short)8),transprm_scroll_destinations_up);
  }
  else {
    frame.previousDestination = frame.previousDestinationStorage.checked;
  }
  g_transporter_button_c = (undefined4)(frame.previousDestination);
  frame.nextDestinationStorage.allocated = (int *)util_alloc_zeroed(0x4c,"..\\bridge\\transprm.cpp",0x707);
  frame.nextDestinationStorage.checked = frame.nextDestinationStorage.allocated;
  if (frame.nextDestinationStorage.checked) {
    frame.nextDestination = newwins_button_init(frame.nextDestinationStorage.allocated,frame.controlPane,0x141,0x88,0x15a,0xbc,(int)resmgr_entry_ptr((MrgArchive *)DAT_00210a20, (short)9),(int)resmgr_entry_ptr((MrgArchive *)DAT_00210a20, (short)10),(int)resmgr_entry_ptr((MrgArchive *)DAT_00210a20, (short)0xb),transprm_scroll_destinations_down);
  }
  else {
    frame.nextDestination = frame.nextDestinationStorage.checked;
  }
  g_transporter_button_d = (undefined4)(frame.nextDestination);
  /* The door sprites participate in the window animation and event loop. */
  frame.roomDoorStorage.allocated = (int *)util_alloc_zeroed(0xb8,"..\\bridge\\transprm.cpp",0x70e);
  frame.roomDoorStorage.checked = frame.roomDoorStorage.allocated;
  if (frame.roomDoorStorage.checked) {
    frame.roomDoor = sprite_init(frame.roomDoorStorage.allocated,"tdoor.spr",0);
  }
  else {
    frame.roomDoor = frame.roomDoorStorage.checked;
  }
  g_transporter_room_door = (undefined4)(frame.roomDoor);
  adminmnu_set_layer(g_transporter_room_door,0xfffffc18);
  newwins_sprite_show(g_transporter_room_door);
  frame.transporterDoorStorage.allocated = (int *)util_alloc_zeroed(0xb8,"..\\bridge\\transprm.cpp",0x712);
  frame.transporterDoorStorage.checked = frame.transporterDoorStorage.allocated;
  if (frame.transporterDoorStorage.checked) {
    frame.transporterDoor = sprite_init(frame.transporterDoorStorage.allocated,"trnsdoor.spr",0);
  }
  else {
    frame.transporterDoor = frame.transporterDoorStorage.checked;
  }
  g_transporter_sprite = (undefined4)(frame.transporterDoor);
  frame.event.kind = 3;
  frame.event.argument = 0;
  frame.event.callback = (code *)(transprm_68036);
  newwins_add_item(g_transporter_sprite,(byte *)&frame.event);
  frame.event.kind = 6;
  frame.event.argument = (undefined4)(g_transporter_sprite);
  frame.event.callback = (code *)(speeches_66058);
  newwins_add_item(g_transporter_sprite,(byte *)&frame.event);
  frame.event.kind = 7;
  frame.event.argument = 0;
  frame.event.callback = (code *)(speeches_66058);
  newwins_add_item(g_transporter_sprite,(byte *)&frame.event);
  newwins_sprite_show(g_transporter_sprite);
  return;
}

/** @brief Collects all occupied transporter pad sprites and runs the beam-out energize effect.
 *  @note [asm] DOS VA 0x694db, 129 bytes. Mac TrekGame.ppc: 0x180460. */
void transprm_694db(void)
{
  undefined4 pad_sprites[4];
  int sprite_count;
  int pad_slot;

  sprite_count = 0;
  newwins_run_window_events(&g_main_window, 0);
  for (pad_slot = 0; pad_slot < 4; ++pad_slot) {
    if (*(int *)(&g_away_team_slots + pad_slot * 0x20) != -1) {
      pad_sprites[sprite_count++] = *(undefined4 *)(&g_pad_slot_88 + pad_slot * 0x20);
    }
  }
  energize_run_sprite_effect((int *)pad_sprites, sprite_count, 1, (code *)0, 0);
}

/** @brief Animates the three transporter console energy sliders upward while playing the energize sound.
 *  @note [asm] DOS VA 0x6955c, 279 bytes. */
void transprm_6955c(void)
{
  int slider_idx;
  int slider_y;
  int next_tick;

  if (g_transporter_flag_310 != 0) {
    sound_play(g_transporter_flag_310, g_sound_volume);
  }
  next_tick = g_game_clock + 3;
  slider_y = 0x18c;
  while (slider_y > 0x124) {
    if (next_tick < (int)g_game_clock) {
      for (slider_idx = 0; slider_idx < 3; ++slider_idx) {
        screen_draw_image(slider_idx * 0x2e + 0x1a6, slider_y, resmgr_entry_ptr(DAT_00210a20, 0xc));
      }
      awayteam_update_span_bounds(0x1a6, slider_y, 0x230, slider_y + 3);
      slider_y -= 3;
      if (slider_y < 0x169 && slider_y > 0x15a) {
        slider_y = 0x15a;
      }
      newwins_run_window_events(&g_main_window, 0);
      sprite_2769f();
      next_tick = g_game_clock + 3;
    }
  }
  while (sound_is_playing(g_transporter_flag_310)) {
    sounds_service();
  }
}

/** @brief Destroys and clears all preview sprites attached to a transporter list.
 *  @note [asm] DOS VA 0x69673, 104 bytes. */
void transprm_69673(Menu *node)
{
  while (node != (Menu *)0) {
    if (*(Sprite **)&node->field_0x4 != (Sprite *)0) {
      delete *(Sprite **)&node->field_0x4;
    }
    *(undefined4 *)&node->field_0x4 = 0;
    node = *(Menu **)((int)&node->field5_0x6 + 2);
  }
}

/** One of the four transporter pad slots (0x20 bytes each, DOS 0x160f80). */
struct TranspPadSlot {
  int crew_obj_id;       /**< +0x00 object ID assigned to this pad (-1 = empty) */
  int pad_state;         /**< +0x04 pad state (-1 = idle) */
  int sprite_ptr;        /**< +0x08 active beam-out sprite handle (0 = none) */
  byte reserved[0x14];   /**< +0x0c..+0x1f */
};

/** Transporter room sound-effect table entry (0x0c bytes each, DOS 0x1612e4). */
struct TranspSoundEntry {
  char *filename;        /**< +0x00 .rac/.voc filename */
  signed char flag;      /**< +0x04 load flag passed to sound_load_sample */
  byte pad[3];
  undefined4 handle;     /**< +0x08 loaded sample handle (DOS 0x1612ec + i*0xc) */
};

/** Array of away-team member slots shown by the transporter screen. [inf] Was Ghidra g_pad_slot_80 (DOS 0x160f80). */
#define g_transp_pads         ((TranspPadSlot *)&DAT_00160f80)
/** Global transp sounds. [inf] Was Ghidra DAT_001612e4 (DOS 0x1612e4). */
#define g_transp_sounds       ((TranspSoundEntry *)&DAT_001612e4)
/** opened transp.mrg resource archive. Was Ghidra DAT_00210a20 (DOS 0x210a20). */
#define g_transp_mrg          DAT_00210a20 /**< DOS 0x210a20: opened transp.mrg resource archive */
/** crew remaining on ship. Was Ghidra DAT_00210a80 (DOS 0x210a80). */
#define g_transp_crew_avail   DAT_00210a80 /**< DOS 0x210a80: crew remaining on ship */
/** crew selected for away team. Was Ghidra DAT_00210aac (DOS 0x210aac). */
#define g_transp_crew_away    DAT_00210aac /**< DOS 0x210aac: crew selected for away team */
/** Head of the 'beam from' name list (TransporterListNode chain). [inf] Was Ghidra DAT_00210a90 (DOS 0x210a90). */
#define g_transp_equip_avail  DAT_00210a90 /**< DOS 0x210a90: equipment remaining on ship */
/** Head of the 'beam to' name list. [inf] Was Ghidra DAT_00210aa8 (DOS 0x210aa8). */
#define g_transp_equip_away   DAT_00210aa8 /**< DOS 0x210aa8: equipment selected for away team */
/** active list panel (0x10b = crew, 0x32 = equipment). Was Ghidra DAT_00161318 (DOS 0x161318). */
#define g_transp_list_mode    DAT_00161318 /**< DOS 0x161318: active list panel (0x10b = crew) */
/** Framebuffer width in pixels (used for the clip span in result_general/result_ship). [asm] Was Ghidra DAT_00105340 (DOS 0x105340). */
#define g_screen_width        DAT_00105340 /**< DOS 0x105340: framebuffer width */
/** Framebuffer height in pixels. [asm] Was Ghidra DAT_00105344 (DOS 0x105344). */
#define g_screen_height       DAT_00105344 /**< DOS 0x105344: framebuffer height */

enum {
  TRANSP_RESULT_BEAM_DOWN  = 0x0b,
  TRANSP_WORLD_NO_TRICORD  = 3,
  TRANSP_WORLD_AUTO_BEAM   = 6,
  TRANSP_OBJ_TRICORDER     = 0x7003,
  TRANSP_PAD_COUNT         = 4,
  TRANSP_SOUND_COUNT       = 4
};
/** Storage used to destroy and release a room resource. */
struct TransportRelease {
  int result;  /**< Deallocator return value preserved by the DOS build. */
  int object;  /**< Handle passed to the destructor. */
};

/** Resource and event state kept through the room teardown. */
struct TransportRoomScratch {
  int window_release;
  TransportRelease archive;
  TransportRelease transporter_door;
  TransportRelease room_door;
  TransportRelease pad_sprite;
  int *party_member;
  ListNode *party_node;
  TransportRelease destination_blip;
  TransportRelease horizontal_beam;
  TransportRelease vertical_beam;
  TransportRelease destination_map;
  Object *stowed_item;
  Object *carried_item;
  ListNode *away_equip_node;
  int *required_crew;
  TransportWindowEvent event;
};

/** @brief Transporter room main mode handler: allocates the full-screen window and opens transp.mrg,
 *  resets transporter pad/UI state, updates the tricorder's availability, runs the transporter UI
 *  loop (or auto-beam path for world 6), commits the chosen away team and equipment to g_vmstate on
 *  beam-down (result 0x0b) or restores ship lists on cancel, and tears down all allocated resources.
 *  @return Mode exit code (0x0b = beam down to away mission).
 *  @note [dec] DOS VA 0x696db, 2590 bytes. */
int transporter_room_loop(void)
{
  TransportRoomScratch scratch;
  int screen_win;
  int result_code;
  uint slot;
  int win_mem_copy;
  int win_mem;
  int mrg_mem_copy;
  int mrg_mem;
  Object *tricorder;
  ListNode *ship_equip_node;
  int win_cleanup;
  int win_constructed;
  int mrg_constructed;

  /* 1. Allocate the full-screen transporter window and open transp.mrg. */
  win_mem = (int)util_alloc_zeroed(0x38,"..\\bridge\\transprm.cpp",0x768);
  win_mem_copy = win_mem;
  if (win_mem_copy != 0) {
    win_constructed = (int)newwins_window_init(win_mem,&g_main_window,0,0,g_screen_width - 1,g_screen_height - 1,0);
  }
  else {
    win_constructed = win_mem_copy;
  }
  screen_win = win_constructed;

  mrg_mem = (int)util_alloc_zeroed(0x10,"..\\bridge\\transprm.cpp",0x76a);
  mrg_mem_copy = mrg_mem;
  if (mrg_mem_copy != 0) {
    mrg_constructed = (int)resmgr_21aa9(mrg_mem,"transp.mrg");
  }
  else {
    mrg_constructed = mrg_mem_copy;
  }
  g_transp_mrg = mrg_constructed;
  awayteam_set_dat_1041b0(0xd);

  /* 2. Reset transporter pads, scroll positions, and UI selection state. */
  for (slot = 0; (int)slot < TRANSP_PAD_COUNT; ++slot) {
    g_transp_pads[slot].crew_obj_id = -1;
    g_transp_pads[slot].pad_state = -1;
    g_transp_pads[slot].sprite_ptr = 0;
  }
  *(undefined4 *)&g_transporter_click_time_a = 0;
  *(undefined4 *)&g_transporter_click_time_b = 0;
  g_transporter_anim_deadline = 0;
  *(undefined4 *)&g_transporter_click_time_c = 0xffffffff;
  *(undefined4 *)&g_transporter_click_time_d = 0xffffffff;
  g_transporter_src_scroll = 0;
  g_transporter_src_sel = 0;
  g_transporter_dst_btn = 0;
  DAT_00210a88 = 0;
  g_transporter_dst_scroll = 0;
  g_transporter_dst_count = 0;
  g_transporter_active_flag = 0;
  g_transporter_anim_state = 3;
  g_transporter_flag_7004 = 0;
  g_transporter_flag_7000 = 0;
  g_transp_list_mode = 0x10b;
  g_transporter_active_list = 0xffffffff;
  *(undefined2 *)&g_transporter_click_x = 0xffff;
  *(undefined2 *)&g_transporter_click_y = 0xffff;
  awaycurs_install_cursor(0,0xffffffff);

  /* 3. Ensure object 0x7003 (tricorder) is absent in world 3 and present in all other worlds. */
  tricorder = (Object *)object_find(TRANSP_OBJ_TRICORDER);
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
    g_transporter_label_b = 0;
    g_transporter_label_a = 0;
    g_transporter_button_b = 0;
    g_transporter_pad_window = 0;
    g_transporter_button_c = 0;
    g_transporter_room_door = 0;
    g_transporter_sprite = 0;
    transprm_sprite_obj();
    away_ui_build();
    result_code = transprm_6a559(0);
  }
  else {
    cpputils_show_picture("transp.rm",0x23);
    awayteam_update_span_bounds(0,0,g_screen_width - 1,g_screen_height - 1);
    sounds_load_ambient_track("bridgamb.rac",1,0,0x3fff);
    for (slot = 0; slot < TRANSP_SOUND_COUNT; ++slot) {
      g_transp_sounds[slot].handle = (undefined4)sound_load_sample(g_transp_sounds[slot].filename,0,g_transp_sounds[slot].flag);
    }
    transprm_build_room_controls(screen_win);
    transprm_sprite_obj();
    away_ui_build();
    scratch.event.argument = 1;
    transprm_68355(0, (int)&scratch.event, 0);
    result_code = transprm_6a559(g_difficulty);
    if (g_difficulty != 0 || result_code == 1) {
      result_code = newwins_run_window_events(screen_win, 2);
    }
    else if (g_difficulty == 0) {
      /* Let the Ensign briefing animation finish before beaming. */
      while (g_transporter_enabled == 1 && g_transporter_sound_a != 0 &&
             (sttng_142c8(g_transporter_sound_a) & 1) == 0) {
        newwins_run_window_events(&g_main_window, 0);
        sprite_2769f();
        transprm_6810a(0, 0, 0);
        sounds_service();
      }
    }
  }

  /* 5. Commit the away team on beam-down (0x0b), or merge lists back into ship inventory on cancel. */
  if (result_code == TRANSP_RESULT_BEAM_DOWN) {
    for (slot = 0; (int)slot < TRANSP_PAD_COUNT; ++slot) {
      while ((g_transp_pads[slot].sprite_ptr != 0 &&
             awayteam_sprite_has_path(g_transp_pads[slot].sprite_ptr) != 0)) {
        newwins_run_window_events(&g_main_window,0);
        transprm_6810a(0,0,0);
        sprite_2769f();
      }
    }
    if (g_vmstate->beamWorld != TRANSP_WORLD_AUTO_BEAM) {
      transprm_6955c();
    }
    awaycurs_select_cursor(0xffffffff,0);
    awaycurs_idle_cursor_timer(1);
    g_vmstate->selectedId = object_first_crew(g_transp_crew_away);
    g_vmstate->selected = (Object *)object_find(g_vmstate->selectedId);

    /* On Lieutenant difficulty, missing a recommended crew member raises away difficulty. */
    if (g_difficulty == 1) {
      scratch.required_crew = (int *)((char *)&g_mission_crew + (g_vmstate->beamWorld - 1) * 0x18);
      while (*scratch.required_crew != -1) {
        if (lists_find_node((void *)g_transp_crew_away, object_find(*scratch.required_crew)) == 0) {
          break;
        }
        scratch.required_crew++;
      }
      if (*scratch.required_crew == -1) {
        *(int *)&g_vmstate->field_0xe4 = 0;
      }
      else {
        *(int *)&g_vmstate->field_0xe4 = 2;
      }
    }
    else {
      *(int *)&g_vmstate->field_0xe4 = g_difficulty;
    }

    if (g_vmstate->beamWorld != TRANSP_WORLD_AUTO_BEAM) {
      transprm_694db();
    }
    transprm_6a7fe();
    transprm_69673(g_transp_crew_avail);
    transprm_69673(g_transp_crew_away);
    transprm_69673(g_transp_equip_away);
    transprm_69673(g_transp_equip_avail);
    g_vmstate->crewAboard = (void *)g_transp_crew_avail;
    g_vmstate->awayTeam = (void *)g_transp_crew_away;
    g_vmstate->inventory = (void *)g_transp_equip_away;
    g_vmstate->shipInventory = (void *)g_transp_equip_avail;
    scratch.away_equip_node = (ListNode *)g_vmstate->inventory;
    while (scratch.away_equip_node != 0) {
      scratch.carried_item = (Object *)scratch.away_equip_node->data;
      scratch.carried_item->flags |= 0x40;
      scratch.away_equip_node = scratch.away_equip_node->next;
    }
  }
  else {
    transprm_69673(g_transp_crew_avail);
    transprm_69673(g_transp_crew_away);
    transprm_69673(g_transp_equip_away);
    transprm_69673(g_transp_equip_avail);
    /* Preserve the DOS cancellation check before merging the inventories. */
    if ((result_code & 0xff) != 0xff00) {
      g_vmstate->crewAboard = (void *)lists_concat((void *)g_transp_crew_avail,(void *)g_transp_crew_away);
      g_vmstate->shipInventory = (void *)lists_concat((void *)g_transp_equip_avail,(void *)g_transp_equip_away);
    }
  }

  /* Clear the carried bit (0x40) on all equipment left on the ship. */
  for (ship_equip_node = (ListNode *)g_vmstate->shipInventory; ship_equip_node != 0;
      ship_equip_node = ship_equip_node->next) {
    scratch.stowed_item = (Object *)ship_equip_node->data;
    scratch.stowed_item->flags &= 0xbf;
  }

  /* 6. Release transporter UI sprites, pad sprites, sound samples, transp.mrg, and window. */
  if (g_transporter_sound_b != 0) {
    scratch.destination_map.object = g_transporter_sound_b;
    if (scratch.destination_map.object != 0) {
      scratch.destination_map.result = util_free(sprite_destroy(scratch.destination_map.object, 0));
    }
    else {
      scratch.destination_map.result = 0;
    }
    scratch.vertical_beam.object = g_transporter_dst_sprite;
    if (scratch.vertical_beam.object != 0) {
      scratch.vertical_beam.result = util_free(sprite_destroy(scratch.vertical_beam.object, 0));
    }
    else {
      scratch.vertical_beam.result = 0;
    }
    scratch.horizontal_beam.object = g_transporter_src_sprite;
    if (scratch.horizontal_beam.object != 0) {
      scratch.horizontal_beam.result = util_free(sprite_destroy(scratch.horizontal_beam.object, 0));
    }
    else {
      scratch.horizontal_beam.result = 0;
    }
    scratch.destination_blip.object = g_transporter_sound_a;
    if (scratch.destination_blip.object != 0) {
      scratch.destination_blip.result = util_free(sprite_destroy(scratch.destination_blip.object, 0));
    }
    else {
      scratch.destination_blip.result = 0;
    }
    g_transporter_sound_b = 0;
    g_transporter_dst_sprite = 0;
    g_transporter_src_sprite = 0;
    g_transporter_sound_a = 0;
  }
  g_transp_crew_avail = g_transp_equip_avail = g_transp_equip_away = g_transp_crew_away = 0;

  for (slot = 0; (int)slot < TRANSP_PAD_COUNT; ++slot) {
    if (g_transp_pads[slot].sprite_ptr != 0) {
      for (scratch.party_node = (ListNode *)g_vmstate->awayTeam; scratch.party_node != 0;
          scratch.party_node = scratch.party_node->next) {
        scratch.party_member = (int *)scratch.party_node->data;
        if (g_transp_pads[slot].crew_obj_id == *scratch.party_member) {
          *(unsigned int *)&scratch.party_node->field_0x4 = slot;
          break;
        }
      }
      scratch.pad_sprite.object = g_transp_pads[slot].sprite_ptr;
      if (scratch.pad_sprite.object != 0) {
        scratch.pad_sprite.result = util_free(sprite_destroy(scratch.pad_sprite.object, 0));
      }
      else {
        scratch.pad_sprite.result = 0;
      }
      g_transp_pads[slot].sprite_ptr = 0;
    }
  }
  for (slot = 0; slot < TRANSP_SOUND_COUNT; ++slot) {
    if (g_transp_sounds[slot].handle != 0) {
      sound_free_sample(g_transp_sounds[slot].handle);
    }
    g_transp_sounds[slot].handle = 0;
  }
  if (g_transporter_room_door != 0) {
    scratch.room_door.object = g_transporter_room_door;
    if (scratch.room_door.object != 0) {
      scratch.room_door.result = util_free(sprite_destroy(scratch.room_door.object, 0));
    }
    else {
      scratch.room_door.result = 0;
    }
  }
  if (g_transporter_sprite != 0) {
    scratch.transporter_door.object = g_transporter_sprite;
    if (scratch.transporter_door.object != 0) {
      scratch.transporter_door.result = util_free(sprite_destroy(scratch.transporter_door.object, 0));
    }
    else {
      scratch.transporter_door.result = 0;
    }
  }
  if (g_transp_mrg != 0) {
    scratch.archive.object = g_transp_mrg;
    if (scratch.archive.object != 0) {
      scratch.archive.result = util_free(resmgr_free_entry_data(scratch.archive.object, 0));
    }
    else {
      scratch.archive.result = 0;
    }
    g_transp_mrg = 0;
  }
  win_cleanup = screen_win;
  if (win_cleanup != 0) {
    scratch.window_release = util_free(newwins_window_destroy(win_cleanup, 0));
  }
  else {
    scratch.window_release = 0;
  }
  return (short)result_code;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x6a0f9, 106 bytes. */
undefined * transprm_6a0f9(char *param_1)

{
  
  strcpy(&g_transporter_name_buf,param_1);
  while( true ) {
    if ((int)awayteam_33d30((Menu *)&g_transporter_name_buf,strlen(&g_transporter_name_buf)) < 0x96) break;
    *(undefined1 *)((int)&g_transporter_selected_id + strlen(&g_transporter_name_buf) + 3) = 0;
  }
  return &g_transporter_name_buf;
}

/** @brief Populates the transporter equipment and crew lists, creates their preview sprites, and updates phaser charge.
 *  @note [asm] DOS VA 0x6a163, 876 bytes. */
void transprm_sprite_obj(void)
{
  Menu *tricorder;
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
    sprite_free(phaser_map, "..\\bridge\\transprm.cpp", 0x889);
  }
  if (hide_tricorder) {
    tricorder = (Menu *)object_find(0x7003);
    if (lists_find_node(g_transporter_src_list, (Object *)tricorder) != (int *)0) {
      g_transporter_src_list = (undefined4)((Menu *)lists_remove(g_transporter_src_list, tricorder));
    }
  }
  for (list_node = (Menu *)g_transporter_src_list; list_node != (Menu *)0;
       list_node = *(Menu **)((int)&list_node->field5_0x6 + 2)) {
    undefined4 *item_obj;

    item_obj = *(undefined4 **)list_node;
    *(undefined1 *)(item_obj + 0xc) = 0xff;
    *(byte *)(item_obj + 1) |= 0x40;
    g_transporter_src_count = (int)g_transporter_src_count + 1;
    *(int **)&list_node->field_0x4 =
        (int *)new("..\\bridge\\transprm.cpp", 0x89a) NEW_sprite_23ce6_b8(newwins_icon_file(*item_obj), 0);
    sprite_hide(*(undefined4 *)&list_node->field_0x4);
    mono_print("SPRITE FOR OBJ: %x\n", **(undefined4 **)list_node);
  }
  g_transporter_busy_count = 0;
  DAT_00210a80 = (undefined4)(g_vmstate->crewAboard);
  for (list_node = (Menu *)DAT_00210a80; list_node != (Menu *)0;
       list_node = *(Menu **)((char *)list_node + 8)) {
    crew = *(Object **)list_node;
    g_transporter_busy_count = (int)g_transporter_busy_count + 1;
    *(int **)((char *)list_node + 4) =
        (int *)new("..\\bridge\\transprm.cpp", 0x8a9) NEW_sprite_23ce6_b8(newwins_icon_file(crew->id), 0);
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
undefined * transprm_6a4cf(undefined4 index)
{
  int obj;
  int *node;

  node = (int *)lists_nth(g_transporter_src_list, index);
  obj = *node;
  return transprm_6a0f9((char *)(obj + 0x48));
}

/** @brief Returns the truncated display name of the Nth member in the available crew list.
 *  @note [asm] DOS VA 0x6a514, 69 bytes. */
undefined * transprm_6a514(undefined4 index)
{
  int obj;
  int *node;

  node = (int *)lists_nth(DAT_00210a80, index);
  obj = *node;
  return transprm_6a0f9((char *)(obj + 0x48));
}

undefined4 transprm_6a559(int param_1)

{
  int local_14;
  int *local_1c;
  undefined4 *local_20;
  undefined4 local_24;
  int local_28;
  int local_2c;
  int local_30;
  uint extraout_var;
  bool bVar2;
  int iVar1;

  speeches_663e5(0x7003);
  speeches_663e5(0x7001);
  iVar1 = g_vmstate->beamWorld;
  if ((iVar1 == -1) || (g_vmstate->beamWorld == 0)) {
    g_transporter_selection_valid = 0;
    local_24 = 1;
  }
  else {
    g_transporter_selection_valid = 1;
    awaycurs_idle_cursor_timer(1);
    if (param_1 != 2) {
      local_28 = 0;
      local_1c = (int *)(&g_mission_crew + (iVar1 + -1) * 0x18);
      while (*local_1c != -1) {
        local_14 = 0;
        for (local_20 = (undefined4 *)(DAT_00210a80); local_20 != (undefined4 *)0x0;
            local_20 = (undefined4 *)local_20[2]) {
          if (*(int *)*local_20 == *local_1c) {
            transprm_picard_spt(local_14,local_28);
            if (*(int *)(&g_pad_slot_88 + local_28 * 0x20) != 0) {
              sprite_hide(*(undefined4 *)(&g_pad_slot_88 + local_28 * 0x20));
              local_28++;
            }
            break;
          }
          local_14 = local_14 + 1;
        }
        local_1c = local_1c + 1;
      }
      local_28 = 0;
      local_1c = (int *)(&g_mission_crew + (iVar1 + -1) * 0x18);
    transprm_label_6a68c:
      if (*local_1c != -1) {
        if (*(int *)(&g_pad_slot_88 + local_28 * 0x20) != 0) {
          transprm_66995(local_28,1);
          local_30 = transprm_6a910(*(undefined4 *)(&g_pad_slot_88 + local_28 * 0x20));
          local_2c = 0;
          do {
            if (transprm_6a910(*(undefined4 *)(&g_pad_slot_88 + local_28 * 0x20)) != local_30) {
              local_30 = transprm_6a910(*(undefined4 *)(&g_pad_slot_88 + local_28 * 0x20));
              if (0x13 < local_2c) {
                break;
              }
              bVar2 = awayteam_sprite_has_path(*(undefined4 *)(&g_pad_slot_88 + local_28 * 0x20));
              local_2c = local_2c + 1;
              if ((signed char)(bVar2) == 0) {
                goto code_r0x0006a72e;
              }
            }
            newwins_run_window_events(&g_main_window,0);
            transprm_6810a(0,0,0);
          } while ( true );
        }
        goto transprm_label_6a769;
      }
      for (local_1c = (int *)(&PTR_DAT_001611b0)[(iVar1 + -1) * 6]; *local_1c != -1;
          local_1c = local_1c + 1) {
        local_14 = 0;
        for (local_20 = (undefined4 *)(g_transporter_src_list); local_20 != (undefined4 *)0x0;
            local_20 = (undefined4 *)local_20[2]) {
          if (*(int *)*local_20 == *local_1c) {
            speeches_662a2(local_14,0);
            break;
          }
          local_14 = local_14 + 1;
        }
      }
    }
    awaycurs_idle_cursor_timer(0);
    local_24 = 0xb;
  }
  return local_24;
code_r0x0006a72e:
  sprite_set_animation(*(undefined4 *)(&g_pad_slot_88 + local_28 * 0x20),0x18);
transprm_label_6a769:
  local_28 = local_28 + 1;
  local_1c = local_1c + 1;
  goto transprm_label_6a68c;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x181688.
 *  @note DOS VA 0x6a7fe, 100 bytes. */
void transprm_6a7fe(void)

{
  Menu *local_18;
  int *local_14;
  
  for (local_18 = (Menu *)(g_transporter_dst_list); local_18 != (Menu *)0x0;
      local_18 = *(Menu **)((int)&local_18->field5_0x6 + 2)) {
    awayteam_inventory_add(**(undefined4 **)local_18);
  }
  local_14 = object_find(0x7002);
  g_transporter_dst_list = (undefined4)((Menu *)lists_append(g_transporter_dst_list,local_14));
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x6a910, 34 bytes. */
undefined4 transprm_6a910(int param_1)

{
  return *(undefined4 *)(param_1 + 0x90);
}
