/** @file menu.cpp */

#define NOPROTO_menu_96c73
#define NOPROTO_menu_971aa
#define NOPROTO_menu_9694c
#define NOPROTO_menu_unknown_menu_item
#define NOPROTO_exit_engage_command
#define NOPROTO_exit_reset

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"

/** Framebuffer width in pixels (used for the clip span in result_general/result_ship). [asm] Was Ghidra DAT_00105340 (DOS 0x105340). */
#define g_screen_width (DAT_00105340)

/** Framebuffer height in pixels. [asm] Was Ghidra DAT_00105344 (DOS 0x105344). */
#define g_screen_height (DAT_00105344)

/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] Was Ghidra DAT_001896a4 (DOS 0x1896a4). */
#define g_space_env_ptr (DAT_001896a4)

/** Flag set to 1 in flight_combined_reactor_output. [inf] Was Ghidra DAT_00210e04 (DOS 0x210e04). */
#define g_flight_flag_c (DAT_00210e04)

/** Movie playback mode byte (0 = normal; other values select teaser/silent variants). [inf] Was Ghidra DAT_0018955b (DOS 0x18955b). */
#define g_movie_mode (DAT_0018955b)

/** Space effect mode passed to fx_7a025; 4 = none. [inf] Was Ghidra DAT_00210d5c (DOS 0x210d5c). */
#define g_space_fx_mode (DAT_00210d5c)

/** Set to 3 during space initialisation. [inf] Was Ghidra DAT_00210e18 (DOS 0x210e18). */
#define g_space_init_mode (DAT_00210e18)

/** Double threshold compared in menu_9677d. [inf] Was Ghidra DAT_000fd1a7 (DOS 0xfd1a7). */
#define g_menu_threshold (DAT_000fd1a7)

/** Float offset added to the parent's +0x12c value in menu_9677d. [inf] Was Ghidra DAT_000fd1af (DOS 0xfd1af). */
#define g_menu_offset (DAT_000fd1af)

/** Flag required (with Combat +4 set) before the space menu is drawn. [inf] Was Ghidra DAT_00167f91 (DOS 0x167f91). */
#define g_space_menu_enabled (DAT_00167f91)

/** Width of a menu icon; centred as (w >> 1) - 6. [inf] Was Ghidra DAT_0016839c (DOS 0x16839c). */
#define g_menu_icon_w (DAT_0016839c)

/** Height of a menu icon. [inf] Was Ghidra DAT_001683a0 (DOS 0x1683a0). */
#define g_menu_icon_h (DAT_001683a0)

/** Left of the menu layout rectangle. [inf] Was Ghidra DAT_0016838c (DOS 0x16838c). */
#define g_menu_rect_x0 (DAT_0016838c)

/** Right of the menu layout rectangle. [inf] Was Ghidra DAT_00168394 (DOS 0x168394). */
#define g_menu_rect_x1 (DAT_00168394)

/** Top of the menu layout rectangle. [inf] Was Ghidra DAT_00168390 (DOS 0x168390). */
#define g_menu_rect_y0 (DAT_00168390)

/** Bottom of the menu layout rectangle. [inf] Was Ghidra DAT_00168398 (DOS 0x168398). */
#define g_menu_rect_y1 (DAT_00168398)

/** Head of the linked list of current menu items. [inf] Was Ghidra DAT_002113cc (DOS 0x2113cc). */
#define g_menu_items (DAT_002113cc)

/** Menu entry list (lists_nth by scroll + index). [inf] Was Ghidra DAT_002113d0 (DOS 0x2113d0). */
#define g_menu_list (DAT_002113d0)

/** Scroll offset into g_menu_list. [inf] Was Ghidra DAT_002113d4 (DOS 0x2113d4). */
#define g_menu_scroll (DAT_002113d4)

/** Non-zero while an 'engage' command is pending. [inf] Was Ghidra DAT_002113c4 (DOS 0x2113c4). */
#define g_menu_engage_pending (DAT_002113c4)

