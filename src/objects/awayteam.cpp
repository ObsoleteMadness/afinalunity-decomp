/** @file awayteam.cpp */

#define NOPROTO_dbgmenu_combat_enterprise_kill
#define NOPROTO_dbgmenu_combat_exit_result
#define NOPROTO_dbgmenu_combat_enter_result
#define NOPROTO_dbgmenu_break_out
#define NOPROTO_awayteam_3287c
#define NOPROTO_awayteam_388ce
#define NOPROTO_awayteam_388ec
#define NOPROTO_awayteam_3924c
#define NOPROTO_awayteam_39613
#define NOPROTO_awayteam_toggle_polys_on
#define NOPROTO_awayteam_toggle_objs_on
#define NOPROTO_awayteam_toggle_bitmaps_on
#define NOPROTO_awayteam_3b3d4
#define NOPROTO_awayteam_3bbf3
#define NOPROTO_awayteam_3cca4
#define NOPROTO_dbgmenu_combat_toggle_debug
#define NOPROTO_awayteam_37263
#define NOPROTO_awayteam_37a0a
#define NOPROTO_awayteam_37b64
#define NOPROTO_awayteam_37dc9
#define NOPROTO_awayteam_handle_action_event
#define NOPROTO_awayteam_3898c
#define NOPROTO_awayteam_38a00
#define NOPROTO_awayteam_38b54
#define NOPROTO_awayteam_38bf8
#define NOPROTO_awayteam_38d5e
#define NOPROTO_awayteam_38eea
#define NOPROTO_awayteam_38e38
#define NOPROTO_awayteam_38f7b
#define NOPROTO_awayteam_38fbd
#define NOPROTO_awayteam_3928c
#define NOPROTO_awayteam_395ce
#define NOPROTO_awayteam_3965f
#define NOPROTO_awayteam_3b06d
#define NOPROTO_away_ui_build
#define NOPROTO_awayteam_load_room_ambience
#define NOPROTO_awayteam_3bb87
#define NOPROTO_awayteam_3bc6a
#define NOPROTO_dbgmenu_objects_display_object
#define NOPROTO_awayteam_3c7ff
#define NOPROTO_awayteam_3c99a
#define NOPROTO_awayteam_3cad9

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
#include "win_handler.h"

/** Framebuffer width in pixels (used for the clip span in result_general/result_ship). [asm] Was Ghidra DAT_00105340 (DOS 0x105340). */
#define g_screen_width (DAT_00105340)

/** Framebuffer height in pixels. [asm] Was Ghidra DAT_00105344 (DOS 0x105344). */
#define g_screen_height (DAT_00105344)

/** Main screen window record pumped by newwins_run_window_events (boot legal screen, energize effect, ...). [inf] Was Ghidra DAT_0018aa44 (DOS 0x18aa44). */
#define g_main_window (DAT_0018aa44)

/** Set to 1 while a talk line is being shown, cleared afterwards. [inf] Was Ghidra DAT_001683c0 (DOS 0x1683c0). */
#define g_talk_active (DAT_001683c0)

/** Master flag: non-zero when the sound driver is up and cues may be scheduled (g_unit_audio_enabled in globals.txt). [asm] Was Ghidra DAT_00189558 (DOS 0x189558). */
#define g_audio_enabled (DAT_00189558)

/** Ambient/background audio enabled flag checked in units_control_audio. [inf] Was Ghidra DAT_00189559 (DOS 0x189559). */
#define g_ambient_audio_enabled (DAT_00189559)

/** Value copied into the sub-record at +0xc. [inf] Was Ghidra DAT_0021092c (DOS 0x21092c). */
#define g_space_env_c (DAT_0021092c)

/** Title screen flag set to 1. [inf] Was Ghidra DAT_0020fd85 (DOS 0x20fd85). */
#define g_title_flag_a (DAT_0020fd85)

/** Title screen flag cleared to 0. [inf] Was Ghidra DAT_0020fd86 (DOS 0x20fd86). */
#define g_title_flag_b (DAT_0020fd86)

/** Title screen flag set to 1. [inf] Was Ghidra DAT_0020fd87 (DOS 0x20fd87). */
#define g_title_flag_c (DAT_0020fd87)

/** Cursor lock; -1 = unlocked. [inf] Was Ghidra DAT_001597cc (DOS 0x1597cc). */
#define g_cursor_locked (DAT_001597cc)

/** Current object/person selected in the away mission. [inf] Was Ghidra DAT_0020fda4 (DOS 0x20fda4). */
#define g_away_cur_object (DAT_0020fda4)

/** Non-zero while the away mission loop runs. [inf] Was Ghidra DAT_0020fd38 (DOS 0x20fd38). */
#define g_away_mission_active (DAT_0020fd38)

/** Non-zero when the away HUD windows exist. [inf] Was Ghidra DAT_0020fd10 (DOS 0x20fd10). */
#define g_away_hud_enabled (DAT_0020fd10)

/** Index of the first visible inventory/action item. [inf] Was Ghidra DAT_0020fdb4 (DOS 0x20fdb4). */
#define g_away_item_base (DAT_0020fdb4)

/** Number of inventory/action items. [inf] Was Ghidra DAT_0020fdb8 (DOS 0x20fdb8). */
#define g_away_item_count (DAT_0020fdb8)

/** Debug toggle: polygons shown. [inf] Was Ghidra DAT_0020fcc4 (DOS 0x20fcc4). */
#define g_away_polys_on (DAT_0020fcc4)

/** Label buffer "Toggle Polys   ON/OFF". [inf] Was Ghidra DAT_0020fcdc (DOS 0x20fcdc). */
#define g_away_polys_label (DAT_0020fcdc)

/** Debug toggle: objects shown. [inf] Was Ghidra DAT_0020fcc8 (DOS 0x20fcc8). */
#define g_away_objs_on (DAT_0020fcc8)

/** Label buffer "Toggle Objs    ON/OFF". [inf] Was Ghidra DAT_0020fcd4 (DOS 0x20fcd4). */
#define g_away_objs_label (DAT_0020fcd4)

/** Debug toggle: bitmaps shown. [inf] Was Ghidra DAT_0020fccc (DOS 0x20fccc). */
#define g_away_bitmaps_on (DAT_0020fccc)

/** Label buffer "Toggle Bitmaps ON/OFF". [inf] Was Ghidra DAT_0020fcd8 (DOS 0x20fcd8). */
#define g_away_bitmaps_label (DAT_0020fcd8)

/** Non-zero while an away-mission dialog is open. [inf] Was Ghidra DAT_0020fd28 (DOS 0x20fd28). */
#define g_away_dialog_open (DAT_0020fd28)

/** Byte argument of the open dialog. [inf] Was Ghidra DAT_0020fda1 (DOS 0x20fda1). */
#define g_away_dialog_arg (DAT_0020fda1)

/** Table (stride 0xc) upper bound of a range. [inf] Was Ghidra DAT_001597ec (DOS 0x1597ec). */
#define g_away_range_hi (DAT_001597ec)

/** Table (stride 0xc) lower bound of a range. [inf] Was Ghidra DAT_001597e8 (DOS 0x1597e8). */
#define g_away_range_lo (DAT_001597e8)

/** Table (stride 0xc) format string of the range readout. [inf] Was Ghidra DAT_001597e4 (DOS 0x1597e4). */
#define g_away_range_fmt (DAT_001597e4)

/** 10-byte cursor rectangle record A. [inf] Was Ghidra DAT_0015975c (DOS 0x15975c). */
#define g_away_cursor_rect_a (DAT_0015975c)

/** 10-byte cursor rectangle record B. [inf] Was Ghidra DAT_00159768 (DOS 0x159768). */
#define g_away_cursor_rect_b (DAT_00159768)

/** 10-byte cursor rectangle record C. [inf] Was Ghidra DAT_00159774 (DOS 0x159774). */
#define g_away_cursor_rect_c (DAT_00159774)

/** Non-zero while a conversation is shown. [inf] Was Ghidra DAT_0020fd98 (DOS 0x20fd98). */
#define g_away_talk_active (DAT_0020fd98)

/** Away mission resource block. [inf] Was Ghidra DAT_0020fd94 (DOS 0x20fd94). */
#define g_away_resource (DAT_0020fd94)

/** Current action mode byte (3 = talk). [inf] Was Ghidra DAT_0020fda8 (DOS 0x20fda8). */
#define g_away_action_mode (DAT_0020fda8)

/** Text of the verb shown for a bad action. [inf] Was Ghidra DAT_000f3ec8 (DOS 0xf3ec8). */
#define g_away_verb_text (DAT_000f3ec8)

/** Buffer for the "%s %s %s %s" action sentence. [inf] Was Ghidra DAT_0020fd3c (DOS 0x20fd3c). */
#define g_away_message_buf (DAT_0020fd3c)

/** Table of action items (stride 0xc). [inf] Was Ghidra DAT_0020fdbc (DOS 0x20fdbc). */
#define g_away_item_table (DAT_0020fdbc)

/** Button highlighted in the away HUD (flag +0x14 |= 4). [inf] Was Ghidra DAT_0020fd2c (DOS 0x20fd2c). */
#define g_away_button_hilite (DAT_0020fd2c)

/** Last targeted object, 0xffffffff = none. [inf] Was Ghidra DAT_001597d0 (DOS 0x1597d0). */
#define g_away_last_target (DAT_001597d0)

/** Non-zero when the team lead is valid. [inf] Was Ghidra DAT_0020fda0 (DOS 0x20fda0). */
#define g_away_has_lead (DAT_0020fda0)

/** Pending conversation id (-1 = none). [inf] Was Ghidra DAT_0020fd9c (DOS 0x20fd9c). */
#define g_away_pending_conv (DAT_0020fd9c)

/** Click lock flag in awayteam_handle_action_event. [inf] Was Ghidra DAT_0020fca8 (DOS 0x20fca8). */
#define g_away_click_lock (DAT_0020fca8)

/** Away-mission flag cleared by the main loop. [inf] Was Ghidra DAT_0020fd84 (DOS 0x20fd84). */
#define g_away_flag_84 (DAT_0020fd84)

/** Window record hit-tested by action clicks. [inf] Was Ghidra DAT_0020fd24 (DOS 0x20fd24). */
#define g_away_click_window (DAT_0020fd24)

/** Away-mission flag tested in the event handler. [inf] Was Ghidra DAT_0020fd8c (DOS 0x20fd8c). */
#define g_away_flag_8c (DAT_0020fd8c)

/** Button record (flag +0x15 &= 0xef). [inf] Was Ghidra DAT_0020fcec (DOS 0x20fcec). */
#define g_away_button_x (DAT_0020fcec)

/** Rotating index 0..2 advanced by awayteam_3898c. [inf] Was Ghidra DAT_0020fcac (DOS 0x20fcac). */
#define g_away_cycle_index (DAT_0020fcac)

/** Non-zero while the conversation view is active. [inf] Was Ghidra DAT_0020fd70 (DOS 0x20fd70). */
#define g_away_conversation_active (DAT_0020fd70)

/** Menu row computed from the click Y. [inf] Was Ghidra DAT_0020fdc8 (DOS 0x20fdc8). */
#define g_away_menu_row (DAT_0020fdc8)

/** Away-mission flag tested by awayteam_38bf8. [inf] Was Ghidra DAT_0020fd88 (DOS 0x20fd88). */
#define g_away_flag_88 (DAT_0020fd88)

/** HUD button table (stride 0xc), field +8. [inf] Was Ghidra DAT_0020fce8 (DOS 0x20fce8). */
#define g_away_hud_button_c (DAT_0020fce8)

/** HUD button table, field +4. [inf] Was Ghidra DAT_0020fce4 (DOS 0x20fce4). */
#define g_away_hud_button_b (DAT_0020fce4)

/** HUD button table, field +0 (window record). [inf] Was Ghidra DAT_0020fce0 (DOS 0x20fce0). */
#define g_away_hud_button_a (DAT_0020fce0)

/** Character class flag table accessed at +char+1; top byte holds the flags. [inf] Was Ghidra DAT_0010287d (DOS 0x10287d). */
#define g_ctype_flags_biased (DAT_0010287d)

/** Button record whose flag +0x15 bit 0x10 is tested. [inf] Was Ghidra DAT_0020fd7c (DOS 0x20fd7c). */
#define g_away_button_c (DAT_0020fd7c)

/** Button record (flag +0x15 &= 0xef). [inf] Was Ghidra DAT_0020fd80 (DOS 0x20fd80). */
#define g_away_button_d (DAT_0020fd80)

/** Upper limit compared with g_away_item_count. [inf] Was Ghidra DAT_0020fdb0 (DOS 0x20fdb0). */
#define g_away_item_limit (DAT_0020fdb0)

/** Background window of the away mission. [inf] Was Ghidra DAT_0020fd34 (DOS 0x20fd34). */
#define g_away_background_window (DAT_0020fd34)

/** Small HUD panel from the layout. [inf] Was Ghidra DAT_0020fd78 (DOS 0x20fd78). */
#define g_away_small_panel (DAT_0020fd78)

/** Third cursor button from the layout. [inf] Was Ghidra DAT_0020fcf8 (DOS 0x20fcf8). */
#define g_away_cursor_button_3 (DAT_0020fcf8)

/** Resource entry 0x11 of the away resource. [inf] Was Ghidra DAT_0020fcfc (DOS 0x20fcfc). */
#define g_away_res_entry_11 (DAT_0020fcfc)

/** Resource entry 0x12. [inf] Was Ghidra DAT_0020fd00 (DOS 0x20fd00). */
#define g_away_res_entry_12 (DAT_0020fd00)

/** Fourth cursor button from the layout. [inf] Was Ghidra DAT_0020fd04 (DOS 0x20fd04). */
#define g_away_cursor_button_4 (DAT_0020fd04)

/** Resource entry 0x13. [inf] Was Ghidra DAT_0020fd08 (DOS 0x20fd08). */
#define g_away_res_entry_13 (DAT_0020fd08)

/** Resource entry 0x14. [inf] Was Ghidra DAT_0020fd0c (DOS 0x20fd0c). */
#define g_away_res_entry_14 (DAT_0020fd0c)

/** Resource entry 0xf. [inf] Was Ghidra DAT_0020fcf0 (DOS 0x20fcf0). */
#define g_away_res_entry_0f (DAT_0020fcf0)

/** Resource entry 0x10. [inf] Was Ghidra DAT_0020fcf4 (DOS 0x20fcf4). */
#define g_away_res_entry_10 (DAT_0020fcf4)

/** Away-mission flag tested by awayteam_3b06d. [inf] Was Ghidra DAT_0020fcb0 (DOS 0x20fcb0). */
#define g_away_flag_b0 (DAT_0020fcb0)

/** Away-mission flag tested in away_ui_build. [inf] Was Ghidra DAT_0020fcd0 (DOS 0x20fcd0). */
#define g_away_flag_d0 (DAT_0020fcd0)

/** Away-mission flag tested by awayteam_3bc6a. [inf] Was Ghidra DAT_0020fcb4 (DOS 0x20fcb4). */
#define g_away_flag_b4 (DAT_0020fcb4)

/** Game-clock deadline in awayteam_3bc6a. [inf] Was Ghidra DAT_0020fcb8 (DOS 0x20fcb8). */
#define g_away_deadline (DAT_0020fcb8)

/** Linked list of away-mission objects walked by away_mission_loop. [inf] Was Ghidra DAT_002115c8 (DOS 0x2115c8). */
#define g_away_object_list (DAT_002115c8)

/** Away-mission flag tested in away_mission_loop. [inf] Was Ghidra DAT_0020fd90 (DOS 0x20fd90). */
#define g_away_flag_90 (DAT_0020fd90)
int crt_rand(...);
int runtime_b0b03(...);
void dbgmenu_combat_enterprise_kill(void);
void dbgmenu_combat_exit_result(void);
void dbgmenu_combat_enter_result(void);
void dbgmenu_break_out(void);
void awayteam_3287c(void);
undefined4 awayteam_388ce(void);
undefined4 awayteam_388ec(void);
void awayteam_3924c(void);
undefined4 awayteam_39613(void);
void awayteam_toggle_polys_on(void);
void awayteam_toggle_objs_on(void);
void awayteam_toggle_bitmaps_on(void);
void awayteam_3b3d4(void);
void awayteam_3bbf3(void);
undefined4 awayteam_3cca4(void);

int runtime_b2860(...);
int runtime_b55b8(...);
int runtime_b5935(...);
int runtime_b595a(...);
int runtime_b700e(...);
int runtime_b70af(...);
void dbgmenu_combat_toggle_debug(void);
void awayteam_37263(void);
undefined4 awayteam_37a0a(undefined4 param_1,int param_2);
undefined4 awayteam_37b64(undefined4 param_1,undefined4 param_2,Object *param_3);
undefined4 awayteam_37dc9(undefined4 param_1,undefined4 param_2,int param_3);
undefined4 awayteam_handle_action_event(undefined4 callback_context, char *event, Object *event_data);
undefined4 awayteam_3898c(int param_1);
undefined4 awayteam_38a00(undefined4 param_1,undefined4 param_2,int param_3);
uint awayteam_38b54(undefined4 param_1,undefined4 param_2,undefined4 param_3);
undefined4 awayteam_38bf8(void);
undefined4 awayteam_38d5e(undefined4 param_1,undefined4 param_2,undefined4 param_3);
undefined4 awayteam_38e38(undefined4 param_1,int param_2,int param_3);
undefined4 awayteam_38f7b(undefined4 param_1,int param_2);
uint awayteam_38fbd(undefined4 param_1,char *param_2,uint *param_3);
undefined4 awayteam_3928c(undefined4 param_1,byte *param_2,int param_3);
undefined4 awayteam_395ce(void);
undefined4 awayteam_3965f(int param_1,int param_2);
uint awayteam_3b06d(undefined4 param_1,undefined4 param_2,int *param_3);
void away_ui_build(void);
void awayteam_load_room_ambience(void);
void awayteam_3bb87(void);
undefined4 awayteam_3bc6a(undefined4 param_1,undefined4 param_2,int *param_3);
void dbgmenu_objects_display_object(void);
void awayteam_3c7ff(void);
void awayteam_3c99a(void);
void awayteam_3cad9(void);

void dbgmenu_combat_enterprise_kill(void)

{
  undefined1 local_64 [60];
  undefined1 local_28 [4];
  undefined4 local_24;
  undefined4 local_20;
  undefined4 local_1c;
  undefined4 local_18;
  undefined4 local_14;
  
  if (g_Combat_211380 == (Combat *)0x0) {
    win_2de29("ERROR: Space combat not initialized yet.");
  }
  else if (*(int *)&g_Combat_211380->field_0xc == 0) {
    win_2de29("ERROR: No selected enterprise.");
  }
  else if (*(int *)(*(int *)&g_Combat_211380->field_0xc + 0x24) != 0) {
    win_2de29("ERROR: enterprise is already dead.");
  }
  else {
    if (*(int *)(*(int *)&g_Combat_211380->field_0xc + 0xcc) == 0) {
      win_2de29("ERROR: enterprise has no object pointer.");
    }
    else if (*(int *)(*(int *)(*(int *)&g_Combat_211380->field_0xc + 0xcc) + 0x44) == 0) {
      win_2de29("ERROR: Seems that Steve Tsai has not updated PHASER.MAP!");
      runtime_b0b03(local_64,"NOTE: Object id %d\n", **(undefined4 **)(*(int *)&g_Combat_211380->field_0x4 + 0xcc));
      win_2de29(local_64);
    }
    else {
      local_28[0] = 6;
      local_24 = *(undefined4 *)(*(int *)&g_Combat_211380->field_0xc + 0xcc);
      local_20 = 0xffffffff;
      local_1c = 0;
      local_18 = 0xffffffff;
      local_14 = 0xffffffff;
      ai_76fb9(local_28);
    }
  }
  return;
}

void dbgmenu_combat_exit_result(void)

{
  if (g_Combat_211380 == (Combat *)0x0) {
    win_2de29("ERROR: Space combat not initialized yet.");
  }
  else if (*(int *)&g_Combat_211380->field_0x34 == 0) {
    win_2de29("ERROR: No exit object.");
  }
  else {
    ai_7696e(*(undefined4 *)&g_Combat_211380->field_0x34);
  }
  return;
}

void dbgmenu_combat_enter_result(void)

{
  if (g_Combat_211380 == (Combat *)0x0) {
    win_2de29("ERROR: Space combat not initialized yet.");
  }
  else if (*(int *)&g_Combat_211380->field_0x30 == 0) {
    win_2de29("ERROR: No enter object.");
  }
  else {
    ai_7696e(*(undefined4 *)&g_Combat_211380->field_0x30);
  }
  return;
}