/** Byte flag set when the menu needs redrawing. [inf] Was Ghidra DAT_00210d95 (DOS 0x210d95). */
#define g_menu_dirty (DAT_00210d95)

/** Selected menu item, 0xffffffff = none. [inf] Was Ghidra DAT_001680f0 (DOS 0x1680f0). */
#define g_menu_selected (DAT_001680f0)
void menu_96c73(int param_1,float param_2);
void menu_971aa(void);

int runtime_b80bc(...);
int runtime_b81ec(...);
int runtime_b8228(...);
int runtime_b83b8(...);
int runtime_b84b8(...);
int runtime_c0a56(...);
void menu_9694c(void);
void menu_unknown_menu_item(void);

void menu_9677d(int param_1)

{
  undefined1 local_28 [16];
  int local_18;
  float local_14;
  
  if (*(int *)(param_1 + 0x7cc) <= g_game_clock) {
    *(int *)(param_1 + 0x7cc) = g_game_clock + 0x12;
    *(int *)(param_1 + 0x150) = *(int *)(param_1 + 0x150) + 0x10;
    local_14 = runtime_b81ec((float *)(param_1 + 300), (float *)(*(int *)&g_Combat_211380->field_0xc + 300));
    if ((local_14 < (float)(*(double *)&g_menu_threshold))) {
      local_18 = *(int *)&g_Combat_211380->field_0xc;
      if ((*(int *)(local_18 + 0x24) == 0)) {
        sounds_set_channel_mode(2,2);
        movie_19dc1(0x13,local_28);
        movie_play(local_28);
        if (!(g_movie_mode)) {
          runtime_c0a56(3);
        }
        ai_77265();
        cpputils_148f8();
        awayteam_update_span_bounds(0,0,g_screen_width + -1,g_screen_height + -1);
        g_flight_flag_c = 1;
        damage_unknown_ship_system(0,0x100e,1);
        *(float *)(local_18 + 300) = *(float *)(param_1 + 300) + (*(float *)&g_menu_offset);
        *(undefined4 *)(local_18 + 0x130) = *(undefined4 *)(param_1 + 0x130);
        *(undefined4 *)(local_18 + 0x134) = *(undefined4 *)(param_1 + 0x134);
        *(undefined1 *)(local_18 + 0x1c4) = 0;
        *(undefined4 *)(local_18 + 0x144) = 0;
        *(undefined4 *)(local_18 + 0x148) = 0;
        *(undefined4 *)(local_18 + 0x14c) = 0;
        *(undefined4 *)(local_18 + 0x150) = 0;
        *(undefined4 *)(local_18 + 0x154) = 0;
        *(undefined4 *)(local_18 + 0x158) = 0;
        *(undefined4 *)(local_18 + 0x16c) = 0;
        memset((void *)(local_18 + 0x1c8),0,0x2d0);
        camera_8f3d6(*(undefined4 *)&g_Combat_211380->field_0xc,0);
          }
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x9694c, 807 bytes. */
void menu_9694c(void)

{
  int iVar1;
  int local_a4;
  int local_a0;
  int local_9c;
  int local_98;
  int local_94;
  int local_90;
  undefined1 local_88 [48];
  float local_58;
  float local_54;
  float local_50;
  float local_4c;
  float local_48;
  float local_44;
  float *local_40;
  float *local_3c;
  int local_38;
  int local_34;
  undefined4 local_30;
  undefined4 local_2c;
  int local_28;
  int local_24;
  int local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  local_30 = 0;
  local_2c = 0;
  if ((*(int *)&g_Combat_211380->field_0x4 != 0) && (!!(g_space_menu_enabled))) {
    iVar1 = *(int *)&g_Combat_211380->field_0xc;
    local_3c = (float *)(iVar1 + 300);
    local_40 = (float *)((*(int *)&g_Combat_211380->field_0x4) + 300);
    local_4c = *local_40 - *local_3c;
    local_48 = *(float *)(iVar1 + 0x134) - *(float *)((*(int *)&g_Combat_211380->field_0x4) + 0x134);
    local_44 = *(float *)((*(int *)&g_Combat_211380->field_0x4) + 0x130) - *(float *)(iVar1 + 0x130);
    runtime_b83b8(*(undefined4 *)(iVar1 + 0x150),*(undefined4 *)(iVar1 + 0x154), *(undefined4 *)(iVar1 + 0x158),local_88);
    runtime_b84b8(&local_58,&local_4c,local_88);
    local_4c = local_58;
    local_44 = local_50;
    local_48 = 0.0;
    local_38 = runtime_b80bc(local_58,local_50);
    if (0x2000 < local_38) {
      local_38 = local_38 + -0x4000;
    }
    if (local_38 < 0) {
      local_30 = 1;
    }
    local_34 = runtime_b80bc(-local_54,runtime_b8228(&local_4c));
    if (0x2000 < local_34) {
      local_34 = local_34 + -0x4000;
    }
    iVar1 = -local_34;
    if (iVar1 < 0) {
      local_2c = 1;
    }
    local_1c = (g_menu_icon_w >> 1) + -6;
    local_18 = (g_menu_icon_h >> 1) + -6;
    local_14 = 0;
    if ((0xa80 < local_38) || (local_38 < -0xa80)) {
      local_14 = 1;
    }
    if ((iVar1 != 0) && (local_38 != 0)) {
      if (local_14 == 0) {
        if (iVar1 > 0) {
          local_28 = 0x87;
          local_90 = iVar1;
          local_20 = local_18;
        }
        else {
          local_28 = 0x82;
          local_20 = -local_18;
          local_90 = local_34;
        }
        local_24 = (local_18 * local_38) / local_90;
      }
      else {
        if (local_38 > 0) {
          local_28 = 0x85;
          local_94 = local_38;
          local_24 = local_1c;
        }
        else {
          local_28 = 0x84;
          local_24 = -local_1c;
          local_94 = -local_38;
        }
        local_20 = (local_1c * iVar1) / local_94;
      }
      if (local_24 < local_1c) {
        local_a4 = local_24;
      }
      else {
        local_a4 = local_1c;
      }
      if (-local_1c < local_a4) {
        local_a0 = local_a4;
      }
      else {
        local_a0 = -local_1c;
      }
      if (local_20 < local_18) {
        local_9c = local_20;
      }
      else {
        local_9c = local_18;
      }
      if (-local_18 < local_9c) {
        local_98 = local_9c;
      }
      else {
        local_98 = -local_18;
      }
      local_24 = local_a0 + (g_menu_rect_x0 + g_menu_rect_x1 >> 1);
      local_20 = local_98 + (g_menu_rect_y0 + g_menu_rect_y1 >> 1);
      local_34 = iVar1;
      awayteam_329bc(local_24,local_20,*(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + local_28 * 4));
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x14646c.
 *  @note DOS VA 0x96c73, 150 bytes. */
void menu_96c73(int param_1,float param_2)

{
  int iVar1;
  int *piVar2;
  float *pfVar3;
  int local_18;
  int local_14;
  
  iVar1 = *(int *)(*(int *)(param_1 + 0x18) + 8);
  for (local_14 = 0; local_14 < *(int *)(iVar1 + 4); local_14++) {
    piVar2 = (int *)(*(int *)(iVar1 + 8) + local_14 * 0x2c);
    for (local_18 = 0; local_18 < *piVar2; local_18++) {
      pfVar3 = (float *)(piVar2[3] + local_18 * 0xc);
      *pfVar3 = *pfVar3 * param_2;
      pfVar3[1] = pfVar3[1] * param_2;
      pfVar3[2] = pfVar3[2] * param_2;
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x96d18, 101 bytes. */
int menu_96d18(int param_1)

{
  int *local_14;
  
  if (g_menu_items != 0) {
    for (local_14 = (int *)(g_menu_items); local_14 != (int *)0x0; local_14 = (int *)local_14[2]) {
      if (*(int *)(*local_14 + 8) == param_1) {
        return *local_14;
      }
    }
  }
  return 0;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x196ee0.
 *  @note DOS VA 0x96d7d, 104 bytes. */
int menu_96d7d(int param_1)

{
  int *local_14;
  
  if (g_menu_items != 0) {
    for (local_14 = (int *)(g_menu_items); local_14 != (int *)0x0; local_14 = (int *)local_14[2]) {
      if (*(int *)(*(int *)(*local_14 + 8) + 4) == param_1) {
        return *local_14;
      }
    }
  }
  return 0;
}

int menu_96de5(int param_1)

{
  int *local_18;
  int *local_14;
  
  if (g_menu_items != 0) {
    for (local_18 = (int *)(g_menu_items); local_18 != (int *)0x0; local_18 = (int *)local_18[2]) {
      for (local_14 = *(int **)(*local_18 + 0xc); local_14 != (int *)0x0;
          local_14 = (int *)local_14[2]) {
        if (*(int *)(*local_14 + 8) == param_1) {
          return *local_14;
        }
      }
    }
  }
  return 0;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x96e6e, 57 bytes. */
void menu_96e6e(int param_1)

{
  int iVar1;
  
  iVar1 = menu_96d18(*(undefined4 *)(param_1 + 8));
  if (iVar1 != 0) {
    *(undefined4 *)(iVar1 + 4) = 1;
    menu_971aa();
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x96ea7, 67 bytes. */
void menu_96ea7(int param_1)

{
  int iVar1;
  
  iVar1 = menu_96d18(*(undefined4 *)(param_1 + 8));
  if (iVar1 != 0) {
    *(undefined4 *)(iVar1 + 4) = 0;
    g_menu_scroll = 0;
    menu_971aa();
  }
  return;
}

void menu_96eea(undefined4 param_1)

{
  undefined4 *puVar1;
  
  if (g_Menu_2113c8 == (Menu *)0x0) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n","No current menu heading. Cannot add button yet.\n" ,"..\\space\\menu.cpp",0x12d);
  }
  else {
    puVar1 = (undefined4 *)(_ncalloc(0x10,"Button","..\\space\\menu.cpp",0x131));
    *puVar1 = 1;
    puVar1[2] = param_1;
    puVar1[1] = 0;
    puVar1[3] = 0;
    puVar1 = lists_append((Menu *)g_Menu_2113c8->field7_0xc,puVar1);
    g_Menu_2113c8->field7_0xc = (undefined *)puVar1;
    menu_971aa();
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x96f8d, 205 bytes. */
void menu_96f8d(int param_1)

{
  int local_24;
  int local_20;
  Menu *local_1c;
  int *local_18;
  int local_14;
  
  local_1c = (Menu *)0x0;
  if (g_menu_items != 0) {
    local_18 = (int *)(g_menu_items);
    while ((local_18 != (int *)0x0 && (local_1c == (Menu *)0x0))) {
      local_24 = *local_18;
      for (local_14 = *(int *)(local_24 + 0xc); local_14 != 0; local_14 = *(int *)(local_14 + 8)) {
        if (*(int *)((int)&((Menu *)*local_18)->field5_0x6 + 2) == param_1) {
          local_1c = (Menu *)*local_18;
          break;
        }
      }
      local_18 = (int *)local_18[2];
    }
    if (local_1c != (Menu *)0x0) {
      *(int **)(local_24 + 0xc) = lists_find_prev(*(Menu **)(local_24 + 0xc),local_1c);
      sprite_free(local_1c,"..\\space\\menu.cpp",0x165);
    }
    menu_971aa();
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x9705a, 123 bytes. */
void menu_9705a(undefined4 param_1)

{
  Menu *pMVar1;
  
  pMVar1 = (Menu *)(_ncalloc(0x10,"Menu","..\\space\\menu.cpp",0x17a));
  *(undefined4 *)((int)&pMVar1->field5_0x6 + 2) = param_1;
  *(undefined4 *)&pMVar1->field_0x4 = 0;
  pMVar1->field7_0xc = (undefined *)0x0;
  pMVar1->field0_0x0 = '\x02';
  pMVar1->field1_0x1 = '\0';
  pMVar1->field2_0x2 = 0;
  g_menu_items = (undefined4)((Menu *)lists_append(g_menu_items,pMVar1));
  g_Menu_2113c8 = pMVar1;
  menu_971aa();
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x970d5, 213 bytes. */
void menu_970d5(int param_1)

{
  int local_1c;
  Menu *local_18;
  Menu *local_14;
  
  if (g_menu_items != 0) {
    for (local_14 = (Menu *)(g_menu_items); local_14 != (Menu *)0x0;
        local_14 = *(Menu **)((int)&local_14->field5_0x6 + 2)) {
      if (param_1 == *(int *)(*(int *)((int)&(*(Menu **)local_14)->field5_0x6 + 2) + 4)) {
        local_18 = *(Menu **)local_14;
        break;
      }
    }
    if (local_18 != (Menu *)0x0) {
      g_menu_items = (undefined4)((Menu *)lists_find_prev(g_menu_items,local_18));
      lists_for_each((Menu *)local_18->field7_0xc,sprite_free);
      sprite_free(local_18,"..\\space\\menu.cpp",0x1ab);
    }
    if (g_Menu_2113c8 == local_18) {
      for (local_14 = (Menu *)(g_menu_items); local_14 != (Menu *)0x0;
          local_14 = *(Menu **)((int)&local_14->field5_0x6 + 2)) {
        g_Menu_2113c8 = *(Menu **)local_14;
      }
    }
    menu_971aa();
  }
  return;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x149648.
 *  @note DOS VA 0x971aa, 182 bytes. */
void menu_971aa(void)

{
  int iVar1;
  int *local_18;
  undefined4 *local_14;
  
  lists_for_each(g_menu_list,0);
  g_menu_list = (undefined4)((Menu *)0x0);
  if (g_menu_items != 0) {
    for (local_18 = (int *)(g_menu_items); local_18 != (int *)0x0; local_18 = (int *)local_18[2]) {
      iVar1 = *local_18;
      g_menu_list = (undefined4)((Menu *)lists_append(g_menu_list,iVar1));
      if (*(int *)(iVar1 + 4) != 0) {
        for (local_14 = *(undefined4 **)(iVar1 + 0xc); local_14 != (undefined4 *)0x0;
            local_14 = (undefined4 *)local_14[2]) {
          g_menu_list = (undefined4)((Menu *)lists_append(g_menu_list,*local_14));
        }
      }
    }
    menu_unknown_menu_item();
  }
  return;
}

void menu_unknown_menu_item(void)

{
  uint local_38;
  uint local_34;
  int *local_30;
  int local_2c;
  int local_28;
  uint *local_24;
  uint local_20;
  uint local_1c;
  int local_18;
  int local_14;
  
  local_28 = 0;
  local_20 = 0;
  local_1c = 0;
  local_34 = 0;
  do {
    if (6 < local_34) {
      if ((local_1c != 0) && (local_20 != 0)) {
        menu_96d18(local_1c);
        menu_96d7d(0);
        menu_96de5(local_20);
      }
      if (((g_space_init_mode == 4) && (g_ui_mode == 7)) && (local_28 != 0)) {
        awayteam_31649(local_28);
      }
      return;
    }
    local_2c = *(int *)(*(int *)(g_space_env_ptr + 0x58) + (local_34 + 0x1e) * 0x54 + 0x20);
    local_30 = (int *)lists_nth(g_menu_list,local_34 + g_menu_scroll);
    if (((local_30 != (int *)0x0) && (local_2c != 0))) {
      local_24 = (uint *)*local_30;
      local_38 = *local_24;
      if (local_38 == 0) {
menu_wait_state_loop:
        mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n","Unknown menu item type!","..\\space\\menu.cpp" ,0x228);
      }
      else if (local_38 >= 2) {
        if (local_38 != 2) goto menu_wait_state_loop;
        local_1c = local_24[2];
        local_18 = *(int *)(local_1c + 0xc);
        local_14 = local_1c + 0x10;
        *(undefined4 *)(local_2c + 0x48) = 0;
        if (local_24[1] != 0) {
          *(undefined4 *)(local_2c + 0x38) = *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x1b0);
          *(undefined4 *)(local_2c + 0x3c) = *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x1ac);
        }
        else {
          *(undefined4 *)(local_2c + 0x38) = *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x1b8);
          *(undefined4 *)(local_2c + 0x3c) = *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x1b4);
        }
        *(undefined4 *)(local_2c + 0x44) = 0xffffffff;
      }
      else {
        local_20 = local_24[2];
        local_18 = *(int *)(local_20 + 0xc);
        local_14 = local_20 + 0x10;
        *(undefined4 *)(local_2c + 0x48) = 1;
        *(undefined4 *)(local_2c + 0x38) = *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x1c0);
        *(undefined4 *)(local_2c + 0x3c) = *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x1bc);
        *(uint *)(local_2c + 0x44) = local_34;
      }
      if (local_18 >= 1) {
        *(int *)(local_2c + 0x4c) = local_14;
        *(uint **)(local_2c + 0x40) = local_24;
      }
      else {
        *(undefined4 *)(local_2c + 0x38) = *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x1c0);
        *(undefined4 *)(local_2c + 0x3c) = *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x1bc);
        *(undefined4 *)(local_2c + 0x4c) = 0;
        *(undefined4 *)(local_2c + 0x40) = 0;
      }
    }
    else {
      if (local_2c != 0) {
        *(undefined4 *)(local_2c + 0x38) = *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x1c0);
        *(undefined4 *)(local_2c + 0x3c) = *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x1bc);
        *(undefined4 *)(local_2c + 0x4c) = 0;
        *(undefined4 *)(local_2c + 0x40) = 0;
      }
    }
    if ((g_space_init_mode == 4) && (g_ui_mode == 7)) {
      awayteam_31649(local_2c);
    }
    if (*(signed char *)(local_2c + 1) != (signed char)'\0') {
      local_28 = local_2c;
    }
    local_34 = local_34 + 1;
  } while( true );
}

#define MENU_I(p, off)  (*(int *)((char *)(p) + (off)))
#define MENU_B(p, off)  (*(char *)((char *)(p) + (off)))

/** @brief Engage commands of the combat UI: 0 stop, 1 engage, 2 pause, 3 resume.
 *  @note [asm] DOS VA 0x97545, 613 bytes. */
void exit_engage_command(undefined4 cmd)
{
  int engage_button;

  switch (cmd) {
  case 0:
    if (g_menu_engage_pending != 0)
      break;
    engage_button = MENU_I(MENU_I(g_space_env_ptr, 0x58), 0xcec);
    if (g_space_init_mode == 4 && g_ui_mode == 7) {
      awayteam_329bc((MENU_I(engage_button, 0x18) >> 1) + MENU_I(engage_button, 8), (MENU_I(engage_button, 0x1c) >> 1) + MENU_I(engage_button, 0xc), MENU_I(engage_button, 0x38));
      awayteam_update_span_bounds(MENU_I(engage_button, 8), MENU_I(engage_button, 0xc) + -1, MENU_I(engage_button, 0x10), MENU_I(engage_button, 0x14));
    }
    MENU_B(engage_button, 1) = 0;
    MENU_B(*(int *)&g_Combat_211380->field_0xc, 0x554) = 0;
    if (g_menu_engage_pending == 0) {
      if (MENU_I(*(int *)&g_Combat_211380->field_0xc, 0x550) != 0) {
        tactics_7e149(MENU_I(*(int *)&g_Combat_211380->field_0xc, 0x550));
      }
    }
    MENU_I(*(int *)&g_Combat_211380->field_0xc, 0x160) = 0;
    MENU_I(*(int *)&g_Combat_211380->field_0xc, 0x164) = 0;
    MENU_I(*(int *)&g_Combat_211380->field_0xc, 0x168) = 0;
    break;
  case 1:
    if (g_menu_engage_pending != 0)
      break;
    engage_button = MENU_I(MENU_I(g_space_env_ptr, 0x58), 0xcec);
    if (g_space_init_mode == 4 && g_ui_mode == 7) {
      awayteam_329bc((MENU_I(engage_button, 0x18) >> 1) + MENU_I(engage_button, 8), (MENU_I(engage_button, 0x1c) >> 1) + MENU_I(engage_button, 0xc), MENU_I(engage_button, 0x3c));
      awayteam_update_span_bounds(MENU_I(engage_button, 8), MENU_I(engage_button, 0xc) + -1, MENU_I(engage_button, 0x10), MENU_I(engage_button, 0x14));
    }
    MENU_B(engage_button, 1) = 1;
    MENU_B(*(int *)&g_Combat_211380->field_0xc, 0x554) = 1;
    if (g_menu_engage_pending == 0) {
      if (MENU_I(*(int *)&g_Combat_211380->field_0xc, 0x550) != 0) {
        tactics_7e149(MENU_I(*(int *)&g_Combat_211380->field_0xc, 0x550));
      }
    }
    break;
  case 2:
    g_menu_engage_pending = 1;
    break;
  case 3:
    if (*(char *)&g_menu_dirty != '\0') {
      if (g_space_fx_mode == 4) {
        tactics_7d55e(MENU_I(*(int *)&g_Combat_211380->field_0xc, 0x550));
      }
    }
    g_menu_engage_pending = 0;
    break;
  default:
    mono_print("ERROR: Unknown engage command (%d?).\n", cmd);
  }
}

struct SpaceMenuSlot {
  char pad_00[0x20];
  int button;
  char pad_24[0x30];
};

/** @brief Clears the seven space menu button slots and frees the menu lists.
 *  @note [asm] DOS VA 0x977aa, 301 bytes. */
void exit_reset(void)
{
  int button;
  int *rec;
  void *node;
  unsigned i;

  for (i = 0; i < 7; i++) {
    button = ((SpaceMenuSlot *)MENU_I(g_space_env_ptr, 0x58))[i + 0x1e].button;
    MENU_I(button, 4) = 0;
    MENU_I(button, 0x44) = 0xffffffff;
    MENU_B(button, 1) = 0;
    MENU_I(button, 0x40) = 0;
    MENU_I(button, 0x4c) = 0;
    MENU_I(button, 0x48) = 0xffffffff;
  }
  if (g_menu_items != 0 && g_menu_list != 0) {
    for (node = (void *)g_menu_items; node != 0; node = (void *)MENU_I(node, 8)) {
      rec = (int *)*(int *)node;
      *rec = 0;
      rec[1] = 0;
      lists_for_each((Menu *)rec[3], sprite_free);
      rec[3] = 0;
    }
    lists_for_each((Menu *)g_menu_items, sprite_free);
    g_menu_items = 0;
    g_menu_list = 0;
    g_menu_selected = 0xffffffff;
    g_menu_scroll = 0;
    g_Menu_2113c8 = 0;
  }
}