void dbgmenu_break_out(void)

{
  mono_print("breakout()\n");
  return;
}

/** @brief (inferred [inf]) contains the string "Undefined type for item[%d] (type: %d?)\\n"
 *  @note DOS VA 0x31144, 502 bytes. */
void awayteam_undefined_type_item(uint *param_1)

{
  uint local_14;
  
  for (local_14 = 0; local_14 < *param_1; local_14++) {
    if (*(signed char *)(param_1[1] + local_14 * 0x54) != (signed char)'\0') {
      switch(*(undefined4 *)(param_1[1] + local_14 * 0x54 + 0x1c)) {
      case 1:
        awayteam_315c7(*(undefined4 *)(param_1[1] + local_14 * 0x54 + 0x20));
        break;
      case 2:
        awayteam_318a5(*(undefined4 *)(param_1[1] + local_14 * 0x54 + 0x20));
        break;
      case 3:
        awayteam_317c4(*(undefined4 *)(param_1[1] + local_14 * 0x54 + 0x20));
        break;
      case 4:
        awayteam_3228c(*(undefined4 *)(param_1[1] + local_14 * 0x54 + 0x20));
        break;
      case 5:
        awayteam_313bc(*(undefined4 *)(param_1[1] + local_14 * 0x54 + 0x20));
        break;
      case 6:
        awayteam_3136a(*(undefined4 *)(param_1[1] + local_14 * 0x54 + 0x20));
        break;
      case 7:
        awayteam_3174f(*(undefined4 *)(param_1[1] + local_14 * 0x54 + 0x20));
        break;
      case 8:
        awayteam_314cc(*(undefined4 *)(param_1[1] + local_14 * 0x54 + 0x20));
        break;
      case 9:
        awayteam_3143f(*(undefined4 *)(param_1[1] + local_14 * 0x54 + 0x20));
        break;
      case 10:
        awayteam_32073(*(undefined4 *)(param_1[1] + local_14 * 0x54 + 0x20));
        break;
      case 0xb:
        awayteam_31649(*(undefined4 *)(param_1[1] + local_14 * 0x54 + 0x20));
        break;
      case 0xc:
        awayteam_3191d(*(undefined4 *)(param_1[1] + local_14 * 0x54 + 0x20));
        break;
      default:
        mono_print("Undefined type for item[%d] (type: %d?)\n",local_14, *(undefined4 *)(param_1[1] + local_14 * 0x54 + 0x1c));
        local_14 = *param_1;
      }
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3136a, 82 bytes. */
void awayteam_3136a(undefined4 *param_1)

{
  if (param_1[6] != 0) {
    awayteam_36113(*param_1,param_1[1],param_1[6]);
    awayteam_update_span_bounds(*param_1,param_1[1],param_1[2],param_1[3]);
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x313bc, 131 bytes. */
void awayteam_313bc(char *param_1)

{
  if ((*(int *)(param_1 + 4) != 0) && (*(int *)(param_1 + 8) != 0)) {
    if (*param_1 != '\0') {
      awayteam_36113(*(undefined4 *)(param_1 + 0x10),*(undefined4 *)(param_1 + 0x14), *(undefined4 *)(param_1 + 4));
    }
    else {
      awayteam_36113(*(undefined4 *)(param_1 + 0x10),*(undefined4 *)(param_1 + 0x14), *(undefined4 *)(param_1 + 8));
    }
    awayteam_update_span_bounds (*(undefined4 *)(param_1 + 0x10),*(undefined4 *)(param_1 + 0x14), *(undefined4 *)(param_1 + 0x18),*(undefined4 *)(param_1 + 0x1c));
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3143f, 141 bytes. */
void awayteam_3143f(int param_1)

{
  if ((*(int *)(param_1 + 0x30) != 0) && (*(int *)(param_1 + 0x34) != 0)) {
    awayteam_36113(0x86,0x13a,*(undefined4 *)(param_1 + 0x30));
    awayteam_update_span_bounds(0x86,0x13a,0xf5,0x1a2);
    awayteam_36113(0xfe,0x13a,*(undefined4 *)(param_1 + 0x34));
    awayteam_update_span_bounds(0xfe,0x13a,0x16d,0x1a2);
  }
  return;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x185e80.
 *  @note DOS VA 0x315c7, 130 bytes.
 *  @note Merged from the DOS and Mac builds (control flow 97% identical). Mac call -> DOS call: compat_mac_19a068 -> awayteam_update_span_bounds, cpputils_183cfc -> awayteam_36113.
 */
void awayteam_315c7(int param_1)

{
  if (*(signed char *)(param_1 + 1) != (signed char)'\0') {
    if (*(int *)(param_1 + 0x3c) == 0) {
      return;
    }
    awayteam_36113(*(undefined4 *)(param_1 + 8),*(undefined4 *)(param_1 + 0xc), *(undefined4 *)(param_1 + 0x3c));
  }
  else {
    if (*(int *)(param_1 + 0x38) == 0) {
      return;
    }
    awayteam_36113(*(undefined4 *)(param_1 + 8),*(undefined4 *)(param_1 + 0xc), *(undefined4 *)(param_1 + 0x38));
  }
  awayteam_update_span_bounds (*(undefined4 *)(param_1 + 8),*(undefined4 *)(param_1 + 0xc), *(undefined4 *)(param_1 + 0x10),*(undefined4 *)(param_1 + 0x14));
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x31649, 262 bytes. */
void awayteam_31649(int param_1)

{
  cpputils_fill_rect(*(int *)(param_1 + 8) + 1,*(int *)(param_1 + 0xc) + 1, *(undefined4 *)(param_1 + 0x10),*(undefined4 *)(param_1 + 0x14),0);
  if (*(signed char *)(param_1 + 1) != (signed char)'\0') {
    if (*(int *)(param_1 + 0x3c) == 0) {
      return;
    }
    awayteam_36113(*(undefined4 *)(param_1 + 8),*(undefined4 *)(param_1 + 0xc), *(undefined4 *)(param_1 + 0x3c));
  }
  else {
    if (*(int *)(param_1 + 0x38) == 0) {
      return;
    }
    awayteam_36113(*(undefined4 *)(param_1 + 8),*(undefined4 *)(param_1 + 0xc), *(undefined4 *)(param_1 + 0x38));
  }
  if (*(int *)(param_1 + 0x4c) != 0) {
    awayteam_select_font(2);
    if (*(int *)(param_1 + 0x48) != 0) {
      awayteam_33e04(*(int *)(param_1 + 0x50) + 0xf,*(undefined4 *)(param_1 + 0x54), *(Menu **)(param_1 + 0x4c));
    }
    else {
      awayteam_33e04(*(undefined4 *)(param_1 + 0x50),*(undefined4 *)(param_1 + 0x54), *(Menu **)(param_1 + 0x4c));
    }
  }
  awayteam_update_span_bounds (*(undefined4 *)(param_1 + 8),*(undefined4 *)(param_1 + 0xc), *(undefined4 *)(param_1 + 0x10),*(undefined4 *)(param_1 + 0x14));
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3174f, 117 bytes. */
void awayteam_3174f(undefined1 *param_1)

{
  awayteam_36113(*(undefined4 *)(param_1 + 8),*(undefined4 *)(param_1 + 0xc), *(undefined4 *)(param_1 + 0x48));
  awayteam_36113(*(undefined4 *)(param_1 + 0x18),*(undefined4 *)(param_1 + 0x1c), *(undefined4 *)(param_1 + 0x60));
  *param_1 = 0;
  *(undefined4 *)(param_1 + 4) = 0;
  awayteam_update_span_bounds (*(undefined4 *)(param_1 + 8),*(undefined4 *)(param_1 + 0xc), *(undefined4 *)(param_1 + 0x10),*(undefined4 *)(param_1 + 0x14));
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x317c4, 225 bytes. */
void awayteam_317c4(int *param_1)

{
  awayteam_350ce((int)(short)*param_1,*param_1 >> 0x10,param_1[1] >> 0x10,0x84);
  awayteam_350ce(*(int *)((char *)param_1 + 2) >> 0x10,*param_1 >> 0x10,param_1[1] >> 0x10,0x84);
  awayteam_35106(*param_1 >> 0x10,(int)(short)*param_1,*(int *)((char *)param_1 + 2) >> 0x10,0x84);
  awayteam_35106(param_1[1] >> 0x10,(int)(short)*param_1,*(int *)((char *)param_1 + 2) >> 0x10,0x84);
  awayteam_update_span_bounds ((short)*param_1 + -1,(*param_1 >> 0x10) + -1,(*(int *)((char *)param_1 + 2) >> 0x10) + 1, (param_1[1] >> 0x10) + 1);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x318a5, 120 bytes. */
void awayteam_318a5(int *param_1)

{
  awayteam_save_draw_state();
  awayteam_select_font(2);
  if (param_1[4] != 0) {
    awayteam_33e04(*param_1 + 1,param_1[1] + 2,(Menu *)param_1[4]);
  }
  awayteam_update_span_bounds(*param_1 + 1,param_1[1] + 2,param_1[2] + 1,param_1[3] + 2);
  awayteam_restore_draw_state();
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3191d, 135 bytes. */
void awayteam_3191d(int *param_1)

{
  awayteam_save_draw_state();
  awayteam_select_font(0);
  awayteam_set_text_colors(0xad,0);
  if (param_1[4] != 0) {
    awayteam_33e04(*param_1 + 1,param_1[1] + 2,(Menu *)param_1[4]);
  }
  awayteam_update_span_bounds(*param_1 + 1,param_1[1] + 2,param_1[2] + 1,param_1[3] + 2);
  awayteam_restore_draw_state();
  return;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x186950.
 *  @note DOS VA 0x32073, 163 bytes.
 *  @note Merged from the DOS and Mac builds (control flow 99% identical). Mac call -> DOS call: compat_mac_19a068 -> awayteam_update_span_bounds.
 */
void awayteam_32073(char *param_1)

{
  if (*param_1 != '\0') {
    cpputils_fill_rect(*(int *)(param_1 + 4) + 6,*(int *)(param_1 + 8) + 6, *(int *)(param_1 + 0xc) + -6,*(int *)(param_1 + 0x10) + -6,0);
  }
  else {
    cpputils_fill_rect(*(int *)(param_1 + 4) + 2,*(int *)(param_1 + 8) + 2, *(int *)(param_1 + 0xc) + -2,*(int *)(param_1 + 0x10) + -2, *(undefined4 *)(param_1 + 0x14));
  }
  awayteam_update_span_bounds (*(undefined4 *)(param_1 + 4),*(undefined4 *)(param_1 + 8), *(undefined4 *)(param_1 + 0xc),*(undefined4 *)(param_1 + 0x10));
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3287c, 121 bytes. */
void awayteam_3287c(void)

{
  cpputils_fill_rect(0xfe,0x1b,0x27b,0x165,0);
  cpputils_fill_rect(0xf5,0x14,0xf8,0xc4,0);
  awayteam_update_span_bounds(0xf5,0x14,0xf8,0xc4);
  awayteam_update_span_bounds(0xfe,0x1b,0x27b,0x165);
  return;
}

void awayteam_328f5(int param_1,int param_2,Menu *param_3)

{
  awayteam_save_draw_state();
  awayteam_select_font(2);
  awayteam_33e04(param_1,param_2,param_3);
  awayteam_restore_draw_state();
  awayteam_update_span_bounds(param_1,param_2,param_1 + 100,param_2 + 0x14);
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x3294c, 99 bytes. */
void awayteam_3294c(int param_1)

{
  if (param_1 != 0) {
    cpputils_fill_rect(0x3e,0x186,0xf0,0x1dc,0);
    awayteam_328f5(0x3e,400,param_1);
    awayteam_update_span_bounds(0x3e,0x186,0xf0,0x1dc);
    sprite_2769f();
  }
  return;
}

int awayteam_36f51(...);
/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x388ab, 35 bytes. */
void awayteam_388ab(undefined4 param_1)

{
  g_away_cur_object = param_1;
  awayteam_36f51(0);
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x388ce, 30 bytes. */
undefined4 awayteam_388ce(void)

{
  return DAT_0020fda4;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x388ec, 39 bytes. */
undefined4 awayteam_388ec(void)

{
  awayteam_current_person_set(1);
  return 0xfffffffe;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x38eea, 145 bytes. */
undefined4 awayteam_38eea(int param_1)

{
  cpputils_fill_rect(*(int *)(param_1 + 0x1e) >> 0x10,*(int *)(param_1 + 0x20) >> 0x10, *(int *)(param_1 + 0x22) >> 0x10,*(int *)(param_1 + 0x24) >> 0x10,0x80);
  if (g_away_mission_active != 0) {
    awayteam_save_draw_state();
    awayteam_select_font(2);
    awayteam_33e06(*(int *)(param_1 + 0x1e) >> 0x10,*(int *)(param_1 + 0x20) >> 0x10,g_away_mission_active);
    awayteam_restore_draw_state();
  }
  return 0xffffffff;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x130454.
 *  @note DOS VA 0x3924c, 64 bytes. */
void awayteam_3924c(void)

{
  uint local_14;
  
  if (g_away_hud_enabled != 0) {
    for (local_14 = 0; local_14 < 6; local_14 = local_14 + 1) {
      *(byte *)((&g_away_hud_enabled)[local_14] + 0x14) |= 4;
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x39613, 76 bytes. */
undefined4 awayteam_39613(void)

{
  
  if (g_away_item_base + 6U < g_away_item_count) {
    sounds_play_sample(g_space_env_c,adminmnu_get_dat_102ac4());
    g_away_item_base = g_away_item_base + 1;
    awayteam_3924c();
  }
  return 0xfffffffe;
}

/** @brief (inferred [inf]) contains the string "Toggle Polys   ON"
 *  @note DOS VA 0x3aedb, 134 bytes. */
void awayteam_toggle_polys_on(void)

{
  
  if (g_away_polys_on != 0) {
    g_away_polys_on = 0;
    strcpy(g_away_polys_label,"Toggle Polys   OFF");
    *(size_t *)(g_away_polys_label + 0x14) = strlen(g_away_polys_label);
  }
  else {
    g_away_polys_on = 1;
    strcpy(g_away_polys_label,"Toggle Polys   ON");
    *(size_t *)(g_away_polys_label + 0x14) = strlen(g_away_polys_label);
  }
  return;
}

/** @brief (inferred [inf]) contains the string "Toggle Objs    ON"
 *  @note DOS VA 0x3af61, 134 bytes. */
void awayteam_toggle_objs_on(void)

{
  
  if (g_away_objs_on != 0) {
    g_away_objs_on = 0;
    strcpy(g_away_objs_label,"Toggle Objs    OFF");
    *(size_t *)(g_away_objs_label + 0x14) = strlen(g_away_objs_label);
  }
  else {
    g_away_objs_on = 1;
    strcpy(g_away_objs_label,"Toggle Objs    ON");
    *(size_t *)(g_away_objs_label + 0x14) = strlen(g_away_objs_label);
  }
  return;
}

/** @brief (inferred [inf]) contains the string "Toggle Bitmaps ON"
 *  @note DOS VA 0x3afe7, 134 bytes. */
void awayteam_toggle_bitmaps_on(void)

{
  
  if (g_away_bitmaps_on != 0) {
    g_away_bitmaps_on = 0;
    strcpy(g_away_bitmaps_label,"Toggle Bitmaps OFF");
    *(size_t *)(g_away_bitmaps_label + 0x14) = strlen(g_away_bitmaps_label);
  }
  else {
    g_away_bitmaps_on = 1;
    strcpy(g_away_bitmaps_label,"Toggle Bitmaps ON");
    *(size_t *)(g_away_bitmaps_label + 0x14) = strlen(g_away_bitmaps_label);
  }
  return;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x1320f0.
 *  @note DOS VA 0x3b38c, 72 bytes. */
void awayteam_3b38c(int param_1,int param_2)

{
  if (g_away_dialog_open != 0) {
    if (param_1 != -1) {
      if (param_1 != 0) {
        *(byte *)(g_away_dialog_open + 0x15) |= 8;
      }
      else {
        *(byte *)(g_away_dialog_open + 0x15) &= 0xf7;
      }
    }
    if (param_2 != -1) {
      g_away_dialog_arg = (undefined1)param_2;
    }
  }
  return;
}

void awayteam_3b3d4(void)

{
  undefined1 local_ac [144];
  int local_1c;
  int local_18;
  int local_14;
  
  local_1c = g_vmstate->world + -1;
  if ((local_1c < 0) || (6 < local_1c)) {
    sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
  }
  local_14 = (*(int *)(&g_away_range_hi + local_1c * 0xc) - *(int *)(&g_away_range_lo + local_1c * 0xc)) + 1;
  local_18 = (int)crt_rand() % local_14;
  runtime_b0b03(local_ac,*(undefined4 *)(&g_away_range_fmt + local_1c * 0xc), *(int *)(&g_away_range_lo + local_1c * 0xc) + local_18);
  sounds_load_ambient_track((char *)(local_ac),0,0,0x3fff);
  g_title_flag_c = 1;
  return;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x132864.
 *  @note DOS VA 0x3bbf3, 38 bytes. */
void awayteam_3bbf3(void)

{
  if (!!(g_title_flag_a)) {
    g_title_flag_a = '\0';
  }
  awayteam_load_room_ambience();
  return;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x1328a4.
 *  @note DOS VA 0x3bc19, 81 bytes. */
void awayteam_3bc19(uint param_1)

{
  
  if ((param_1 & 1) != 0) {
    sounds_sound_confused();
    if ((!sounds_22e50()) && (!!(g_ambient_audio_enabled))) {
      awayteam_3bbf3();
    }
  }
  if ((param_1 & 2) != 0) {
    newwins_run_window_events(&g_main_window,0);
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3c59c, 61 bytes. */
void awayteam_3c59c(Menu *param_1,undefined4 param_2,undefined4 param_3)

{
  awayteam_set_text_colors(0x14,0);
  awayteam_select_font(1);
  awayteam_33e06((int)(short)param_2,(int)(short)param_3,param_1);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3cc74, 24 bytes. */
void awayteam_3cc74(int param_1)

{
  *(byte *)(param_1 + 0x38) &= 0xdb;
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3cc8c, 24 bytes. */
void awayteam_3cc8c(int param_1)

{
  *(byte *)(param_1 + 0x38) |= 4;
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3cca4, 29 bytes. */
undefined4 awayteam_3cca4(void)

{
  return 1;
}

void dbgmenu_combat_toggle_debug(void)

{
  uint *puVar2;
  undefined1 local_1c [8];
  uint local_14;
  
  if (g_Combat_211380 == (Combat *)0x0) {
    win_2de29("ERROR: Space combat not initialized yet.");
  }
  else {
    if (mono_prompt("Which ship id?",0,local_1c,4) != 0) {
      local_14 = runtime_b55b8(local_1c);
      if (((int)local_14 < 0) || (*(uint *)g_Combat_211380 < local_14)) {
        win_2de29("ERROR: Illegal ship type");
      }
      else {
        puVar2 = (uint *)(*(int *)(*(int *)(&g_Combat_211380->field_0x10 + local_14 * 4) + 0x550) + 0x1c);
        *puVar2 = (uint)(*puVar2 == 0);
      }
    }
  }
  return;
}

void awayteam_314cc(undefined4 *param_1)

{
  uint uVar1;
  
  if (((param_1[0xc] != 0) && (param_1[0xd] != 0)) && (param_1[0xe] != 0)) {
    uVar1 = param_1[0xf];
    if (uVar1 == 0) {
      awayteam_36113(*param_1,param_1[1],param_1[0xc]);
    }
    else if (uVar1 < 2) {
      awayteam_36113(*param_1,param_1[1],param_1[0xd]);
    }
    else if (uVar1 == 2) {
      awayteam_36113(*param_1,param_1[1],param_1[0xe]);
    }
    else {
      param_1[0xf] = 0;
      awayteam_36113(*param_1,param_1[1],param_1[0xc]);
    }
    awayteam_update_span_bounds(*param_1,param_1[1],param_1[2],param_1[3]);
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x319a4, 730 bytes. */
void awayteam_319a4(int *param_1)

{
  uint local_14;
  
  if (10 < param_1[1]) {
    param_1[1] = 10;
  }
  if (param_1[1] < 0) {
    param_1[1] = 0;
  }
  for (local_14 = 0; local_14 < (uint)param_1[1]; local_14++) {
    awayteam_36113(local_14 * 10 + param_1[4],param_1[5],param_1[10]);
    awayteam_350ce(local_14 * 10 + param_1[4] + 1,param_1[5],param_1[5] + 0x12,0);
    awayteam_350ce(local_14 * 10 + param_1[4] + 0xb,param_1[5],param_1[5] + 0x12,0);
  }
  awayteam_35106(param_1[5] + -1,param_1[4],param_1[4] + 0x67,0);
  awayteam_35106(param_1[5] + -2,param_1[4],param_1[4] + 0x67,0);
  awayteam_35106(param_1[5],param_1[4],param_1[4] + 0x67,0);
  awayteam_35106(param_1[5] + 0x12,param_1[4],param_1[4] + 0x67,0);
  awayteam_35106(param_1[5] + 0x11,param_1[4],param_1[4] + 0x67,0);
  if (param_1[1] < 10) {
    for (local_14 = param_1[1]; local_14 < 10; local_14++) {
      cpputils_fill_rect(local_14 * 10 + param_1[4],param_1[5],local_14 * 10 + param_1[4] + 9, param_1[5] + 0xf,0);
      cpputils_fill_rect(local_14 * 10 + param_1[4] + 1,param_1[5],local_14 * 10 + param_1[4] + 8, param_1[5] + 0xe,0x84);
    }
  }
  if (*param_1 != 0) {
    awayteam_350ce(*param_1 * 10 + param_1[4],param_1[5],param_1[5] + 0x11,0xad);
    awayteam_350ce(*param_1 * 10 + param_1[4] + -9,param_1[5],param_1[5] + 0x11,0xad);
    awayteam_35106(param_1[5],param_1[4] + -9 + *param_1 * 10,*param_1 * 10 + param_1[4],0xad);
    awayteam_35106(param_1[5] + 0x11,param_1[4] + -9 + *param_1 * 10,*param_1 * 10 + param_1[4],0xad);
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x31c7e, 444 bytes. */
void awayteam_31c7e(uint *param_1)

{
  uint local_14;
  
  if (10 < (int)*param_1) {
    *param_1 = 10;
  }
  if ((int)*param_1 < 0) {
    *param_1 = 0;
  }
  if (10 < (int)param_1[1]) {
    param_1[1] = 10;
  }
  if ((int)param_1[1] < 0) {
    param_1[1] = 0;
  }
  if (param_1[10] != 0) {
    awayteam_36113(param_1[4],param_1[5],param_1[10]);
  }
  for (local_14 = *param_1; local_14 < 10; local_14++) {
    cpputils_fill_rect(local_14 * 0xc + param_1[4] + 2,param_1[5] + 2, local_14 * 0xc + param_1[4] + 10,param_1[5] + 0x14,0x82);
  }
  if (param_1[1] != 0) {
    for (local_14 = 0; local_14 < param_1[1]; local_14++) {
      awayteam_350ce(local_14 * 0xc + param_1[4],param_1[5] + 1,param_1[5] + 0x16,0xaf);
      awayteam_350ce((local_14 + 1) * 0xc + param_1[4],param_1[5] + 1,param_1[5] + 0x16,0xaf);
      awayteam_35106(param_1[5] + 1,local_14 * 0xc + param_1[4],(local_14 + 1) * 0xc + param_1[4],0xaf );
      awayteam_35106(param_1[5] + 0x16,local_14 * 0xc + param_1[4],(local_14 + 1) * 0xc + param_1[4], 0xaf);
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x31e3a, 569 bytes. */
void awayteam_31e3a(int *param_1)

{
  int iVar1;
  int iVar2;
  uint local_14;
  
  if (10 < *param_1) {
    *param_1 = 10;
  }
  if (*param_1 < 0) {
    *param_1 = 0;
  }
  if (10 < param_1[1]) {
    param_1[1] = 10;
  }
  if (param_1[1] < 0) {
    param_1[1] = 0;
  }
  if (param_1[10] != 0) {
    awayteam_36113(param_1[4],param_1[5],param_1[10]);
  }
  for (local_14 = param_1[1]; local_14 < 10; local_14++) {
    cpputils_fill_rect(param_1[4] + 1 + local_14 * 10,param_1[5] + 1,local_14 * 10 + param_1[4] + 9, param_1[5] + 0x11,0x84);
    cpputils_fill_rect(local_14 * 10 + param_1[4] + 2,param_1[5] + 2,local_14 * 10 + param_1[4] + 8, param_1[5] + 0x10,0x87);
    cpputils_fill_rect(local_14 * 10 + param_1[4] + 3,param_1[5] + 3,local_14 * 10 + param_1[4] + 7, param_1[5] + 0xf,0x85);
  }
  if ((*param_1 != param_1[1]) && (0 < *param_1)) {
    iVar1 = *param_1;
    iVar2 = iVar1 + -1;
    awayteam_350ce(iVar2 * 10 + param_1[4],param_1[5] + 1,param_1[5] + 0x11,0xad);
    awayteam_350ce(iVar1 * 10 + param_1[4],param_1[5] + 1,param_1[5] + 0x11,0xad);
    awayteam_35106(param_1[5] + 1,param_1[4] + iVar2 * 10,iVar1 * 10 + param_1[4],0xad);
    awayteam_35106(param_1[5] + 0x12,iVar2 * 10 + param_1[4],param_1[4] + iVar1 * 10,0xad);
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x32116, 374 bytes. */
uint awayteam_32116(int *param_1)

{
  uint uVar4;
  uint uVar3;
  int iVar2;
  int iVar1;
  uint local_18;
  int local_14;
  
  cpputils_fill_rect(param_1[4],param_1[5],param_1[4] + 0x79,param_1[5] + 0x13,0);
  if (param_1[1] != 0) {
    iVar1 = param_1[1];
    iVar2 = param_1[1];
    for (local_18 = 0; local_18 < (uint)((int)(iVar1) / 5); local_18 = local_18 + 1 ) {
      cpputils_fill_rect(local_18 * 6 + param_1[4],param_1[5],local_18 * 6 + param_1[4] + 6, param_1[5] + 0x11,0xaf);
    }
  }
  uVar3 = (uint)((int)(*param_1) / 5);
  for (local_18 = 0; local_18 < uVar3; local_18++) {
    cpputils_fill_rect(local_18 * 6 + param_1[4] + 1,param_1[5] + 1,local_18 * 6 + param_1[4] + 5, param_1[5] + 0x10,0xad);
  }
  uVar4 = local_18;
  if ((int)uVar3 < 0x14) {
    uVar4 = uVar3;
    for (local_18 = uVar3; local_18 < 0x14; local_18++) {
      cpputils_fill_rect(local_18 * 6 + param_1[4] + 1,param_1[5] + 1,local_18 * 6 + param_1[4] + 5, param_1[5] + 0x10,0x84);
      uVar4 = local_18;
    }
  }
  return uVar4;
}

void awayteam_3228c(int *param_1)

{
  int local_2c;
  uint local_28;
  uint local_24;
  uint local_20;
  uint local_1c;
  int local_18;
  int local_14;
  
  if (100 < param_1[1]) {
    param_1[1] = 100;
  }
  if (param_1[1] < 0) {
    param_1[1] = 0;
  }
  if (100 < *param_1) {
    *param_1 = 100;
  }
  if (*param_1 < 0) {
    *param_1 = 0;
  }
  if ((*(unsigned *)((char *)param_1 + 0x19) & 4) != 0) {
    awayteam_32116(param_1);
    awayteam_update_span_bounds(param_1[4],param_1[5],param_1[4] + 0x77,param_1[5] + 0x13);
  }
  else {
    if ((*(unsigned *)(param_1 + 6) & 0x40) != 0) {
      awayteam_31c7e(param_1);
      awayteam_update_span_bounds(param_1[4],param_1[5],param_1[4] + 0x7d,param_1[5] + 0x19);
    }
    else {
      if ((*(unsigned *)((char *)param_1 + 0x19) & 0x10) != 0) {
        awayteam_31e3a(param_1);
        awayteam_update_span_bounds(param_1[4],param_1[5],param_1[4] + 0x65,param_1[5] + 0x13);
      }
      else {
        awayteam_350ce(param_1[4] + -4,param_1[5],param_1[5] + 0xf,0xad);
        awayteam_350ce(param_1[4] + -3,param_1[5],param_1[5] + 0xf,0xad);
        if ((*(unsigned *)((char *)param_1 + 0x19) & 1) != 0) {
          awayteam_319a4(param_1);
          awayteam_update_span_bounds(param_1[4],param_1[5],param_1[4] + 0x6c,param_1[5] + 0x13);
        }
        else {
          awayteam_36113(param_1[4],param_1[5],param_1[10]);
          local_20 = (uint)((int)(param_1[1]) / 5);
          local_1c = (uint)((int)(param_1[1]) % 5);
          local_28 = local_20;
          if ((int)local_20 < 0x14) {
            while (local_28 = local_28 + 1, local_28 < 0x14) {
              cpputils_fill_rect(local_28 * 6 + param_1[4],param_1[5],local_28 * 6 + param_1[4] + 4, param_1[5] + 0xf,0x84);
            }
            if (-1 < (int)local_1c) {
              for (local_28 = local_1c; local_28 < 5; local_28 = local_28 + 1) {
                awayteam_350ce(local_20 * 6 + param_1[4] + local_28,param_1[5],param_1[5] + 0xf,0x84);
              }
            }
          }
          if (param_1[1] == 0) {
            awayteam_350ce(param_1[4] + -2,param_1[5],param_1[5] + 0xf,0);
            awayteam_350ce(param_1[4] + -1,param_1[5],param_1[5] + 0xf,0);
          }
          if (*param_1 != 0) {
            local_20 = (int)ROUND(__CHP(g_x87_lost)) + param_1[4];
            if ((uint)param_1[4] < local_20) {
              for (local_28 = 0; local_28 < 7; local_28 = local_28 + 1) {
                awayteam_35106(param_1[5] + local_28,param_1[4] + -2,local_20,0xad);
              }
              if (param_1[4] + 4U <= local_20) {
                awayteam_35106(param_1[5] + 6,param_1[4] + -2,local_20 - 5,0xa9);
              }
              if (param_1[4] + 3U < local_20) {
                awayteam_35106(param_1[5] + 6,local_20 - 4,local_20,0xad);
              }
              if (param_1[4] + 2U < local_20) {
                awayteam_35106(param_1[5] + 7,local_20 - 3,local_20,0xad);
              }
              if (param_1[4] + 1U < local_20) {
                awayteam_35106(param_1[5] + 8,local_20 - 2,local_20,0xad);
              }
              if ((uint)param_1[4] < local_20) {
                awayteam_35106(param_1[5] + 9,local_20 - 1,local_20,0xad);
              }
            }
            awayteam_350ce(local_20,param_1[5],param_1[5] + 10,0xae);
          }
          if (((*(unsigned *)((char *)param_1 + 0x19) & 2) != 0) && (param_1[0xb] != 0)) {
            local_14 = param_1[0xb];
            cpputils_fill_rect(param_1[4],param_1[5] + 0x13,param_1[4] + 4,param_1[5] + 0x17,0xd);
            local_24 = (uint)((int)(*(undefined4 *)(local_14 + 0x78)) / 5);
            if (local_24 == 0) {
              local_24 = 1;
            }
            for (local_28 = 1; local_28 <= local_24; local_28 = local_28 + 1) {
              cpputils_fill_rect(local_28 * 6 + param_1[4],param_1[5] + 0x13, local_28 * 6 + param_1[4] + 4,param_1[5] + 0x17,0x23);
            }
            for (local_28 = local_24; local_28 < 0x14; local_28 = local_28 + 1) {
              cpputils_fill_rect(local_28 * 6 + param_1[4],param_1[5] + 0x13, local_28 * 6 + param_1[4] + 4,param_1[5] + 0x17,0x10);
            }
            awayteam_update_span_bounds (param_1[4],param_1[5] + 0x13,param_1[4] + 0x77,param_1[5] + 0x1a);
          }
          awayteam_update_span_bounds(param_1[4],param_1[5],param_1[4] + 0x77,param_1[5] + 0x11);
        }
      }
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x36e54, 253 bytes. */
void awayteam_36e54(int param_1,int param_2,int param_3,int param_4)

{
  struct {
    ushort width, height;
    byte pixels[5 * 50];
  } bitmap;
  undefined1 *local_1c;
  int local_18;
  int local_14;
  
  bitmap.width = 5;
  bitmap.height = 50;
  local_1c = bitmap.pixels;
  for (local_14 = 0; local_14 < 0x32; local_14 = local_14 + 2) {
    local_18 = 100 - (local_14 * 100) / 0x32;
    if (param_3 < local_18) {
      memcpy(local_1c,&g_away_cursor_rect_a,10);
      local_1c = local_1c + 10;
    }
    else if (param_4 < local_18) {
      memcpy(local_1c,&g_away_cursor_rect_b,10);
      local_1c = local_1c + 10;
    }
    else {
      memcpy(local_1c,&g_away_cursor_rect_c,10);
      local_1c = local_1c + 10;
    }
  }
  awayteam_32b99(param_1,param_2,&bitmap);
  awayteam_update_span_bounds(param_1,param_2,param_1 + 4,param_2 + 0x31);
  return;
}

void awayteam_current_person_set(int param_1)

{
  void *pvVar3;
  Menu *self;
  int *local_34;
  int local_30;
  int local_2c;
  int *local_28;
  Object *local_24;
  int *local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  if ((g_vmstate->awayTeam != (void *)0x0) || (g_vmstate->stunnedCrew != (void *)0x0)) {
    local_24 = (Object *)object_find(g_away_cur_object);
    if (local_24 == (Object *)0x0) {
      mono_print("%s\n","current person not set!");
      mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\objects\\awayteam.cpp",0x135);
      sttng_fatal_error(0,"current person not set!",config_error_exit_code());
    }
    local_20 = lists_find_node(g_vmstate->awayTeam,local_24);
    if (local_20 == (int *)0x0) {
      if (param_1 == 0) {
        if (g_vmstate->awayTeam != (void *)0x0) {
          param_1 = 1;
          local_20 = (int *)(g_vmstate->awayTeam);
        }
      }
      else {
        local_20 = (int *)(g_vmstate->awayTeam);
      }
      if (local_20 == (int *)0x0) {
        return;
      }
    }
    local_28 = local_20;
    if (param_1 != 0) {
      do {
        local_20 = (int *)local_20[2];
        if (local_20 == (int *)0x0) {
          local_20 = (int *)(g_vmstate->awayTeam);
        }
        local_24 = (Object *)*local_20;
      } while (((local_24->flags & 0x20) == 0) || ((*(signed char *)((char *)local_24->phaser + 7) <= *(signed char *)((char *)local_24->phaser + 9) && (local_20 != local_28))));
      g_vmstate->selectedId = (dword)local_24->id;
      g_vmstate->selected = local_24;
      g_away_cur_object = (undefined4)(local_24->id);
    }
    if (((uint)(g_away_talk_active) != (uint)(0)) && (g_away_talk_active != 0)) {
      self = (Menu *)sprite_destroy(g_away_talk_active,0);
      util_free(self);
    }
    pvVar3 = util_alloc_zeroed(0xb8,"..\\objects\\awayteam.cpp",0x165);
    if (pvVar3 != (void *)0x0) {
      local_34 = sprite_23ce6(pvVar3,newwins_1cb23(g_away_cur_object),0);
    }
    else {
      local_34 = (int *)0x0;
    }
    g_away_talk_active = (undefined4)(local_34);
    sprite_24492(local_34,1);
    sprite_2421e(g_away_talk_active,0x4b,0x1dc,0);
    local_14 = *(int *)((char *)local_24->phaser + 4) >> 0x18;
    if (local_14 < 0) {
      local_14 = 0;
    }
    if ((g_away_resource != 0) && (local_24 != (Object *)0x0)) {
      awayteam_36e54((*(int *)(DAT_0020fd30 + 0x1e) >> 0x10) + 100, (*(int *)(DAT_0020fd30 + 0x20) >> 0x10) + 0x1a, (local_14 * 100) / (*(int *)((char *)local_24->phaser + 3) >> 0x18), ((*(int *)((char *)local_24->phaser + 6) >> 0x18) * 100) / (*(int *)((char *)local_24->phaser + 3) >> 0x18));
    }
  }
  return;
}

void awayteam_say_fail_line(undefined4 param_1,undefined4 param_2)

{
  undefined *puVar1;
  
  g_talk_active = 0;
  puVar1 = lib3d_stock_fail_line(param_2,g_away_cur_object,param_1);
  if (puVar1 != (undefined *)0x0) {
    talk_string(g_vmstate->world,g_vmstate->teamLead,g_away_cur_object,puVar1,0xffffffff,0xffffffff, 0xffffffff);
  }
  g_talk_active = 1;
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x37263, 932 bytes. */
void awayteam_37263(void)

{
  uint extraout_var;
  void *pvVar5;
  Object *self;
  uint local_2c;
  Object *local_28;
  int *local_24;
  int *local_20;
  int local_1c;
  int local_18;
  char *local_14;
  
  local_1c = 0;
  while (local_20 = (int *)lists_nth(g_vmstate->awayTeam,local_1c), local_20 != (int *)0x0) {
    local_28 = (Object *)*local_20;
    if ((local_28->region == 0xffffffff)) {
      awaycurs_3fa61(2,local_28->x,local_28->y,&local_28->region,0);
      if ((local_28->region != 0xffffffff)) {
        for (local_24 = (int *)(g_vmstate->actionSquares); local_24 != 0;
            local_24 = (int *)local_24[2]) {
          self = (Object *)*local_24;
          if ((local_28->region == self->region)) {
            local_2c = awayteam_3cc3c(local_28->sprite);
            if (((int)(local_2c) != 0)) {
              if (local_28->sprite != (void *)0x0) {
                awayteam_3cc8c(local_28->sprite);
              }
              g_vmstate->selectedId = (dword)local_28->id;
              g_vmstate->selected = local_28;
              object_perform_action(self,0,local_28->id,0xffffffff,0xffffffff,0xffffffff);
              if (g_vmstate->flag0 != 0) break;
              if (local_28->sprite != (void *)0x0) {
                awayteam_3cc74(local_28->sprite);
              }
                      }
          }
        }
          }
    }
    local_1c = local_1c + 1;
  }
  if (((g_vmstate->selected->flags & 0x20) == 0) || (*(int *)((int)&g_vmstate->selected->field16_0x2c + 1) >> 0x18 != g_vmstate->screen)) {
    awayteam_current_person_set(1);
  }
  if ((g_vmstate->selected == (Object *)0x0) || (*(signed char *)((char *)g_vmstate->selected->phaser + 7) <= *(signed char *)((char *)g_vmstate->selected->phaser + 9))) {
    awayteam_current_person_set(1);
  }
  for (local_24 = (int *)(g_vmstate->awayTeam); local_24 != (int *)0x0; local_24 = (int *)local_24[2]) {
    if (*(signed char *)(*(int *)((*local_24) + 0x44) + 9) < *(signed char *)(*(int *)((*local_24) + 0x44) + 7)) {
      if (*(signed char *)(*(int *)((*local_24) + 0x44) + 7) < *(signed char *)(*(int *)((*local_24) + 0x44) + 6)) {
        *(undefined1 *)((*local_24) + 8) = 1;
      }
      else {
        *(undefined1 *)((*local_24) + 8) = 0;
      }
    }
    else if (*(int *)(*(int *)((*local_24) + 0x44) + 4) >> 0x18 >= 0) {
      *(undefined1 *)((*local_24) + 8) = 2;
      if (*(int *)(*(int *)((*local_24) + 0x44) + 0x1c) < (g_game_clock + -0x110d)) {
        local_14 = (char *)(*(int *)((*local_24) + 0x44) + 7);
        *local_14 = *local_14 + '\x01';
        local_18 = *(int *)((*local_24) + 0x44);
        *(int *)(local_18 + 0x1c) = g_game_clock;
        *(undefined4 *)(*(int *)((*local_24) + 0x44) + 0x20) = *(undefined4 *)(local_18 + 0x1c);
        if (*(signed char *)(*(int *)((*local_24) + 0x44) + 9) < *(signed char *)(*(int *)((*local_24) + 0x44) + 7)) {
          *(undefined1 *)(*(int *)((*local_24) + 0x44) + 10) = 0;
        }
      }
    }
    else {
      *(undefined1 *)((*local_24) + 8) = 3;
    }
  }
  local_24 = (int *)(g_vmstate->stunnedCrew);
  if (local_24 == 0) {
    return;
  }
  do {
    while( true ) {
      if (local_24 == 0) {
        return;
      }
      local_28 = (Object *)*local_24;
      if ((((local_28->phaser != (void *)0x0) && (*(signed char *)((char *)local_28->phaser + 7) <= *(signed char *)((char *)local_28->phaser + 9))) && (*(int *)((char *)local_28->phaser + 0x1c) < (g_game_clock + -0x110d))) && (0 < *(int *)((char *)local_28->phaser + 4) >> 0x18)) break;
awayteam_label_375f2:
      local_24 = (int *)local_24[2];
    }
    local_14 = (char *)((int)local_28->phaser + 7);
    *local_14 = *local_14 + '\x01';
    pvVar5 = local_28->phaser;
    *(int *)((char *)pvVar5 + 0x1c) = g_game_clock;
    *(undefined4 *)((char *)local_28->phaser + 0x20) = *(undefined4 *)((char *)pvVar5 + 0x1c);
    if ((*(signed char *)((char *)local_28->phaser + 7) <= *(signed char *)((char *)local_28->phaser + 9)) || (*(int *)((int)&local_28->field16_0x2c + 1) >> 0x18 != g_vmstate->screen)) {
      diff_record_phaser(local_28);
      goto awayteam_label_375f2;
    }
    local_24 = (int *)local_24[2];
    result_move_object(local_28,1);
    local_28->state = 1;
  } while( true );
}

/** @brief (not yet identified)
 *  @relates Object
 *  @note DOS VA 0x37607, 369 bytes. */
int * awayteam_37607(Object *self,int *param_2)

{
  int local_34;
  int *local_30;
  int *local_2c;
  int local_28;
  int *local_24;
  int local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  local_30 = (int *)0x0;
  local_24 = param_2;
  do {
    if (local_24 == (int *)0x0) {
      return local_30;
    }
    local_2c = (int *)*local_24;
    if ((*(int *)((char *)local_2c + 0x2d) >> 0x18 == g_vmstate->screen)) {
      local_28 = local_2c[0x3a];
      if (((*(unsigned *)(local_28 + 0x15) & 2) == 0)) {
        if (((local_2c[7] != -1) && (local_2c[8] != -1))) {
          local_20 = local_2c[7];
          local_1c = local_2c[8];
          local_18 = (local_2c[0xf] >> 0x10) + local_20 + -1;
          local_14 = (*(int *)((char *)local_2c + 0x3e) >> 0x10) + local_1c + -1;
        }
        else {
          local_20 = *(int *)(local_28 + 0x1e) >> 0x10;
          local_1c = *(int *)(local_28 + 0x20) >> 0x10;
          local_18 = *(int *)(local_28 + 0x22) >> 0x10;
          local_14 = *(int *)(local_28 + 0x24) >> 0x10;
        }
        if (((((*(undefined4 *)&self->anim) <= local_18) && (local_20 <= (*(undefined4 *)&self->anim))) && (self->x <= local_14)) && (local_1c <= self->x)) {
          if (local_30 != (int *)0x0) {
            local_28 = newwins_20d78(local_28);
            if (newwins_20d78(local_30[0x3a]) <= local_28) goto awayteam_loop_37629;
          }
          if ((*local_2c != g_away_cur_object) || (DAT_0020fdac != 0)) {
            local_30 = local_2c;
          }
        }
          }
    }
awayteam_loop_37629:
    local_24 = (int *)local_24[2];
  } while( true );
}

/** @brief (not yet identified)
 *  @relates Object
 *  @note DOS VA 0x37778, 332 bytes. */
int * awayteam_37778(Object *self)

{
  int local_38;
  void *local_34;
  void *local_30;
  void *local_2c;
  int local_28;
  int *local_24;
  int local_20;
  int local_1c;
  int *local_18;
  int local_14;
  
  local_24 = (int *)0x0;
  local_38 = *(int *)&g_vmstate->field_0x90;
  if ((g_away_action_mode == '\x03') && (DAT_0020fdac == 0)) {
    local_34 = (void *)0x0;
    local_30 = (void *)0x0;
  }
  else {
    local_34 = g_vmstate->awayTeam;
    local_30 = g_vmstate->stunnedCrew;
  }
  local_2c = g_vmstate->stunned;
  for (local_14 = 0; local_14 < 4; local_14 = local_14 + 1) {
    if ((&local_38)[local_14] != 0) {
      local_18 = awayteam_37607(self,(&local_38)[local_14]);
      if (local_18 != (int *)0x0) {
        local_1c = (local_18[0xf] >> 0x10) * (*(int *)((char *)local_18 + 0x3e) >> 0x10);
        if (local_24 != (int *)0x0) {
          if (local_1c < (int)((local_20 + (local_20 >> 0x1f) * -4) - (uint)((local_20 >> 0x1f) << 1 < 0)) >> 2 ) {
            local_24 = local_18;
            local_20 = local_1c;
          }
          else {
            if (newwins_20d78(local_18[0x3a]) < newwins_20d78(local_24[0x3a])) {
              local_24 = local_18;
              local_20 = local_1c;
            }
          }
        }
        else {
          local_24 = local_18;
          local_20 = local_1c;
        }
      }
    }
  }
  return local_24;
}

void awayteam_bad_verb_prep(Object *self,Object *param_2)

{
  signed char cVar1;
  char *pcVar2;
  signed char local_8c [52];
  signed char local_58 [52];
  char *local_24;
  char *local_20;
  char *local_1c;
  char *local_18;
  char *local_14;
  
  local_24 = "Use";
  local_18 = (char *)(&g_away_verb_text);
  if (self->talk[0x62] == '-') {
    for (local_20 = self->talk + 0x61; local_14 = local_20, *local_20 != '-';
        local_20 = local_20 + -1) {
    }
    do {
      local_14 = local_14 + -1;
    } while (*local_14 != '-');
    if ((local_20 < self->talk) || (local_14 < self->talk)) {
      mono_print("Bad verb/prep string");
    }
    local_20 = local_20 + 1;
    local_1c = (char *)(local_58);
    while (*local_20 != '-') {
      cVar1 = *local_20;
      local_20 = local_20 + 1;
      pcVar2 = local_1c + 1;
      *local_1c = cVar1;
      local_1c = pcVar2;
    }
    *local_1c = '\0';
    local_14 = local_14 + 1;
    local_1c = (char *)(local_8c);
    while (*local_14 != '-') {
      cVar1 = *local_14;
      pcVar2 = local_1c + 1;
      local_14 = local_14 + 1;
      *local_1c = cVar1;
      local_1c = pcVar2;
    }
    *local_1c = '\0';
    local_24 = (char *)(local_8c);
    local_18 = (char *)(local_58);
  }
  if (((param_2 != (Object *)0x0) && (*local_18 != '\0'))) {
    runtime_b0b03(&g_away_message_buf,"%s %s %s %s",local_24,self->name,local_18,param_2->name);
  }
  else {
    runtime_b0b03(&g_away_message_buf,"%s %s",local_24,self->name);
  }
  return;
}

extern char * PTR_s_Look_at_001597d4;
#define DAT_0020fdac (*(int **)&DAT_0020fdac)
undefined4 awayteam_37a0a(undefined4 param_1,int param_2)

{
  Object *self;
  int local_28;
  int local_24;
  int local_20;
  Object *local_1c;
  int local_18;
  int local_14;
  
  local_14 = g_away_item_base + *(int *)(param_2 + 0xc);
  if ((g_away_item_count <= local_14) || ((int *)(local_14 * 0xc + g_away_item_table) == DAT_0020fdac)) {
    awaycurs_select_cursor((*(undefined4 *)((char *)&g_away_cur_object + 1)) >> 0x18,0);
    return 0xffffffff;
  }
  local_1c = (Object *)object_find(*(undefined4 *)(local_14 * 0xc + g_away_item_table));
  if (!!(g_away_action_mode)) {
    if (g_away_action_mode != '\x03') {
      return 0xffffffff;
    }
    if (DAT_0020fdac != 0) {
      if (*DAT_0020fdac <= 0x10) {
        return 0xffffffff;
      }
      self = (Object *)object_find(*DAT_0020fdac);
      awaycurs_select_cursor((*(undefined4 *)((char *)&g_away_cur_object + 1)) >> 0x18,1);
      awayteam_bad_verb_prep(self,local_1c);
      g_away_mission_active = (undefined4)(&g_away_message_buf);
      *(byte *)(g_away_button_hilite + 0x14) |= 4;
      return 0xffffffff;
    }
  }
  awaycurs_select_cursor((*(undefined4 *)((char *)&g_away_cur_object + 1)) >> 0x18,1);
  runtime_b0b03(&g_away_message_buf,"%s %s",(&PTR_s_Look_at_001597d4)[(*(undefined4 *)((char *)&g_away_cur_object + 1)) >> 0x18],local_1c->name);
  g_away_mission_active = (undefined4)(&g_away_message_buf);
  *(byte *)(g_away_button_hilite + 0x14) |= 4;
  return 0xffffffff;
}
#undef DAT_0020fdac

extern char * PTR_s_Look_at_001597d4;
#define DAT_0020fdac (*(int **)&DAT_0020fdac)
undefined4 awayteam_37b64(undefined4 param_1,undefined4 param_2,Object *param_3)

{
  size_t sVar3;
  Object *this_00;
  undefined4 uVar2;
  Object *self;
  bool bVar1;
  
  if (param_3->x <= 0x18f) {
    self = (Object *)awayteam_37778(param_3);
    if (((self == (Object *)0x0) || (*(int *)((int)&self->region + 2) >> 0x18 == 2)) || (*(int *)((int)&self->region + 2) >> 0x18 == 3)) {
      g_away_message_buf = 0;
      g_away_mission_active = (undefined4)((undefined *)0x0);
      *(byte *)(g_away_button_hilite + 0x14) |= 4;
      g_away_last_target = (undefined4)((undefined *)0xffffffff);
      if (g_away_action_mode == '\x01') {
        uVar2 = *(undefined4 *)&param_3->anim;
        uVar2 = awaycurs_3fa61(0,uVar2,param_3->x,0,0);
        awaycurs_select_cursor((*(undefined4 *)((char *)&g_away_cur_object + 1)) >> 0x18,uVar2);
      }
      else {
        awaycurs_select_cursor((*(undefined4 *)((char *)&g_away_cur_object + 1)) >> 0x18,0);
      }
    }
    else {
      if ((uint)(g_away_last_target) != (uint)(self->id)) {
        g_away_last_target = (undefined4)(self->id);
        if (DAT_0020fdac != 0) {
          this_00 = (Object *)object_find(*DAT_0020fdac);
          awayteam_bad_verb_prep(this_00,self);
        }
        else {
          if (((((!!(g_away_has_lead)) && (g_vmstate->teamLead != (Object *)0x0))) && (g_vmstate->teamLead != self))) {
            sVar3 = strlen(self->name);
            if (sVar3 != 0) {
              awayteam_bad_verb_prep(g_vmstate->teamLead,self);
            }
          }
          else {
            sVar3 = strlen(self->name);
            if (sVar3 != 0) {
              if (g_away_action_mode != '\x03') {
                runtime_b0b03(&g_away_message_buf,"%s %s",(&PTR_s_Look_at_001597d4)[(*(undefined4 *)((char *)&g_away_cur_object + 1)) >> 0x18], self->name);
              }
              else {
                if (0x10 < (int)self->id) {
                  awayteam_bad_verb_prep(self,(Object *)0x0);
                }
              }
            }
          }
        }
        g_away_mission_active = (undefined4)(&g_away_message_buf);
        *(byte *)(g_away_button_hilite + 0x14) |= 4;
      }
      bVar1 = false;
      if (0 < *(int *)((int)&self->field16_0x2c + 3) >> 0x18) {
        if ((g_away_action_mode == '\x01') && ((self->field19_0x32 & 1) != 0)) {
          bVar1 = true;
        }
        else {
          bVar1 = false;
        }
      }
      if (bVar1) {
        awaycurs_select_cursor((*(int *)((int)&self->field16_0x2c + 2) >> 0x18) + 8,0);
      }
      else {
        awaycurs_select_cursor((*(undefined4 *)((char *)&g_away_cur_object + 1)) >> 0x18,1);
      }
    }
  }
  return 0xffffffff;
}
#undef DAT_0020fdac

/** @brief (not yet identified)
 *  @note DOS VA 0x37dc9, 458 bytes. */
undefined4 awayteam_37dc9(undefined4 param_1,undefined4 param_2,int param_3)

{
  Menu *self;
  void *pvVar5;
  int local_3c;
  int local_38;
  int local_34;
  int local_30;
  int *local_2c;
  int local_28;
  int local_24;
  int local_20;
  Object *local_1c;
  undefined4 local_18;
  int local_14;
  
  local_14 = param_3;
  if (((g_vmstate->selected == (Object *)0x0) || (*(signed char *)((char *)g_vmstate->selected->phaser + 7) <= *(signed char *)((char *)g_vmstate->selected->phaser + 9)))) {
    local_18 = 0xffffffff;
  }
  else {
    if ((((short)g_away_pending_conv != -1) && (!(g_away_has_lead)))) {
      if ((((0xf < runtime_b595a((int)(short)g_away_pending_conv - *(int *)(local_14 + 0xc))) || (0xf < runtime_b595a((int)(*(undefined2 *)((char *)&g_away_pending_conv + 2)) - *(int *)(local_14 + 0x10)))) && (local_1c = g_vmstate->teamLead, local_1c != (Object *)0x0)) && (0x10 < (int)local_1c->id)) {
        if ((int)runtime_b2860(newwins_1cb23(local_1c->id),"deficon.spr") != 0) {
          pvVar5 = util_alloc_zeroed(0xb8,"..\\objects\\awayteam.cpp",0x37b);
          if (pvVar5 != (void *)0x0) {
            local_2c = sprite_23ce6(pvVar5,newwins_1cb23(local_1c->id),0);
          }
          else {
            local_2c = (int *)0x0;
          }
          sprite_2619f(local_2c);
          awaycurs_install_cursor(local_2c,local_1c->id);
          g_away_has_lead = '\x01';
          if (local_2c != (int *)0x0) {
            self = (Menu *)sprite_destroy(local_2c,0);
            util_free(self);
          }
        }
      }
    }
    else {
      if ((short)g_away_pending_conv != -1) {
        awayteam_37b64(param_1,param_2,(Object *)(param_3));
      }
    }
    local_18 = 0xfffffffe;
  }
  return local_18;
}

#define DAT_0020fdac (*(int **)&DAT_0020fdac)
/** Screen coordinates delivered by the DOS input callback. */
struct AwayActionPoint {
  char input_header[12];
  int x;
  int y;
};

/** Selection, tool IDs, and action status for one away-team click. */
struct AwayActionFrame {
  int menu_tool_id;
  int switch_target_id;
  unsigned char tool_mode;
  unsigned char reserved_mode[3];
  AwayActionPoint *hit_event;
  int hit_tool_id;
  Object *hit_object;
  undefined4 result;
  const AwayActionPoint *click;
  unsigned int action_result;
  Object *picked;
  int target_id;
};

extern short away_action_start_x; /* DOS 0x20fd9c */
extern short away_action_start_y; /* DOS 0x20fd9e */

extern unsigned char awayteam_action_mode; /* DOS 0x20fda8 */

/** Handles an away-team click or an object selected by the action menu.
 *  @note DOS VA 0x37f93, 2328 bytes.
 */
undefined4 awayteam_handle_action_event(undefined4, char *event, Object *event_data)
{
  unsigned object_perform_action(Object *target, char action, int actor_id,
                                 int tool_id, int x, int y);
  AwayActionFrame frame;

  frame.click = (const AwayActionPoint *)event_data;
  frame.target_id = -1;

  if ((g_vmstate->selected == (Object *)0x0) || (*(signed char *)((char *)g_vmstate->selected->phaser + 7) <= *(signed char *)((char *)g_vmstate->selected->phaser + 9))) {
    frame.result = 0xffffffff;
  }
  else if (((event != (char *)0x0) && (*event == '\x04'))) {
    if ((awayteam_action_mode == (unsigned char)3) && (g_away_click_lock == 0)) {
      if ((*(int *)((char *)&g_away_talk_active + 2)) >> 0x10 == -1) {
        if (frame.click->y > 399) {
          frame.result = 0xffffffff;
          goto finish_action;
        }
        if (g_vmstate->teamLead == (Object *)0x0) {
          frame.result = 0xfffffffe;
          goto finish_action;
        }
        g_away_flag_84 = 0;
      }
      else {
        awaycurs_install_cursor(0,0xffffffff);
      }
      if (*(int *)(g_away_hud_enabled + 0x1e) >> 16 < frame.click->x &&
          *(int *)(g_away_click_window + 0x22) >> 16 > frame.click->x &&
          *(int *)(g_away_hud_enabled + 0x20) >> 16 < frame.click->y &&
          *(int *)(g_away_click_window + 0x24) >> 16 > frame.click->y) {
        g_vmstate->selectedId = g_away_cur_object;
        g_vmstate->selected = (Object *)object_find(g_away_cur_object);
        frame.action_result = object_perform_action(g_vmstate->teamLead,1,g_away_cur_object,frame.target_id,frame.click->x,frame.click->y);
        if (frame.action_result != 0) {
          awayteam_say_fail_line(frame.action_result,1);
        }
      }
      else {
        frame.hit_object = (Object *)awayteam_37778((Object *)frame.click);
        if (frame.hit_object != (Object *)0x0) {
          if (frame.hit_object == g_vmstate->teamLead) {
            if (DAT_0020fdac != 0) {
              frame.hit_tool_id = *DAT_0020fdac;
            }
            else {
              frame.hit_tool_id = -1;
            }
            frame.target_id = frame.hit_tool_id;
            object_queue_op(g_vmstate->selected,2);
            g_vmstate->selectedId = g_away_cur_object;
            g_vmstate->selected = (Object *)object_find(g_away_cur_object);
            frame.action_result = object_perform_action(g_vmstate->teamLead,0,g_away_cur_object,frame.target_id,frame.click->x,frame.click->y);
            if (DAT_0020fdac != 0) {
              frame.action_result = frame.action_result | 2;
            }
            else {
              frame.action_result = frame.action_result & 0xfffffffd;
            }
            awayteam_say_fail_line(frame.action_result,0);
          }
          else {
            frame.target_id = (int)frame.hit_object->id;
            if (g_vmstate->teamLead != (Object *)0x0) {
              object_queue_op(g_vmstate->selected,2);
              g_vmstate->selectedId = g_away_cur_object;
              g_vmstate->selected = (Object *)object_find(g_away_cur_object);
              frame.action_result = object_perform_action(g_vmstate->teamLead,0,g_away_cur_object,frame.target_id,frame.click->x,frame.click->y);
              if (DAT_0020fdac != 0) {
                if (*DAT_0020fdac == 0x7001 && (frame.action_result & 0x8000) == 0) {
                  frame.action_result = frame.action_result | 0x100000;
                  if (g_away_flag_8c == 0) {
                    g_away_flag_8c = (undefined4)(sound_load_sample("tricordr.rac",0,0));
                  }
                  if (!sound_is_playing(g_away_flag_8c)) {
                    sounds_play_sample(g_away_flag_8c,adminmnu_get_dat_102ac4());
                  }
                }
                else {
                  frame.action_result |= 2;
                }
              }
              else {
                frame.action_result &= 0xfffffffd;
              }
              awayteam_say_fail_line(frame.action_result,0);
            }
          }
        }
      }
      g_away_flag_84 = 0;
      away_action_start_x = -1;
      away_action_start_y = -1;
      g_away_has_lead = 0;
    }
    g_away_click_lock = 0;
    frame.result = 0xfffffffe;
  }
  else {
    if (event == (char *)0x0) {
      frame.picked = event_data;
    }
    else {
      frame.hit_event = (AwayActionPoint *)event_data;
      if (frame.hit_event->y > 399) {
        frame.result = 0xffffffff;
        goto finish_action;
      }
      frame.picked = (Object *)awayteam_37778((Object *)frame.hit_event);
    }
    g_away_click_lock = 1;
    if (frame.picked != (Object *)0x0) {
      g_away_flag_84 = 0;
      g_vmstate->teamLead = frame.picked;
      frame.switch_target_id = (int)frame.picked->id;
      frame.tool_mode = awayteam_action_mode;
      switch (frame.tool_mode) {
      case '\x01':
        if (!(g_vmstate->field_0x5c)) {
          object_queue_op(g_vmstate->selected,2);
          g_vmstate->selectedId = g_away_cur_object;
          g_vmstate->selected = (Object *)object_find(g_away_cur_object);
          if ((*(int *)((char *)&frame.picked->region + 2) >> 24) == 2 &&
              (*(int *)&frame.picked->field23_0x3c >> 16) > 1) {
            frame.action_result = object_perform_action(0,4,g_away_cur_object,0xffffffff,frame.click->x,frame.click->y);
          }
          else {
            frame.action_result = object_perform_action(frame.picked,4,g_away_cur_object,frame.switch_target_id,frame.click->x,frame.click->y);
          }
          if (frame.action_result != 0) {
            awayteam_say_fail_line(frame.action_result,4);
          }
        }
        else if (*(int *)((int)&frame.picked->region + 2) >> 0x18 == 2) {
          object_queue_op(g_vmstate->selected,2);
          g_vmstate->selectedId = g_away_cur_object;
          g_vmstate->selected = (Object *)object_find(g_away_cur_object);
          frame.action_result = object_perform_action(frame.picked,0,g_away_cur_object,frame.switch_target_id,frame.click->x,frame.click->y);
          if (frame.action_result != 0) {
            awayteam_say_fail_line(frame.action_result,0);
          }
        }
        break;
      case '\0':
        object_queue_op(g_vmstate->selected,2);
        if (((!!(g_vmstate->field_0x5c)) && (*(int *)((int)&g_vmstate->teamLead->region + 2) >> 0x18 == 2))) {
          g_vmstate->selectedId = g_away_cur_object;
          g_vmstate->selected = (Object *)object_find(g_away_cur_object);
          object_perform_action(g_vmstate->teamLead,0,g_away_cur_object,0xffffffff,frame.click->x,frame.click->y);
        }
        else {
          g_vmstate->selectedId = g_away_cur_object;
          g_vmstate->selected = (Object *)object_find(g_away_cur_object);
          frame.action_result = object_perform_action(g_vmstate->teamLead,2,g_away_cur_object,0xffffffff,frame.click->x,frame.click->y);
          if (frame.action_result != 0) {
            awayteam_say_fail_line(frame.action_result,2);
          }
        }
        break;
      case '\x03':
        if (DAT_0020fdac == 0) {
          away_action_start_x = (short)frame.click->x;
          away_action_start_y = (undefined2)frame.click->y;
          g_away_has_lead = 0;
          g_away_flag_84 = 1;
          g_away_click_lock = 0;
        }
        else {
          object_queue_op(g_vmstate->selected,2);
          g_vmstate->selectedId = g_away_cur_object;
          g_vmstate->selected = (Object *)object_find(g_away_cur_object);
          frame.action_result = object_perform_action(frame.picked,0,g_away_cur_object,*DAT_0020fdac,frame.click->x,frame.click->y);
          if (DAT_0020fdac != 0) {
            if (*DAT_0020fdac == 0x7001 && (frame.action_result & 0x8000) == 0) {
              frame.action_result = frame.action_result | 0x100000;
              if (g_away_flag_8c == 0) {
                g_away_flag_8c = (undefined4)(sound_load_sample("tricordr.rac",0,0));
              }
              if (!sound_is_playing(g_away_flag_8c)) {
                sounds_play_sample(g_away_flag_8c,adminmnu_get_dat_102ac4());
              }
            }
            else {
              frame.action_result |= 2;
            }
          }
          else {
            frame.action_result &= 0xfffffffd;
          }
          awayteam_say_fail_line(frame.action_result,0);
        }
        break;
      case '\x02':
        if (DAT_0020fdac != 0) {
          frame.menu_tool_id = *DAT_0020fdac;
        }
        else {
          frame.menu_tool_id = -1;
        }
        frame.switch_target_id = frame.menu_tool_id;
        object_queue_op(g_vmstate->selected,2);
        g_vmstate->selectedId = g_away_cur_object;
        g_vmstate->selected = (Object *)object_find(g_away_cur_object);
        frame.action_result = object_perform_action(g_vmstate->teamLead,5,g_away_cur_object,frame.switch_target_id,frame.click->x,frame.click->y);
        if (frame.action_result != 0) {
          awayteam_say_fail_line(frame.action_result,5);
        }
        break;
      }
    }
    else {
      if (awayteam_action_mode == (unsigned char)1 && !g_vmstate->field_0x5c &&
          (*(unsigned int *)&g_vmstate->selected->flags & 0x20)) {
        object_queue_op(g_vmstate->selected,2);
        g_vmstate->selectedId = g_away_cur_object;
        g_vmstate->selected = (Object *)object_find(g_away_cur_object);
        frame.action_result = object_perform_action(frame.picked,4,g_away_cur_object,0xffffffff,frame.click->x,frame.click->y);
        if (frame.action_result != 0) {
          awayteam_say_fail_line(frame.action_result,4);
        }
      }
    }
    frame.result = 0xfffffffe;
  }
finish_action:
  return frame.result;
}
#undef DAT_0020fdac

extern undefined4 _DAT_0020fcf0;
extern undefined4 _DAT_0020fcf4;
/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x38913, 121 bytes. */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */
void awayteam_38913(char param_1)

{
  if (!!(param_1)) {
    _DAT_0020fcf0 = resmgr_entry_ptr(g_away_resource,0xf);
    *(byte *)(g_away_button_x + 0x15) &= 0xef;
  }
  else {
    if (g_away_action_mode == '\x01') {
      g_away_action_mode = '\0';
    }
    _DAT_0020fcf0 = resmgr_entry_ptr(g_away_resource,0x15);
    _DAT_0020fcf4 = _DAT_0020fcf0;
    *(ushort *)(g_away_button_x + 0x14) |= 0x1004;
  }
  return;
}

undefined4 awayteam_3898c(int param_1)

{
  
  g_away_cycle_index = (g_away_cycle_index + 1) % 3;
  awayteam_329bc((*(int *)(param_1 + 0x1e) >> 0x10) + 8,(*(int *)(param_1 + 0x20) >> 0x10) + 10,resmgr_entry_ptr(g_away_resource,(int)(short)(g_away_cycle_index + 3))) ;
  return 0xffffffff;
}

undefined4 awayteam_38a00(undefined4 param_1,undefined4 param_2,int param_3)

{
  undefined4 *puVar2;
  undefined4 *puVar1;
  int local_18;
  int local_14;
  
  local_14 = param_3;
  if (g_away_conversation_active != 0) {
    if (param_3 != 0) {
      g_away_menu_row = (*(int *)(local_14 + 0xc) + -0x19e) / 0xe;
    }
    if (0xf < g_away_menu_row) {
      g_away_menu_row = 0xf;
    }
    *(short *)(g_away_conversation_active + 0x18) = g_away_menu_row * 0xe + 2;
    *(undefined2 *)(g_away_conversation_active + 0x1a) = 2;
    *(short *)(g_away_conversation_active + 0x1c) = (g_away_menu_row + 1) * 0xe + 3;
    *(undefined2 *)(g_away_conversation_active + 0x1e) = 0x15;
    puVar2 = (undefined4 *)(g_away_conversation_active + 0x24);
    puVar1 = (undefined4 *)(g_away_conversation_active + 0x1c);
    *(undefined4 *)(g_away_conversation_active + 0x20) = *(undefined4 *)(g_away_conversation_active + 0x18);
    *puVar2 = *puVar1;
    *(byte *)(g_away_conversation_active + 0x14) |= 0x1c;
    if (param_3 != 0) {
      if (g_away_menu_row < 4) {
        *(undefined4 *)&g_vmstate->field_0x18 = 0;
      }
      else if (g_away_menu_row < 8) {
        *(undefined4 *)&g_vmstate->field_0x18 = 1;
        g_away_mission_active = (undefined4)("Phaser on low setting");
      }
      else if (g_away_menu_row < 0xc) {
        *(undefined4 *)&g_vmstate->field_0x18 = 2;
        g_away_mission_active = (undefined4)("Phaser on medium setting");
      }
      else {
        *(undefined4 *)&g_vmstate->field_0x18 = 3;
        g_away_mission_active = (undefined4)("Phaser on high setting");
      }
      *(byte *)(g_away_button_hilite + 0x14) |= 4;
    }
  }
  return 0xffffffff;
}

uint awayteam_38b54(undefined4 param_1,undefined4 param_2,undefined4 param_3)

{
  uint local_18;
  
  if (DAT_0020fdac != 0) {
    newwins_20d30(*(undefined4 *)(DAT_0020fdac + 8));
    awaycurs_install_cursor(0,0xffffffff);
    DAT_0020fdac = 0;
  }
  local_18 = adminmnu_title(1);
  if (local_18 == 0xff) {
    if (!(g_audio_enabled)) {
      if (!!(g_title_flag_b)) {
        g_title_flag_b = '\0';
      }
      if (!!(g_title_flag_a)) {
        g_title_flag_a = '\0';
      }
    }
  }
  else if ((local_18 & 0xff00) == 0) {
    local_18 = 0xfffffffe;
  }
  return local_18;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x38bf8, 358 bytes. */
undefined4 awayteam_38bf8(void)

{
  Object *this_00;
  Menu *self;
  int iVar3;
  void *pvVar2;
  int local_34;
  int local_30;
  int local_2c;
  int local_28;
  int local_24;
  int *local_20;
  int local_1c;
  undefined4 local_18;
  int local_14;
  
  if (!(g_away_dialog_arg)) {
    local_18 = 0xffffffff;
  }
  else {
    if (g_away_flag_88 == 0) {
      g_away_flag_88 = (undefined4)(sound_load_sample("combadge.rac",0,0));
    }
    sounds_play_sample(g_away_flag_88,adminmnu_get_dat_102ac4());
    pvVar2 = util_alloc_zeroed(0x14c,"..\\objects\\awayteam.cpp",0x553);
    if (pvVar2 != (void *)0x0) {
      local_20 = newwins_1ffb2(pvVar2,0x140,200,"Do you wish to contact the ship?",&PTR_DAT_00159780, 0x7002,0);
    }
    else {
      local_20 = (int *)0x0;
    }
    iVar3 = newwins_run_window_events(local_20,1);
    if (local_20 != (int *)0x0) {
      self = (Menu *)newwins_20655(local_20,0);
      util_free(self);
    }
    if (iVar3 == 0) {
      this_00 = (Object *)object_find(0x7002);
      g_vmstate->selectedId = g_away_cur_object;
      g_vmstate->selected = (Object *)object_find(g_away_cur_object);
      object_perform_action(this_00,0,g_away_cur_object,0xffffffff,0xffffffff,0xffffffff);
      local_18 = 0;
    }
    else {
      local_18 = 0xfffffffe;
    }
  }
  return local_18;
}

undefined4 awayteam_38d5e(undefined4 param_1,undefined4 param_2,undefined4 param_3)

{
  undefined4 local_1c;
  int local_18;
  int local_14;
  
  for (local_14 = 0; local_14 < 4; local_14 = local_14 + 1) {
    if ((*(undefined4 *)((char *)&g_away_cur_object + 1)) >> 0x18 == local_14) {
      local_1c = *(undefined4 *)(&g_away_hud_button_c + local_14 * 0xc);
    }
    else {
      local_1c = *(undefined4 *)(&g_away_hud_button_b + local_14 * 0xc);
    }
    awayteam_32b99(*(int *)((&g_away_hud_button_a)[local_14 * 3] + 0x1e) >> 0x10, *(int *)((&g_away_hud_button_a)[local_14 * 3] + 0x20) >> 0x10,local_1c);
    awayteam_update_span_bounds (*(int *)((&g_away_hud_button_a)[local_14 * 3] + 0x1e) >> 0x10, *(int *)((&g_away_hud_button_a)[local_14 * 3] + 0x20) >> 0x10, *(int *)((&g_away_hud_button_a)[local_14 * 3] + 0x22) >> 0x10, *(int *)((&g_away_hud_button_a)[local_14 * 3] + 0x24) >> 0x10);
  }
  return 0xffffffff;
}

undefined4 awayteam_38e38(undefined4 param_1,int param_2,int param_3)

{
  
  if (param_3 != 0) {
    (*(undefined1 *)((char *)&g_away_cur_object + 4)) = *(undefined1 *)(param_2 + 0xc);
  }
  if ((g_away_action_mode == '\x01') && (!!(g_vmstate->field_0x5c))) {
    (*(undefined1 *)((char *)&g_away_cur_object + 4)) = 3;
  }
  awayteam_38d5e(0,0,0);
  if ((g_away_action_mode != '\x03') && (DAT_0020fdac != 0)) {
    newwins_20d30(*(undefined4 *)(DAT_0020fdac + 8));
    awaycurs_install_cursor(0,0xffffffff);
    DAT_0020fdac = 0;
  }
  do {
  } while (0 < awaycurs_cursor_stack(0));
  awaycurs_select_cursor((*(undefined4 *)((char *)&g_away_cur_object + 1)) >> 0x18,0);
  return 0xfffffffe;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x38f7b, 66 bytes. */
undefined4 awayteam_38f7b(undefined4 param_1,int param_2)

{
  if (*(int *)(param_2 + 0xc) == 0) {
    awaycurs_cursor_stack(1);
  }
  else {
    awaycurs_cursor_stack(0);
  }
  return 0xffffffff;
}

uint awayteam_38fbd(undefined4 param_1,char *param_2,uint *param_3)

{
  undefined1 local_5c [12];
  undefined4 local_50;
  undefined4 local_4c;
  uint local_2c;
  undefined1 local_28;
  undefined1 local_24;
  uint *local_20;
  uint local_1c;
  uint local_18;
  
  local_18 = 0xfffffffe;
  if ((*(unsigned *)(g_away_dialog_open + 0x15) & 8) != 0) {
    return 0xfffffffe;
  }
  if (*param_2 == '\x05') {
    local_20 = param_3;
    local_1c = *param_3;
    if ((*(int *)(&g_ctype_flags_biased + (byte)((signed char)local_1c + 1)) >> 0x18 & 0xe0U) != 0) {
      local_1c = toupper(local_1c);
    }
  }
  else if (*param_2 == '\v') {
    local_24 = g_away_action_mode;
    local_28 = g_away_action_mode;
    switch(g_away_action_mode) {
    case '\0':
      local_1c = 0x55;
      break;
    case '\x03':
      if (!(g_vmstate->field_0x5c)) {
        local_1c = 0x57;
      }
      else {
        local_1c = 0x54;
      }
      break;
    case '\x01':
      local_1c = 0x54;
      break;
    case '\x02':
      local_1c = 0x4c;
      break;
    }
  }
  local_2c = local_1c;
  if (local_1c < 0x4c) {
    if (local_1c < 0x1b) {
      if (local_1c == 8) {
        converse_replay_last_voices();
        return local_18;
      }
    }
    else {
      if (local_1c <= 0x1b) {
        return awayteam_38b54(0,0,0);
      }
      if (local_1c == 0x20) {
        awayteam_current_person_set(1);
        return local_18;
      }
    }
  }
  else if (local_1c <= 0x4c) {
    (*(undefined4 *)((char *)&g_away_cur_object + 1)) = (*(undefined4 *)((char *)&g_away_cur_object + 1)) & 0xffffff;
  }
  else if (local_1c < 0x55) {
    if (local_1c == 0x54) {
      (*(undefined1 *)((char *)&g_away_cur_object + 4)) = 2;
    }
  }
  else if (local_1c <= 0x55) {
    (*(undefined1 *)((char *)&g_away_cur_object + 4)) = 3;
    if (DAT_0020fdac != 0) {
      newwins_20d30(*(undefined4 *)(DAT_0020fdac + 8));
      awaycurs_install_cursor(0,0xffffffff);
      DAT_0020fdac = 0;
    }
  }
  else if ((local_1c == 0x57) && (!(g_vmstate->field_0x5c))) {
    (*(undefined1 *)((char *)&g_away_cur_object + 4)) = 1;
  }
  awayteam_38d5e(0,0,0);
  if ((g_away_action_mode != '\x03') && (DAT_0020fdac != 0)) {
    newwins_20d30(*(undefined4 *)(DAT_0020fdac + 8));
    awaycurs_install_cursor(0,0xffffffff);
    DAT_0020fdac = 0;
  }
  do {
  } while (awaycurs_cursor_stack(0) != 0);
  awaycurs_select_cursor((int)(*(undefined4 *)((char *)&g_away_cur_object + 1)) >> 0x18,0);
  local_50 = 0;
  local_4c = 0;
  awayteam_37b64(param_1,(undefined4)(param_2),(Object *)(local_5c));
  return local_18;
}

#define DAT_0020fdac (*(int **)&DAT_0020fdac)
/** @brief (not yet identified)
 *  @note DOS VA 0x3928c, 834 bytes. */
undefined4 awayteam_3928c(undefined4 param_1,byte *param_2,int param_3)

{
  int local_30;
  int local_2c;
  Object *local_28;
  int local_24;
  undefined4 local_20;
  byte local_1c;
  undefined4 local_18;
  int local_14;
  
  local_14 = param_3;
  g_away_pending_conv = 0xffffffff;
  g_away_flag_84 = 0;
  g_away_has_lead = 0;
  if (((g_vmstate->selected != (Object *)0x0) && (*(signed char *)((char *)g_vmstate->selected->phaser + 7) > *(signed char *)((char *)g_vmstate->selected->phaser + 9)))) {
    local_1c = *param_2;
    if (2 < local_1c) {
      if (local_1c < 4) {
        if (*(int *)(param_2 + 0xc) < g_away_item_count) {
          local_20 = *(undefined4 *)(g_away_item_table + (g_away_item_base + *(int *)(param_2 + 0xc)) * 0xc + 8) ;
          if ((sttng_142c8(local_20) & 1) == 0) {
            newwins_20d30(local_20);
            awaycurs_install_cursor(0,0xffffffff);
            DAT_0020fdac = (undefined4)((undefined4 *)0x0);
          }
          else if (((DAT_0020fdac == 0) && (!(g_away_action_mode))) && (*(int *)((g_away_item_base + *(int *)(param_2 + 0xc)) * 0xc + g_away_item_table) == 0x7001 )) {
            tricord_4158d(g_vmstate->world,0x8000);
          }
          else if (((((DAT_0020fdac != 0) && (g_away_action_mode == '\x03'))) || (!(g_away_action_mode)))) {
            awayteam_handle_action_event(0,(char *)(0),(Object *)(object_find(*(undefined4 *) (g_away_item_table + (g_away_item_base + *(int *)(param_2 + 0xc)) * 0xc))));
          }
          else {
            for (local_24 = g_away_item_base; (local_24 < g_away_item_count && (local_24 < g_away_item_base + 5)) ; local_24 = local_24 + 1) {
              if ((sttng_142c8(*(undefined4 *)(local_24 * 0xc + g_away_item_table + 8)) & 1) == 0) {
                newwins_20d30(*(undefined4 *)(local_24 * 0xc + g_away_item_table + 8));
              }
            }
            sprite_24090(local_20);
            newwins_run_window_events(&g_main_window,7);
            DAT_0020fdac = (int *)((undefined4)((undefined4 *) (g_away_item_table + (g_away_item_base + *(int *)(param_2 + 0xc)) * 0xc)));
            awaycurs_install_cursor(DAT_0020fdac[2],*DAT_0020fdac);
            g_away_action_mode = '\x03';
            awayteam_38d5e(0,0,0);
            g_vmstate->teamLead = (Object *)object_find(*DAT_0020fdac);
          }
          *(byte *)((&g_away_hud_enabled)[*(int *)(param_2 + 0xc)] + 0x14) =
               *(byte *)((&g_away_hud_enabled)[*(int *)(param_2 + 0xc)] + 0x14) | 4;
        }
      }
      else if (((local_1c == (byte)4) && (*(int *)(param_2 + 0xc) < g_away_item_count)) && ((sttng_142c8(*(undefined4 *) (g_away_item_table + (g_away_item_base + *(int *)(param_2 + 0xc)) * 0xc + 8)) & 1) == 0)) {
        local_28 = (Object *) object_find(*(undefined4 *) ((g_away_item_base + *(int *)(param_2 + 0xc)) * 0xc + g_away_item_table));
        g_vmstate->selectedId = g_away_cur_object;
        g_vmstate->selected = (Object *)object_find(g_away_cur_object);
        Object::object_perform_action (local_28,0,g_away_cur_object,0xffffffff,*(undefined4 *)(local_14 + 0xc), *(undefined4 *)(local_14 + 0x10));
      }
    }
    local_18 = 0xfffffffe;
  }
  else {
    local_18 = 0xffffffff;
  }
  return local_18;
}
#undef DAT_0020fdac

/** @brief (not yet identified)
 *  @note DOS VA 0x395ce, 69 bytes. */
undefined4 awayteam_395ce(void)

{
  
  if (0 < g_away_item_base) {
    sounds_play_sample(g_space_env_c,adminmnu_get_dat_102ac4());
    g_away_item_base = g_away_item_base + -1;
    awayteam_3924c();
  }
  return 0xfffffffe;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3965f, 528 bytes. */
undefined4 awayteam_3965f(int param_1,int param_2)

{
  int local_18;
  int iVar2;
  
  for (local_18 = 0; local_18 < g_away_item_count; local_18 = local_18 + 1) {
    iVar2 = *(int *)(local_18 * 0xc + g_away_item_table + 8);
    if ((local_18 < g_away_item_base) || (g_away_item_base + 6 <= local_18)) {
      sprite_24090(iVar2);
    }
    else if (local_18 - g_away_item_base == *(int *)(param_2 + 0xc)) {
      awayteam_32b99(*(int *)(param_1 + 0x1e) >> 0x10,*(int *)(param_1 + 0x20) >> 0x10,resmgr_entry_ptr(g_away_resource,0xc));
      if (iVar2 != 0) {
        sprite_2421e(iVar2,((*(int *)(param_1 + 0x22) >> 0x10) - (*(int *)(param_1 + 0x1e) >> 0x10)) / 2 + (*(int *)(param_1 + 0x1e) >> 0x10), (*(int *)(param_1 + 0x24) >> 0x10) + 1,0);
        if (local_18 * 0xc + g_away_item_table != DAT_0020fdac) {
          newwins_20d30(iVar2);
        }
        adminmnu_124b8(iVar2,newwins_20d78(param_1) + -1);
      }
    }
  }
  if (g_away_item_base == 0) {
    if ((*(unsigned *)(g_away_button_c + 0x15) & 0x10) == 0) {
      awaycurs_cursor_stack(0);
    }
    *(ushort *)(g_away_button_c + 0x14) |= 0x1004;
  }
  else {
    *(byte *)(g_away_button_c + 0x15) &= 0xef;
    *(byte *)(g_away_button_c + 0x14) |= 4;
  }
  if (g_away_item_count >= g_away_item_base + 7) {
    *(byte *)(g_away_button_d + 0x15) &= 0xef;
    *(byte *)(g_away_button_d + 0x14) |= 4;
  }
  else {
    if ((*(unsigned *)(g_away_button_d + 0x15) & 0x10) == 0) {
      awaycurs_cursor_stack(0);
    }
    *(ushort *)(g_away_button_d + 0x14) |= 0x1004;
  }
  if ((local_18 == g_away_item_count) || (g_away_item_base + 5 == local_18)) {
    awayteam_32b99(*(int *)(param_1 + 0x1e) >> 0x10,*(int *)(param_1 + 0x20) >> 0x10,resmgr_entry_ptr(g_away_resource,0xc));
  }
  return 0xffffffff;
}

void awayteam_3986f(int param_1)

{
  int iVar1;
  Menu *self;
  int *local_58;
  undefined1 local_54 [12];
  undefined4 local_48;
  code *local_44;
  int *local_40;
  void *local_3c;
  void *local_38;
  void *local_34;
  void *local_30;
  undefined4 local_2c;
  int *local_28;
  int *local_24;
  Menu *local_20;
  int *local_1c;
  void *local_18;
  void *local_14;
  
  if (g_away_item_count >= g_away_item_limit) {
    local_20 = (Menu *)(util_alloc_zeroed_b((g_away_item_count + 10) * 0xc,"..\\objects\\awayteam.cpp",0x6b9));
    if (g_away_item_count != 0) {
      memcpy(local_20,g_away_item_table,g_away_item_count * 0xc);
    }
    g_away_item_limit = g_away_item_limit + 10;
    if (DAT_0020fdac != 0) {
      DAT_0020fdac = (undefined4)(&local_20->field0_0x0 + (((int)DAT_0020fdac - (int)g_away_item_table) / 0xc) * 0xc);
    }
    if (g_away_item_table != 0) {
      util_free(g_away_item_table);
    }
  }
  else {
    local_20 = (Menu *)(g_away_item_table);
  }
  if ((((uint)(param_1) == (uint)(0x7003)) && (DAT_0020fd74 != 0)) && (g_away_conversation_active == 0)) {
    local_40 = (int *)(DAT_0020fd74);
    if (DAT_0020fd74 != 0) {
      self = (Menu *)newwins_1af91(DAT_0020fd74,0);
      local_2c = util_free(self);
    }
    else {
      local_2c = 0;
    }
    local_3c = util_alloc_zeroed(0x38,"..\\objects\\awayteam.cpp",0x6cc);
    local_38 = local_3c;
    if (local_3c != (void *)0x0) {
      local_28 = newwins_1ae45(local_3c,g_away_background_window,0x19a,0x191,0x27f,0x1a4,0);
    }
    else {
      local_28 = (int *)0x0;
    }
    DAT_0020fd74 = (undefined4)(local_28);
    local_54[0] = 6;
    local_48 = 0;
    local_44 = (code *)(awayteam_38f7b);
    newwins_add_item(local_28,local_54);
    local_54[0] = 7;
    local_48 = 1;
    local_44 = (code *)(awayteam_38f7b);
    newwins_add_item(DAT_0020fd74,local_54);
    local_54[0] = 3;
    local_48 = 0;
    local_44 = (code *)(awayteam_38a00);
    newwins_add_item(DAT_0020fd74,local_54);
    local_54[0] = 1;
    local_48 = 0;
    local_44 = (code *)(awayteam_38a00);
    newwins_add_item(DAT_0020fd74,local_54);
    local_34 = util_alloc_zeroed(0x38,"..\\objects\\awayteam.cpp",0x6d5);
    local_30 = local_34;
    if (local_34 != (void *)0x0) {
      local_24 = newwins_1ae45(local_34,DAT_0020fd74,2,2,0x12,0x15,1);
    }
    else {
      local_24 = (int *)0x0;
    }
    g_away_conversation_active = (undefined4)(local_24);
    *(byte *)(local_24 + 5) |= 0x10;
    local_54[0] = 8;
    local_48 = 0;
    local_44 = (code *)(awayteam_3898c);
    newwins_add_item(g_away_conversation_active,local_54);
  }
  *(int *)(&local_20->field0_0x0 + g_away_item_count * 0xc) = param_1;
  *(undefined4 *)(&local_20->field_0x4 + g_away_item_count * 0xc) = 0;
  local_18 = util_alloc_zeroed(0xb8,"..\\objects\\awayteam.cpp",0x6dd);
  local_14 = local_18;
  if (local_18 != (void *)0x0) {
    local_58 = sprite_23ce6(local_14,newwins_1cb23(param_1),0);
  }
  else {
    local_58 = (int *)0x0;
  }
  local_1c = local_58;
  *(int **)((int)&local_20->field5_0x6 + g_away_item_count * 0xc + 2) = local_58;
  sprite_24090(local_58);
  iVar1 = g_away_item_count;
  g_away_item_count = g_away_item_count + 1;
  g_away_item_base = iVar1 + -5;
  if (g_away_item_base < 0) {
    g_away_item_base = 0;
  }
  g_away_item_table = (undefined4)(local_20);
  awayteam_3924c();
  return;
}

void awayteam_39bb1(int param_1)

{
  if (g_cursor_locked == param_1) {
    g_cursor_locked = -1;
    awaycurs_select_cursor((*(undefined4 *)((char *)&g_away_cur_object + 1)) >> 0x18,0);
  }
  return;
}

#define DAT_0020fd74 (*(int **)&DAT_0020fd74)
#ifndef HAVE_NEW_newwins_1ae45_38
#define HAVE_NEW_newwins_1ae45_38 1
struct NEW_newwins_1ae45_38 { char pad[56]; NEW_newwins_1ae45_38(...); };
#endif
void awayteam_39be9(int param_1)

{
  int iVar3;
  undefined4 *puVar4;
  undefined4 *puVar5;
  int local_14;
  
  local_14 = 0;
  do {
    if (g_away_item_count <= local_14) {
awayteam_label_39dc2:
      if ((g_away_item_count < g_away_item_base + 6)) {
        g_away_item_base = g_away_item_count + -6;
        if (((int)g_away_item_base < 0)) {
          g_away_item_base = 0;
              }
      }
      awayteam_3924c();
      awayteam_39bb1(param_1);
      return;
    }
    if (*(int *)(local_14 * 0xc + g_away_item_table) == param_1) {
      iVar3 = *(int *)(local_14 * 0xc + g_away_item_table + 8);
      if (iVar3 != 0) {
        util_free((Menu *)sprite_destroy(iVar3,0));
      }
      puVar4 = (undefined4 *)(g_away_item_table + (g_away_item_count + -1) * 0xc);
      puVar5 = (undefined4 *)(local_14 * 0xc + g_away_item_table);
      *puVar5 = *puVar4;
      puVar5[1] = puVar4[1];
      puVar5[2] = puVar4[2];
      g_away_item_count = g_away_item_count + -1;
      if (local_14 * 0xc + g_away_item_table == DAT_0020fdac) {
        DAT_0020fdac = 0;
      }
      else if (g_away_item_count * 0xc + g_away_item_table == DAT_0020fdac) {
        DAT_0020fdac = g_away_item_table + local_14 * 0xc;
      }
      if (param_1 == 0x7003) {
        if (DAT_0020fd74 != 0) {
          util_free((Menu *)newwins_1af91(DAT_0020fd74,0));
        }
        DAT_0020fd74 = (int *)((undefined4)new("..\\objects\\awayteam.cpp",0x70f) NEW_newwins_1ae45_38(g_away_background_window,0x19a,0x191,0x27f,0x1a4,0));
        g_away_conversation_active = 0;
        newwins_run_window_events(DAT_0020fd74,3);
        awayteam_32b99((*(int *)((char *)DAT_0020fd74 + 0x16) >> 0x10) + 1,DAT_0020fd74[6] >> 0x10,resmgr_entry_ptr(g_away_resource,0x16)) ;
      }
      goto awayteam_label_39dc2;
    }
    local_14 = local_14 + 1;
  } while( true );
}
#undef DAT_0020fd74

#define DAT_0020fd30 (*(int **)&DAT_0020fd30)
#define DAT_0020fd74 (*(int **)&DAT_0020fd74)
/** The away-team panel builder's window allocations, event record, and construction results. */
struct AwayPanelBuild {
  int *status_line;
  int *inventory_scroll;
  int *inventory_scroll_candidate;
  int *inventory_scroll_storage;
  int *lower_right_panel;
  int *right_control;
  int *left_control;
  int *lower_left_hotspot;
  WinHandler handler;
  int reserved_after_handler;
  unsigned index;
  int *background_candidate;
  int *current_window;
  int *left_button_candidate;
  int *left_button_storage;
  int *small_panel_candidate;
  int *background_storage;
  int *first_cursor_button_candidate;
  int *first_cursor_button_storage;
  int *third_cursor_button_candidate;
  int *third_cursor_button_storage;
  int *fourth_cursor_button_candidate;
  int *fourth_cursor_button_storage;
  int *small_panel_storage;
  int *second_cursor_button_storage;
  int *object_panel_candidate;
  int *object_panel_storage;
  int *first_crew_candidate;
  int *first_crew_storage;
  int *second_crew_candidate;
  int *second_crew_storage;
  int *third_crew_candidate;
  int *third_crew_storage;
  int *fourth_crew_candidate;
  int *fourth_crew_storage;
  int *fifth_crew_candidate;
  int *fifth_crew_storage;
  int *sixth_crew_candidate;
  int *sixth_crew_storage;
  int *lower_left_hotspot_candidate;
  int *lower_left_hotspot_storage;
  int *left_control_candidate;
  int *left_control_storage;
  int *right_control_candidate;
  int *right_control_storage;
  int *lower_right_panel_candidate;
  int *lower_right_panel_storage;
  int *status_line_candidate;
  int *status_line_storage;
  int *second_cursor_button_candidate;
  int *background;
  int *left_button;
  int *small_panel;
  int *first_cursor_button;
  int *third_cursor_button;
  int *fourth_cursor_button;
  int *second_cursor_button;
  int *object_panel;
  int *first_crew;
  int *second_crew;
  int *third_crew;
  int *fourth_crew;
  int *fifth_crew;
  int *sixth_crew;
};

/** The screen rectangle kept by each away-team window. */
struct AwayWindowBounds {
  short left;
  short top;
  short right;
  short bottom;
};

/** @brief Creates away-team HUD windows and registers their input handlers. */
void awayteam_create_hud_windows(undefined4 root_window)
{
  void *util_alloc_zeroed(size_t bytes, undefined4 file, undefined4 line);
  int *newwins_1ae45(int *window, int parent, undefined4 left, undefined4 top,
                     undefined4 right, undefined4 bottom, int flags);
  int *newwins_1c959(int *button, undefined4 parent, undefined4 left, undefined4 top,
                     undefined4 right, undefined4 bottom, int up, int down, int off, undefined4 callback);
  undefined4 newwins_add_item(int window, byte *handler);
  int resmgr_entry_ptr(int resource, undefined4 entry);

  AwayPanelBuild layout;  // Preserves the DOS constructor temporaries and window results.

  layout.handler.event = 2;
  layout.handler.arg = 0x0;
  layout.handler.callback = (void *)awayteam_37b64;
  newwins_add_item(root_window, (byte *)&layout.handler);
  layout.handler.event = 4;
  layout.handler.arg = 0x0;
  layout.handler.callback = (void *)awayteam_handle_action_event;
  newwins_add_item(root_window, (byte *)&layout.handler);
  layout.handler.event = 3;
  layout.handler.arg = 0x0;
  layout.handler.callback = (void *)awayteam_handle_action_event;
  newwins_add_item(root_window, (byte *)&layout.handler);
  layout.handler.event = 0xb;
  layout.handler.arg = 0xff;
  layout.handler.callback = (void *)awayteam_38fbd;
  newwins_add_item(root_window, (byte *)&layout.handler);
  layout.handler.event = 5;
  layout.handler.arg = 0x0;
  layout.handler.callback = (void *)awayteam_38fbd;
  newwins_add_item(root_window, (byte *)&layout.handler);
  layout.handler.event = 1;
  layout.handler.arg = 0x0;
  layout.handler.callback = (void *)awayteam_37dc9;
  newwins_add_item(root_window, (byte *)&layout.handler);
  layout.background_storage = (int *)util_alloc_zeroed(0x38, (undefined4)"..\\objects\\awayteam.cpp", 0x734);
  layout.background_candidate = layout.background_storage;
  if (layout.background_candidate != 0) {
    layout.background = newwins_1ae45(layout.background_storage, root_window,0,400,0x27f,0x1df,0);
  }
  else {
    layout.background = layout.background_candidate;
  }
  DAT_0020fd30 = (int *)((undefined4)(layout.background));
  awayteam_32b99(*(int *)((char *)DAT_0020fd30 + 0x16) >> 0x10,DAT_0020fd30[6] >> 0x10,resmgr_entry_ptr(g_away_resource,0));
  layout.left_button_storage = (int *)util_alloc_zeroed(0x4c, (undefined4)"..\\objects\\awayteam.cpp", 0x738);
  layout.left_button_candidate = layout.left_button_storage;
  if (layout.left_button_candidate != 0) {
    layout.left_button = newwins_1c959(layout.left_button_storage, root_window,0,0x1a5,0x2d,0x1df,resmgr_entry_ptr(g_away_resource,1),resmgr_entry_ptr(g_away_resource,2),resmgr_entry_ptr(g_away_resource,1), (undefined4)awayteam_38b54);
  }
  else {
    layout.left_button = layout.left_button_candidate;
  }
  layout.current_window = layout.left_button;
  layout.small_panel_storage = (int *)util_alloc_zeroed(0x38, (undefined4)"..\\objects\\awayteam.cpp", 0x73f);
  layout.small_panel_candidate = layout.small_panel_storage;
  if (layout.small_panel_candidate != 0) {
    layout.small_panel = newwins_1ae45(layout.small_panel_storage, root_window,0x32,0x1aa,0x62,0x1dd,0);
  }
  else {
    layout.small_panel = layout.small_panel_candidate;
  }
  g_away_small_panel = (undefined4)(layout.small_panel);
  *(AwayWindowBounds *)(g_away_small_panel + 0x20) = *(AwayWindowBounds *)(g_away_small_panel + 0x18);
  layout.handler.event = 3;
  layout.handler.arg = 0x0;
  layout.handler.callback = (void *)awayteam_388ec;
  newwins_add_item(g_away_small_panel, (byte *)&layout.handler);
  layout.first_cursor_button_storage = (int *)util_alloc_zeroed(0x38, (undefined4)"..\\objects\\awayteam.cpp", 0x745);
  layout.first_cursor_button_candidate = layout.first_cursor_button_storage;
  if (layout.first_cursor_button_candidate != 0) {
    layout.first_cursor_button = newwins_1ae45(layout.first_cursor_button_storage, root_window,0x6c,0x1a8,0x93,0x1c2,0);
  }
  else {
    layout.first_cursor_button = layout.first_cursor_button_candidate;
  }
  g_away_hud_button_a = (undefined4)(layout.first_cursor_button);
  *(int *)&g_away_hud_button_b = resmgr_entry_ptr(g_away_resource,0xd);
  *(int *)&g_away_hud_button_c = resmgr_entry_ptr(g_away_resource,0xe);
  layout.handler.event = 3;
  layout.handler.arg = 0x0;
  layout.handler.callback = (void *)awayteam_38e38;
  newwins_add_item(g_away_hud_button_a, (byte *)&layout.handler);
  layout.handler.event = 8;
  layout.handler.arg = 0x0;
  layout.handler.callback = (void *)awayteam_38d5e;
  newwins_add_item(g_away_hud_button_a, (byte *)&layout.handler);
  layout.third_cursor_button_storage = (int *)util_alloc_zeroed(0x38, (undefined4)"..\\objects\\awayteam.cpp", 0x74c);
  layout.third_cursor_button_candidate = layout.third_cursor_button_storage;
  if (layout.third_cursor_button_candidate != 0) {
    layout.third_cursor_button = newwins_1ae45(layout.third_cursor_button_storage, root_window,0x6c,0x1c3,0x93,0x1dc,0);
  }
  else {
    layout.third_cursor_button = layout.third_cursor_button_candidate;
  }
  g_away_cursor_button_3 = (undefined4)(layout.third_cursor_button);
  *(int *)&g_away_res_entry_11 = resmgr_entry_ptr(g_away_resource,0x11);
  *(int *)&g_away_res_entry_12 = resmgr_entry_ptr(g_away_resource,0x12);
  layout.handler.event = 3;
  layout.handler.arg = 0x2;
  layout.handler.callback = (void *)awayteam_38e38;
  newwins_add_item(g_away_cursor_button_3, (byte *)&layout.handler);
  layout.handler.event = 8;
  layout.handler.arg = 0x2;
  layout.handler.callback = (void *)awayteam_38d5e;
  newwins_add_item(g_away_cursor_button_3, (byte *)&layout.handler);
  layout.fourth_cursor_button_storage = (int *)util_alloc_zeroed(0x38, (undefined4)"..\\objects\\awayteam.cpp", 0x753);
  layout.fourth_cursor_button_candidate = layout.fourth_cursor_button_storage;
  if (layout.fourth_cursor_button_candidate != 0) {
    layout.fourth_cursor_button = newwins_1ae45(layout.fourth_cursor_button_storage, root_window,0x94,0x1a8,0xbc,0x1c2,0);
  }
  else {
    layout.fourth_cursor_button = layout.fourth_cursor_button_candidate;
  }
  g_away_cursor_button_4 = (undefined4)(layout.fourth_cursor_button);
  *(int *)&g_away_res_entry_13 = resmgr_entry_ptr(g_away_resource,0x13);
  *(int *)&g_away_res_entry_14 = resmgr_entry_ptr(g_away_resource,0x14);
  layout.handler.event = 3;
  layout.handler.arg = 0x3;
  layout.handler.callback = (void *)awayteam_38e38;
  newwins_add_item(g_away_cursor_button_4, (byte *)&layout.handler);
  layout.handler.event = 8;
  layout.handler.arg = 0x3;
  layout.handler.callback = (void *)awayteam_38d5e;
  newwins_add_item(g_away_cursor_button_4, (byte *)&layout.handler);
  layout.second_cursor_button_storage = (int *)util_alloc_zeroed(0x38, (undefined4)"..\\objects\\awayteam.cpp", 0x75a);
  layout.second_cursor_button_candidate = layout.second_cursor_button_storage;
  if (layout.second_cursor_button_candidate != 0) {
    layout.second_cursor_button = newwins_1ae45(layout.second_cursor_button_storage, root_window,0x94,0x1c3,0xbc,0x1dc,0);
  }
  else {
    layout.second_cursor_button = layout.second_cursor_button_candidate;
  }
  g_away_button_x = (undefined4)(layout.second_cursor_button);
  *(int *)&g_away_res_entry_0f = resmgr_entry_ptr(g_away_resource,0xf);
  *(int *)&g_away_res_entry_10 = resmgr_entry_ptr(g_away_resource,0x10);
  layout.handler.event = 3;
  layout.handler.arg = 0x1;
  layout.handler.callback = (void *)awayteam_38e38;
  newwins_add_item(g_away_button_x, (byte *)&layout.handler);
  layout.handler.event = 8;
  layout.handler.arg = 0x1;
  layout.handler.callback = (void *)awayteam_38d5e;
  newwins_add_item(g_away_button_x, (byte *)&layout.handler);
  layout.object_panel_storage = (int *)util_alloc_zeroed(0x38, (undefined4)"..\\objects\\awayteam.cpp", 0x762);
  layout.object_panel_candidate = layout.object_panel_storage;
  if (layout.object_panel_candidate != 0) {
    layout.object_panel = newwins_1ae45(layout.object_panel_storage, root_window,0xbf,0x1ab,0xe7,0x1da,0);
  }
  else {
    layout.object_panel = layout.object_panel_candidate;
  }
  layout.current_window = layout.object_panel;
  layout.handler.event = 3;
  layout.handler.arg = 0x0;
  layout.handler.callback = (void *)awayteam_38bf8;
  newwins_add_item((int)layout.current_window, (byte *)&layout.handler);
  layout.index = 0;
  layout.first_crew_storage = (int *)util_alloc_zeroed(0x38, (undefined4)"..\\objects\\awayteam.cpp", 0x767);
  layout.first_crew_candidate = layout.first_crew_storage;
  if (layout.first_crew_candidate != 0) {
    layout.first_crew = newwins_1ae45(layout.first_crew_storage, root_window,0xf2,0x1ab,0x125,0x1da,0);
  }
  else {
    layout.first_crew = layout.first_crew_candidate;
  }
  (&g_away_hud_enabled)[layout.index++] = (int)layout.first_crew;
  layout.second_crew_storage = (int *)util_alloc_zeroed(0x38, (undefined4)"..\\objects\\awayteam.cpp", 0x768);
  layout.second_crew_candidate = layout.second_crew_storage;
  if (layout.second_crew_candidate != 0) {
    layout.second_crew = newwins_1ae45(layout.second_crew_storage, root_window,0x128,0x1ab,0x15b,0x1da,0);
  }
  else {
    layout.second_crew = layout.second_crew_candidate;
  }
  (&g_away_hud_enabled)[layout.index++] = (int)layout.second_crew;
  layout.third_crew_storage = (int *)util_alloc_zeroed(0x38, (undefined4)"..\\objects\\awayteam.cpp", 0x769);
  layout.third_crew_candidate = layout.third_crew_storage;
  if (layout.third_crew_candidate != 0) {
    layout.third_crew = newwins_1ae45(layout.third_crew_storage, root_window,0x15e,0x1ab,0x191,0x1da,0);
  }
  else {
    layout.third_crew = layout.third_crew_candidate;
  }
  (&g_away_hud_enabled)[layout.index++] = (int)layout.third_crew;
  layout.fourth_crew_storage = (int *)util_alloc_zeroed(0x38, (undefined4)"..\\objects\\awayteam.cpp", 0x76a);
  layout.fourth_crew_candidate = layout.fourth_crew_storage;
  if (layout.fourth_crew_candidate != 0) {
    layout.fourth_crew = newwins_1ae45(layout.fourth_crew_storage, root_window,0x1da,0x1ab,0x20d,0x1da,0);
  }
  else {
    layout.fourth_crew = layout.fourth_crew_candidate;
  }
  (&g_away_hud_enabled)[layout.index++] = (int)layout.fourth_crew;
  layout.fifth_crew_storage = (int *)util_alloc_zeroed(0x38, (undefined4)"..\\objects\\awayteam.cpp", 0x76b);
  layout.fifth_crew_candidate = layout.fifth_crew_storage;
  if (layout.fifth_crew_candidate != 0) {
    layout.fifth_crew = newwins_1ae45(layout.fifth_crew_storage, root_window,0x210,0x1ab,0x243,0x1da,0);
  }
  else {
    layout.fifth_crew = layout.fifth_crew_candidate;
  }
  (&g_away_hud_enabled)[layout.index++] = (int)layout.fifth_crew;
  layout.sixth_crew_storage = (int *)util_alloc_zeroed(0x38, (undefined4)"..\\objects\\awayteam.cpp", 0x76c);
  layout.sixth_crew_candidate = layout.sixth_crew_storage;
  if (layout.sixth_crew_candidate != 0) {
    layout.sixth_crew = newwins_1ae45(layout.sixth_crew_storage, root_window,0x246,0x1ab,0x279,0x1da,0);
  }
  else {
    layout.sixth_crew = layout.sixth_crew_candidate;
  }
  (&g_away_hud_enabled)[layout.index++] = (int)layout.sixth_crew;
  for (layout.index = 0; layout.index < 6; layout.index++) {
    layout.handler.event = 3;
    layout.handler.arg = layout.index;
    layout.handler.callback = (void *)awayteam_3928c;
    newwins_add_item((&g_away_hud_enabled)[layout.index], (byte *)&layout.handler);
    layout.handler.event = 4;
    layout.handler.arg = layout.index;
    layout.handler.callback = (void *)awayteam_3928c;
    newwins_add_item((&g_away_hud_enabled)[layout.index], (byte *)&layout.handler);
    layout.handler.event = 8;
    layout.handler.arg = layout.index;
    layout.handler.callback = (void *)awayteam_3965f;
    newwins_add_item((&g_away_hud_enabled)[layout.index], (byte *)&layout.handler);
    layout.handler.event = 6;
    layout.handler.arg = layout.index;
    layout.handler.callback = (void *)awayteam_37a0a;
    newwins_add_item((&g_away_hud_enabled)[layout.index], (byte *)&layout.handler);
    layout.handler.event = 7;
    layout.handler.arg = 0x0;
    layout.handler.callback = 0;
    newwins_add_item((&g_away_hud_enabled)[layout.index], (byte *)&layout.handler);
  }
  layout.lower_left_hotspot_storage = (int *)util_alloc_zeroed(0x38, (undefined4)"..\\objects\\awayteam.cpp", 0x776);
  layout.lower_left_hotspot_candidate = layout.lower_left_hotspot_storage;
  if (layout.lower_left_hotspot_candidate != 0) {
    layout.lower_left_hotspot = newwins_1ae45(layout.lower_left_hotspot_storage, root_window,*(int *)((char *)DAT_0020fd30 + 0x16) >> 0x10, DAT_0020fd30[6] >> 0x10,(*(int *)(g_away_hud_enabled + 0x16) >> 0x10) - 1, g_screen_height - 1,0);
  }
  else {
    layout.lower_left_hotspot = layout.lower_left_hotspot_candidate;
  }
  layout.current_window = layout.lower_left_hotspot;
  layout.handler.event = 6;
  layout.handler.arg = 0x0;
  layout.handler.callback = (void *)awayteam_38f7b;
  newwins_add_item((int)layout.current_window, (byte *)&layout.handler);
  layout.handler.event = 7;
  layout.handler.arg = 0x1;
  layout.handler.callback = (void *)awayteam_38f7b;
  newwins_add_item((int)layout.current_window, (byte *)&layout.handler);
  layout.left_control_storage = (int *)util_alloc_zeroed(0x4c, (undefined4)"..\\objects\\awayteam.cpp", 0x77d);
  layout.left_control_candidate = layout.left_control_storage;
  if (layout.left_control_candidate != 0) {
    layout.left_control = newwins_1c959(layout.left_control_storage, root_window,0x19d,0x1ab,0x1b5,0x1db,resmgr_entry_ptr(g_away_resource,9),resmgr_entry_ptr(g_away_resource,10),resmgr_entry_ptr(g_away_resource,0xb), (undefined4)awayteam_395ce);
  }
  else {
    layout.left_control = layout.left_control_candidate;
  }
  g_away_button_c = (undefined4)(layout.left_control);
  layout.right_control_storage = (int *)util_alloc_zeroed(0x4c, (undefined4)"..\\objects\\awayteam.cpp", 0x782);
  layout.right_control_candidate = layout.right_control_storage;
  if (layout.right_control_candidate != 0) {
    layout.right_control = newwins_1c959(layout.right_control_storage, root_window,0x1b6,0x1ab,0x1ce,0x1db,resmgr_entry_ptr(g_away_resource,6),resmgr_entry_ptr(g_away_resource,7),resmgr_entry_ptr(g_away_resource,8), (undefined4)awayteam_39613);
  }
  else {
    layout.right_control = layout.right_control_candidate;
  }
  g_away_button_d = (undefined4)(layout.right_control);
  g_away_conversation_active = (undefined4)((int *)0x0);
  layout.lower_right_panel_storage = (int *)util_alloc_zeroed(0x38, (undefined4)"..\\objects\\awayteam.cpp", 0x789);
  layout.lower_right_panel_candidate = layout.lower_right_panel_storage;
  if (layout.lower_right_panel_candidate != 0) {
    layout.lower_right_panel = newwins_1ae45(layout.lower_right_panel_storage, root_window,0x19a,0x191,0x27f,0x1a4,0);
  }
  else {
    layout.lower_right_panel = layout.lower_right_panel_candidate;
  }
  DAT_0020fd74 = (int *)((undefined4)(layout.lower_right_panel));
  for (layout.index = 0; (int)layout.index < (int)g_away_item_count; layout.index++) {
    if (*(int *)((char *)g_away_item_table + layout.index * 0xc) == 0x7003) {
      layout.handler.event = 6;
      layout.handler.arg = 0x0;
      layout.handler.callback = (void *)awayteam_38f7b;
      newwins_add_item((int)DAT_0020fd74, (byte *)&layout.handler);
      layout.handler.event = 7;
      layout.handler.arg = 0x1;
      layout.handler.callback = (void *)awayteam_38f7b;
      newwins_add_item((int)DAT_0020fd74, (byte *)&layout.handler);
      layout.handler.event = 3;
      layout.handler.arg = 0x0;
      layout.handler.callback = (void *)awayteam_38a00;
      newwins_add_item((int)DAT_0020fd74, (byte *)&layout.handler);
      layout.handler.event = 1;
      layout.handler.arg = 0x0;
      layout.handler.callback = (void *)awayteam_38a00;
      newwins_add_item((int)DAT_0020fd74, (byte *)&layout.handler);
      layout.inventory_scroll_storage = (int *)util_alloc_zeroed(0x38, (undefined4)"..\\objects\\awayteam.cpp", 0x794);
      layout.inventory_scroll_candidate = layout.inventory_scroll_storage;
      if (layout.inventory_scroll_candidate != 0) {
        layout.inventory_scroll = newwins_1ae45(layout.inventory_scroll_storage, (int)DAT_0020fd74, 2, 2, 0x12, 0x15, 1);
      }
      else {
        layout.inventory_scroll = layout.inventory_scroll_candidate;
      }
      g_away_conversation_active = (undefined4)layout.inventory_scroll;
      *(byte *)(g_away_conversation_active + 0x14) |= 0x10;
      layout.handler.event = 8;
      layout.handler.arg = 0x0;
      layout.handler.callback = (void *)awayteam_3898c;
      newwins_add_item(g_away_conversation_active, (byte *)&layout.handler);
      break;
    }
  }
  if (g_away_conversation_active == 0) {
    awayteam_32b99((*(int *)((char *)DAT_0020fd74 + 0x16) >> 0x10) + 1,DAT_0020fd74[6] >> 0x10,resmgr_entry_ptr(g_away_resource,0x16)) ;
  }
  layout.status_line_storage = (int *)util_alloc_zeroed(0x38, (undefined4)"..\\objects\\awayteam.cpp", 0x79e);
  layout.status_line_candidate = layout.status_line_storage;
  if (layout.status_line_candidate != 0) {
    layout.status_line = newwins_1ae45(layout.status_line_storage, root_window,0,0x192,0x199,0x1a2,0);
  }
  else {
    layout.status_line = layout.status_line_candidate;
  }
  g_away_button_hilite = (undefined4)(layout.status_line);
  layout.handler.event = 8;
  layout.handler.arg = (long)(void *)&g_away_mission_active;
  layout.handler.callback = (void *)awayteam_38eea;
  newwins_add_item(g_away_button_hilite, (byte *)&layout.handler);

}
#undef DAT_0020fd30
#undef DAT_0020fd74

/** @brief (not yet identified)
 *  @note DOS VA 0x3b06d, 210 bytes. */
uint awayteam_3b06d(undefined4 param_1,undefined4 param_2,int *param_3)

{
  bool bVar1;
  uint local_18;
  
  awayteam_3bb87();
  awayteam_37263();
  if (g_away_flag_b0 == 0) {
    g_away_flag_b0 = 1;
    if (*param_3 != 1) {
      bVar1 = object_queue_nonempty();
      if (bVar1) {
        object_queue_op((Object *)0x0,1);
      }
      if (g_vmstate->flag0 == 0) {
        object_timer_tick();
      }
      if ((g_vmstate->flag0 == 0) && (*(int *)&g_vmstate->field_0xe4 == 0)) {
        awaycurs_idle_chatter();
      }
    }
    g_away_flag_b0 = 0;
  }
  if ((g_vmstate->world == 0) || (g_vmstate->world == 0x5f)) {
    if (g_vmstate->screen == 0xfe) {
      local_18 = g_vmstate->f_28 << 8 | 0xfe;
    }
    else {
      local_18 = 0;
    }
  }
  else {
    local_18 = 0xffffffff;
  }
  return local_18;
}

void away_ui_build(void)

{
  undefined1 local_40 [48];
  
  if (DAT_0020fd30 != 0) {
    awayteam_32b99(*(int *)(DAT_0020fd30 + 0x1e) >> 0x10,*(int *)(DAT_0020fd30 + 0x20) >> 0x10,resmgr_entry_ptr(g_away_resource,0));
    if (g_away_conversation_active != 0) {
      *(byte *)(g_away_conversation_active + 0x14) |= 0x14;
    }
    else {
      awayteam_32b99((*(int *)(DAT_0020fd74 + 0x1e) >> 0x10) + 1,*(int *)(DAT_0020fd74 + 0x20) >> 0x10 ,resmgr_entry_ptr(g_away_resource,0x16));
    }
    awayteam_update_span_bounds(0,0,g_screen_width + -1,g_screen_height + -1);
    awayteam_3924c();
    awayteam_38d5e(0,0,0);
    if (g_vmstate->selectedId != 0xffffffff) {
      awayteam_current_person_set(0);
    }
    *(byte *)(DAT_0020fd30 + 0x14) |= 4;
    g_vmstate->teamLead = (Object *)0x0;
    if ((g_away_action_mode == '\x01') && (!!(g_vmstate->field_0x5c))) {
      g_away_action_mode = '\x03';
      awayteam_38e38(0,0,0);
    }
    awayteam_3b38c(*(int *)&g_vmstate->field_0x5b >> 0x18,*(int *)&g_vmstate->field_0x5a >> 0x18);
    mouse_poll(local_40);
    awayteam_37b64(DAT_0020fd30,0,(Object *)(local_40));
  }
  if ((g_away_flag_d0 == 0) && (g_WinSCREEN_20fc58 != 0)) {
    g_away_flag_d0 = (undefined4)(mono_menu_add("Debug",0,(MENU *)0x0));
    g_away_polys_label = (undefined4)(mono_menu_add("Toggle Polys   OFF",awayteam_toggle_polys_on,g_away_flag_d0));
    g_away_objs_label = (undefined4)(mono_menu_add("Toggle Objs    OFF",awayteam_toggle_objs_on,g_away_flag_d0));
    g_away_bitmaps_label = (undefined4)(mono_menu_add("Toggle Bitmaps OFF",awayteam_toggle_bitmaps_on,g_away_flag_d0));
    win_2f03c();
  }
  newwins_run_window_events(&g_main_window,3);
  awayteam_update_span_bounds(0,0,g_screen_width + -1,g_screen_height + -1);
  if (g_away_polys_on != 0) {
    awayteam_3c7ff();
  }
  if (g_away_objs_on != 0) {
    awayteam_3c99a();
  }
  if (g_away_bitmaps_on != 0) {
    awayteam_3cad9();
  }
  do {
  } while (0 < awaycurs_cursor_stack(0));
  return;
}

/** Select the ambient track and loop point for the current away mission room. */
void awayteam_load_room_ambience(void)
{
  unsigned int room = g_vmstate->screen;
  g_title_flag_b = 1;
  switch (g_vmstate->world) {
  case 2:
    switch (room) {
    case 1:
    case 2:
      sounds_load_ambient_track("adamb01.rac", 1, 0xab40, 0x1fff);
      return;
    case 3:
      sounds_load_ambient_track("adamb03.rac", 1, 0xae80, 0x1999);
      return;
    case 4:
    case 5:
    case 6:
    case 7:
      sounds_load_ambient_track("adamb04.rac", 1, 0xcbc0, 0x1fff);
      return;
    case 8:
    case 9:
    case 10:
    case 12:
      sounds_load_ambient_track("adamb08.rac", 1, 0xa1c0, 0x1999);
      return;
    case 11:
      sounds_load_ambient_track("adamb11.rac", 1, 0xab40, 0x1999);
      return;
    default:
      sounds_load_ambient_track("adamb11.rac", 1, 0xab40, 0x1999);
      return;
    }
    break;
  case 3:
    switch (room) {
    case 1:
    case 2:
    case 5:
    case 9:
      sounds_load_ambient_track("zoobirds.rac", 1, 0x1b1ee, 0x3000);
      return;
    case 3:
    case 10:
      sounds_load_ambient_track("zootree.rac", 1, 0x548e, 0x3000);
      return;
    case 4:
      sounds_load_ambient_track("zoolab.rac", 1, 0x5b9c, 0x3000);
      return;
    case 6:
      sounds_load_ambient_track("zoodesrt.rac", 1, 0x8b82, 0x3000);
      return;
    case 7:
      sounds_load_ambient_track("zooswamp.rac", 1, 0x5c08, 0x3000);
      return;
    case 8:
      sounds_load_ambient_track("zoosulfr.rac", 1, 0x419c, 0x3000);
      return;
    case 16:
      sounds_load_ambient_track("powersta.rac", 1, 0xad80, 0x3000);
      return;
    default:
      sounds_load_ambient_track("zoobirds.rac", 1, 0x1b1ee, 0x3000);
      return;
    }
    break;
  case 4:
    switch (room) {
    case 2:
    case 3:
    case 4:
      sounds_load_ambient_track("lbbigfar.rac", 1, 0x3160, 0x3fff);
      return;
    case 6: {
      Object *probe = (Object *)object_find(0x40603);
      int probe_active;  /**< Selects the activated probe-room ambience. */
      if ((unsigned int)probe->flags & 0x20) {
        probe_active = 1;
      }
      else {
        probe_active = 0;
      }
      if (probe_active) {
        sounds_load_ambient_track("probroom.rac", 1, 0x5a00, 0x3fff);
      }
      else {
        sounds_load_ambient_track("lbbignr.rac", 1, 0x4ebc, 0x3fff);
      }
      return;
    }
    case 1:
    case 5:
    case 10:
    case 11:
      sounds_load_ambient_track("lbctrfar.rac", 1, 0x4e9c, 0x3fff);
      return;
    case 8:
    case 13:
    default:
      sounds_load_ambient_track("lbctnear.rac", 1, 0x4896, 0x3fff);
      return;
    }
    break;
  case 5:
    switch (room) {
    case 1:
    case 2:
      sounds_load_ambient_track("s5amb01.rac", 1, 0xa7c0, 0x1fff);
      return;
    case 3:
      sounds_load_ambient_track("s5amb03.rac", 1, 0xeb80, 0x1fff);
      return;
    case 4:
      sounds_load_ambient_track("s5amb04.rac", 1, 0xb778, 0x1fff);
      return;
    case 5:
      sounds_load_ambient_track("s5amb05.rac", 1, 0x9a00, 0x1fff);
      return;
    case 6:
      sounds_load_ambient_track("s5amb06.rac", 1, 0xb0c0, 0x1fff);
      return;
    case 7:
      sounds_load_ambient_track("s5amb07.rac", 1, 0xb980, 0x1fff);
      return;
    case 8:
      sounds_load_ambient_track("s5amb08.rac", 1, 0x13388, 0x1fff);
      return;
    default:
      sounds_load_ambient_track("s5amb08.rac", 1, 0x13388, 0x1fff);
      return;
    }
    break;
  case 6:
    switch (room) {
    case 1:
      sounds_load_ambient_track("udamb01.rac", 1, 0x4c00, 0x2fff);
      return;
    case 2:
      sounds_load_ambient_track("udamb02.rac", 1, 0x6c32, 0x2fff);
      return;
    case 6:
      sounds_load_ambient_track("udamb06.rac", 1, 0x7a40, 0x2fff);
      return;
    case 9:
      sounds_load_ambient_track("udamb09.rac", 1, 0x62c0, 0x2fff);
      return;
    case 12:
      sounds_load_ambient_track("udamb12.rac", 1, 0x5c80, 0x2fff);
      return;
    default:
      sounds_load_ambient_track("h3amb01.rac", 1, 0x162b0, 0x2fff);
      return;
    }
    break;
  case 7:
    sounds_load_ambient_track("h3amb01.rac", 1, 0x162b0, 0x3fff);
    break;
  }
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x1327a0.
 *  @note DOS VA 0x3bb87, 108 bytes. */
void awayteam_3bb87(void)

{
  
  if (((!(g_title_flag_a)) && (!(g_title_flag_b))) && (!!(g_title_flag_c))) {
    g_title_flag_a = '\x01';
    g_title_flag_c = '\0';
  }
  else {
    if (((!sounds_22e50()) && (!!(g_ambient_audio_enabled))) && (!!(g_title_flag_a))) {
      awayteam_3bbf3();
    }
  }
  awayteam_3bc19(1);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3bc6a, 135 bytes. */
undefined4 awayteam_3bc6a(undefined4 param_1,undefined4 param_2,int *param_3)

{
  if (g_away_flag_b4 == 0) {
    g_away_flag_b4 = 1;
    if (*param_3 != 1) {
      viewscr_638c7();
      trigger_tick(1);
    }
    g_away_flag_b4 = 0;
  }
  if ((g_away_conversation_active != 0) && (g_away_deadline < g_game_clock)) {
    *(byte *)(g_away_conversation_active + 0x14) |= 4;
    g_away_deadline = g_game_clock + 0x32;
  }
  return 0xffffffff;
}

uint away_mission_loop(int param_1)

{
  int iVar4;
  Object *pOVar3;
  dword dVar2;
  WorldObj *pWVar1;
  int local_a8;
  int local_a4;
  int local_a0;
  int local_9c;
  int local_98;
  int local_94;
  int local_90;
  int local_8c;
  int local_88;
  int local_84;
  char *local_7c;
  WinHandler idle_handler = {0};
  int *local_64;
  undefined4 local_60 [4];
  int *local_50;
  int local_4c;
  int local_48;
  int local_44;
  void *local_40;
  void *local_3c;
  uint local_38;
  void *local_34;
  void *local_30;
  void *local_2c;
  void *local_28;
  int local_24;
  int local_20;
  int *local_1c;
  int *local_18;
  int local_14;
  
  local_48 = 0;
  local_40 = util_alloc_zeroed(0x38,"..\\objects\\awayteam.cpp",0x9e2);
  local_3c = local_40;
  if (local_40 != (void *)0x0) {
    local_18 = newwins_1ae45(local_40,&g_main_window,0,0,g_screen_width + -1,g_screen_height + -1,0);
  }
  else {
    local_18 = (int *)0x0;
  }
  g_away_background_window = (undefined4)(local_18);
  local_34 = util_alloc_zeroed(0x10,"..\\objects\\awayteam.cpp",0x9e6);
  local_30 = local_34;
  if (local_34 != (void *)0x0) {
    local_14 = resmgr_21aa9(local_34,"awayteam.mrg");
  }
  else {
    local_14 = 0;
  }
  g_away_resource = local_14;
  newwins_1df4a(0x4b,0x1dc,0);
  g_title_flag_a = 0;
  g_title_flag_b = 0;
  g_title_flag_c = 0;
  g_away_has_lead = 0;
  g_away_flag_84 = 0;
  (*(undefined2 *)((char *)&g_away_pending_conv + 0)) = 0xffff;
  g_away_last_target = 0xffffffff;
  awayteam_create_hud_windows(g_away_background_window);
  g_away_action_mode = '\x01';
  dVar2 = object_first_crew(g_vmstate->awayTeam);
  pWVar1 = g_vmstate;
  g_vmstate->selectedId = dVar2;
  g_away_cur_object = pWVar1->selectedId;
  g_vmstate->selected = (Object *)object_find(g_away_cur_object);
  newwins_run_window_events(&g_main_window,3);
  if (param_1 != 0) {
    g_away_menu_row = 0;
    *(undefined4 *)&g_vmstate->field_0x18 = 0;
    for (local_50 = (int *)(g_vmstate->awayTeam); local_50 != (int *)0x0; local_50 = (int *)local_50[2]) {
      if (*(int *)(*local_50 + 0xe8) != 0) {
        local_60[local_48] = *(undefined4 *)(*local_50 + 0xe8);
        local_48 = local_48 + 1;
      }
      else {
        mono_print("Object no tengo uno sprite.");
      }
    }
    energize_run_sprite_effect((int *)(local_60),local_48,0,(code *)(0),0);
    awayteam_3b3d4();
    awayteam_3bb87();
  }
  awayteam_current_person_set(0);
  idle_handler.event = 10;
  idle_handler.callback = (void *)awayteam_3bc6a;
  newwins_add_item(g_away_background_window,&idle_handler);
  local_2c = util_alloc_zeroed(0x38,"..\\objects\\awayteam.cpp",0xa14);
  local_28 = local_2c;
  if (local_2c != (void *)0x0) {
    local_64 = newwins_1ae45(local_2c,&g_main_window,0,0,0,0,0);
  }
  else {
    local_64 = (int *)0x0;
  }
  g_away_dialog_open = (undefined4)(local_64);
  idle_handler.callback = (void *)awayteam_3b06d;
  newwins_add_item(local_64,&idle_handler);
  awaycurs_idle_cursor_timer(0);
  awaycurs_select_cursor((int)g_away_action_mode,0);
  newwins_run_window_events(&g_main_window,0);
  away_ui_build();
  do {
    awayteam_38a00(0,0,0);
    for (local_50 = (int *)(g_away_object_list); local_50 != (int *)0x0; local_50 = (int *)local_50[2]) {
      local_7c = (char *)*local_50;
      if (*local_7c == '\x04') {
        undefined4 destination = *(undefined2 *)(local_7c + 0x10) | (undefined4)*(undefined2 *)(local_7c + 0x14) << 16;
        pOVar3 = (Object *)object_find(*(undefined4 *)(local_7c + 0xc));
        if (awayteam_3c405(pOVar3,&destination,object_walk_done) == 0) {
          object_queue_op(pOVar3,0);
        }
      }
    }
    local_38 = newwins_run_window_events(g_away_background_window,2);
  } while ((((local_38 & 0xff) != 0xfe) && ((local_38 & 0xff00) != 0)) && (g_vmstate->world < 10));
  if (g_away_flag_88 != 0) {
    sound_free_sample(g_away_flag_88);
    g_away_flag_88 = (undefined4)((Menu *)0x0);
  }
  if (g_away_flag_90 != 0) {
    sound_free_sample(g_away_flag_90);
    g_away_flag_90 = (undefined4)((Menu *)0x0);
  }
  if (g_away_flag_8c != 0) {
    sound_free_sample(g_away_flag_8c);
    g_away_flag_8c = (undefined4)((Menu *)0x0);
  }
  if (g_away_dialog_open != 0) {
    if (g_away_dialog_open != 0) {
      util_free((Menu *)newwins_1af91(g_away_dialog_open,0));
    }
    g_away_dialog_open = (undefined4)((int *)0x0);
  }
  do {
  } while (0 < awaycurs_cursor_stack(0));
  awaycurs_install_cursor(0,0xffffffff);
  DAT_0020fdac = 0;
  g_away_message_buf = 0;
  g_away_mission_active = 0;
  for (local_4c = 0; local_4c < g_away_item_count; local_4c = local_4c + 1) {
    iVar4 = *(int *)(local_4c * 0xc + g_away_item_table + 8);
    if (iVar4 != 0) {
      util_free((Menu *)sprite_destroy(iVar4,0));
    }
  }
  g_away_item_count = 0;
  if (g_away_talk_active != 0) {
    if (g_away_talk_active != 0) {
      util_free((Menu *)sprite_destroy(g_away_talk_active,0));
    }
    g_away_talk_active = 0;
  }
  newwins_1df4a(0xffffffff,0xffffffff,0);
  local_24 = g_away_resource;
  if (g_away_resource != 0) {
    util_free((Menu *)resmgr_free_entry_data(g_away_resource,0));
  }
  g_away_resource = 0;
  local_20 = DAT_0020fd30;
  if (DAT_0020fd30 != 0) {
    util_free((Menu *)newwins_1af91(DAT_0020fd30,0));
  }
  DAT_0020fd30 = 0;
  screen_free_sprites(g_vmstate->awayTeam);
  DAT_0020fd74 = 0;
  local_1c = (int *)(g_away_background_window);
  if (g_away_background_window != 0) {
    util_free((Menu *)newwins_1af91(g_away_background_window,0));
  }
  memset(&g_away_hud_enabled,0,0x18);
  dbgmenu_tools_memory_sanity_check();
  return local_38;
}

/** One entry of the facing table: headings below `limit` degrees use `facing`. */
struct FacingStep {
  int limit;
  int facing;
};
extern FacingStep g_facing_steps[8];   /**< DOS 0x15978c: eight 45-degree sectors */

/** The facing (one of eight) for a step from (x0, y0) to (x1, y1): the heading in degrees, 0 = up and 90 = right
 *  (atan of dy / dx, +90 or +270 by the sign of dx; straight up or down when dx is 0), looked up in
 *  g_facing_steps.
 *  @return the facing, or 0.
 *  @note DOS VA 0x3c31c [asm]. */
int awayteam_facing_for_step(int x0, int y0, int x1, int y1)
{
  float dx;
  float dy;
  int angle;
  unsigned i;

  dx = x1 - x0;
  dy = y1 - y0;
  if (dx != 0) {
    angle = atan(dy / dx) * 180.0 / 3.141592653589793;
    if (dx >= 0)
      angle += 0x5a;
    else
      angle += 0x10e;
  }
  else
    angle = dy > 0.0 ? 0xb4 : 0;
  for (i = 0; i < 8; i++)
    if (angle < g_facing_steps[i].limit)
      return g_facing_steps[i].facing;
  return 0;
}

undefined4 awayteam_3c405(Object *self,int *param_2,int param_3)

{
  int local_418;
  int local_414;
  int local_408;
  int local_404;
  int local_18;
  undefined4 local_14;
  
  if ((self == (Object *)0x0) || (self->sprite == (void *)0x0)) {
    local_14 = 1;
  }
  else {
    awaycurs_3f0fd(self->x,self->y,(int)(short)*param_2,*param_2 >> 0x10,&local_18,&local_418,self);
    if (local_18 < 2) {
      local_14 = 0;
    }
    else if (((((local_18 != 2) || (local_418 != local_408))) || (local_414 != local_404))) {
      if (g_away_polys_on != 0) {
        awayteam_3c724(local_18,&local_418);
      }
      sprite_24b72(self->sprite,local_18,&local_418,awayteam_3cca4());
      if (param_3 != 0) {
        sprite_24de3(self->sprite,0,param_3);
      }
      local_14 = 1;
    }
    else {
      local_14 = 0;
    }
  }
  return local_14;
}

extern char * PTR_s_OBJECT_STRUCT_00103b4c;
void dbgmenu_objects_display_object(void)

{
  undefined1 local_58 [64];
  undefined4 local_18;
  int *local_14;
  
  if ((g_WinSCREEN_20fc58 != (WinSCREEN *)0x0) && (mono_prompt("Which object ?",0,local_58,0x18) != 0)) {
    runtime_b5935(local_58,"%x",&local_18);
    local_14 = object_find(local_18);
    (*(undefined1 *)((char *)&g_away_bitmaps_on + 0)) = (byte)g_away_bitmaps_on ^ 1;
    if (local_14 != (int *)0x0) {
      win_2d33a(&PTR_s_OBJECT_STRUCT_00103b4c,local_14);
    }
    else {
      win_2de29("Couldn\'t find the object");
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3c5d9, 331 bytes. */
void awayteam_3c5d9(undefined4 *param_1)

{
  undefined1 local_30 [12];
  int local_24;
  int local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  local_24 = 10000;
  local_20 = 10000;
  local_1c = -1;
  for (local_14 = 0; local_14 < *(int *)param_1[1] >> 0x18; local_14 = local_14 + 1) {
    if (local_24 < *(int *)(param_1[1] + local_14 * 6 + 2) >> 0x10) {
      local_24 = *(int *)(param_1[1] + local_14 * 6 + 2) >> 0x10;
    }
    if (local_20 < *(int *)(param_1[1] + local_14 * 6 + 4) >> 0x10) {
      local_20 = *(int *)(param_1[1] + local_14 * 6 + 4) >> 0x10;
    }
    if (*(int *)(param_1[1] + local_14 * 6 + 2) >> 0x10 < local_1c) {
      local_1c = *(int *)(param_1[1] + local_14 * 6 + 2) >> 0x10;
    }
    if (*(int *)(param_1[1] + local_14 * 6 + 4) >> 0x10 < local_18) {
      local_18 = *(int *)(param_1[1] + local_14 * 6 + 4) >> 0x10;
    }
  }
  runtime_b70af(*param_1,local_30,10);
  awayteam_3c59c(local_30,(int)(short)((short)((local_1c - local_24) / 2) + (short)local_24), (int)(short)((short)((local_18 - local_20) / 2) + (short)local_20));
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3c724, 219 bytes. */
void awayteam_3c724(int param_1,int param_2)

{
  int local_28;
  undefined4 local_24;
  undefined4 local_20;
  int local_1c;
  int local_18;
  undefined4 local_14;
  
  cpputils_14840(0,0,g_screen_width + -1,g_screen_height + -1);
  local_20 = 0;
  local_24 = 0;
  local_1c = g_screen_width + -1;
  local_18 = g_screen_height + -1;
  awayteam_35064(&local_24);
  local_14 = *(undefined4 *)&g_vmstate->field_0xd4;
  awayteam_update_span_bounds(0,0,g_screen_width + -1,g_screen_height + -1);
  for (local_28 = 0; local_28 < param_1 + -1; local_28++) {
    awayteam_clip_rect_contains (*(undefined4 *)(local_28 * 0x10 + param_2), *(undefined4 *)(local_28 * 0x10 + param_2 + 4), *(undefined4 *)(local_28 * 0x10 + param_2 + 0x10), *(undefined4 *)(local_28 * 0x10 + param_2 + 0x14),0xa0);
  }
  sprite_2769f();
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3c7ff, 411 bytes. */
void awayteam_3c7ff(void)

{
  short sVar1;
  undefined4 local_38;
  undefined4 local_34;
  undefined4 local_30;
  int local_2c;
  int local_28;
  int local_24;
  char *local_20;
  short *local_1c;
  int local_18;
  int local_14;
  
  cpputils_14840(0,0,g_screen_width + -1,g_screen_height + -1);
  local_30 = 0;
  local_34 = 0;
  local_2c = g_screen_width + -1;
  local_28 = g_screen_height + -1;
  awayteam_35064(&local_34);
  local_1c = *(short **)&g_vmstate->field_0xd4;
  for (local_14 = 0; sVar1 = (short)local_14, sVar1 < *local_1c; local_14 = local_14 + 1) {
    local_24 = **(int **)(local_1c + sVar1 * 4 + 3) >> 0x18;
    local_20 = (char *)regions_flag_ptr(*(undefined4 *)(local_1c + sVar1 * 4 + 1));
    for (local_18 = 0; (short)local_18 < local_24; local_18 = local_18 + 1) {
      if (*local_20 == '\x01') {
        local_38 = 0xcf;
      }
      else {
        local_38 = 0xd0;
      }
      awayteam_clip_rect_contains (*(int *)((short)local_18 * 6 + *(int *)(local_1c + (short)local_14 * 4 + 3) + 2) >> 0x10,*(int *)((short)local_18 * 6 + *(int *)(local_1c + (short)local_14 * 4 + 3) + 4) >> 0x10, *(int *)((((short)local_18 + 1) % local_24) * 6 + *(int *)(local_1c + (short)local_14 * 4 + 3) + 2) >> 0x10, *(int *)((((short)local_18 + 1) % local_24) * 6 + *(int *)(local_1c + (short)local_14 * 4 + 3) + 4) >> 0x10,local_38);
    }
    awayteam_3c5d9(local_1c + (short)local_14 * 4 + 1);
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3c99a, 319 bytes. */
void awayteam_3c99a(void)

{
  undefined4 local_3c;
  undefined4 local_38;
  int local_34;
  int local_30;
  int local_2c;
  int local_28;
  int local_24;
  int local_20;
  int local_1c;
  int local_18;
  int *local_14;
  
  local_1c = 0;
  cpputils_14840(0,0,g_screen_width + -1,g_screen_height + -1);
  local_38 = 0;
  local_3c = 0;
  local_34 = g_screen_width + -1;
  local_30 = g_screen_height + -1;
  awayteam_35064(&local_3c);
  for (local_14 = *(int **)&g_vmstate->field_0x90; local_14 != (int *)0x0;
      local_14 = (int *)local_14[2]) {
    local_1c = *local_14;
    local_18 = *(int *)(local_1c + 0xe8);
    local_28 = *(int *)(local_18 + 0x1e) >> 0x10;
    local_2c = *(int *)(local_18 + 0x22) >> 0x10;
    local_20 = *(int *)(local_18 + 0x20) >> 0x10;
    local_24 = *(int *)(local_18 + 0x24) >> 0x10;
    awayteam_clip_rect_contains(local_28,local_20,local_2c,local_20,0xae);
    awayteam_clip_rect_contains(local_28,local_24,local_2c,local_24,0xae);
    awayteam_clip_rect_contains(local_28,local_20,local_28,local_24,0xae);
    awayteam_clip_rect_contains(local_2c,local_20,local_2c,local_24,0xae);
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3cad9, 285 bytes. */
void awayteam_3cad9(void)

{
  undefined4 local_3c;
  undefined4 local_38;
  int local_34;
  int local_30;
  int local_2c;
  int local_28;
  int local_24;
  int local_20;
  int local_1c;
  undefined4 local_18;
  int *local_14;
  
  local_1c = 0;
  cpputils_14840(0,0,g_screen_width + -1,g_screen_height + -1);
  local_38 = 0;
  local_3c = 0;
  local_34 = g_screen_width + -1;
  local_30 = g_screen_height + -1;
  awayteam_35064(&local_3c);
  for (local_14 = *(int **)&g_vmstate->field_0x90; local_14 != (int *)0x0;
      local_14 = (int *)local_14[2]) {
    local_1c = *local_14;
    local_18 = *(undefined4 *)(local_1c + 0xe8);
    local_28 = *(int *)(local_1c + 0x10) + -3;
    local_24 = *(undefined4 *)(local_1c + 0x14);
    local_2c = *(int *)(local_1c + 0x10) + 3;
    local_20 = local_24;
    awayteam_clip_rect_contains(local_28,local_24,local_2c,local_24,0xae);
    local_20 = *(int *)(local_1c + 0x14) + -3;
    local_2c = *(undefined4 *)(local_1c + 0x10);
    local_24 = *(int *)(local_1c + 0x14) + 3;
    local_28 = local_2c;
    awayteam_clip_rect_contains(local_2c,local_20,local_2c,local_24,0xae);
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3cc3c, 56 bytes. */
bool awayteam_3cc3c(int param_1)

{
  return *(int *)(param_1 + 0xb0) != 0;
  int local_18;
  int local_14;
}
