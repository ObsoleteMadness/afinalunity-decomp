/** @file adminmnu.cpp */

#define NOPROTO_write_savegame_index
#define NOPROTO_adminmnu_106be
#define NOPROTO_adminmnu_start_new_game
#define NOPROTO_adminmnu_quit_game
#define NOPROTO_adminmnu_select_game_load
#define NOPROTO_adminmnu_select_slot_save
#define NOPROTO_adminmnu_get_dat_102ac4
#define NOPROTO_adminmnu_104bd
#define NOPROTO_adminmnu_10593
#define NOPROTO_adminmnu_select_sound_volume
#define NOPROTO_adminmnu_handle_panel_click
#define NOPROTO_adminmnu_10e86
#define NOPROTO_adminmnu_10f5f
#define NOPROTO_adminmnu_1139a
#define NOPROTO_adminmnu_11e06
#define NOPROTO_adminmnu_11e46
#define NOPROTO_adminmnu_set_dat_102c14

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
int runtime_b0b03(...);
int runtime_b0d1e(...);
int runtime_b0dcd(...);
int runtime_b0f7e(...);
void write_savegame_index(void);
undefined4 adminmnu_106be(void);
undefined4 adminmnu_start_new_game(void);
undefined4 adminmnu_quit_game(void);
undefined4 adminmnu_select_game_load(void);
undefined4 adminmnu_select_slot_save(void);
undefined4 adminmnu_get_dat_102ac4(void);

int runtime_b1101(...);
int runtime_b1123(...);
int runtime_b138d(...);
undefined4 adminmnu_104bd(undefined4 param_1);
undefined4 adminmnu_10593(undefined4 param_1);
undefined4 adminmnu_select_sound_volume(void);
undefined4 adminmnu_handle_panel_click(int param_1,char *param_2,int param_3);
undefined4 adminmnu_10e86(int param_1);
undefined4 adminmnu_10f5f(int param_1);
undefined4 adminmnu_1139a(void);
undefined4 adminmnu_11e06(void);
undefined4 adminmnu_11e46(undefined4 param_1,undefined4 param_2,byte *param_3);
void adminmnu_set_dat_102c14(void);

void write_savegame_index(void)

{
  undefined1 local_114 [256];
  int local_14;
  
  runtime_b0b03(local_114,"%ssavegame\\savegame.idx",&g_install_path);
  local_14 = runtime_b0d1e(local_114,"rb");
  if (local_14 != 0) {
    runtime_b0dcd(g_savegame_index,0x117,1,local_14);
    runtime_b0f7e(local_14);
  }
  return;
}

undefined4 load_savegame(int param_1)

{
  undefined1 auStack_228 [256];
  undefined1 auStack_128 [256];
  undefined4 uStack_28;
  int iStack_24;
  int iStack_20;
  int iStack_1c;
  uint uStack_18;
  int iStack_14;
  
  iStack_14 = 0;
  awaycurs_idle_cursor_timer(1);
  runtime_b0b03(auStack_128,"%ssavegame\\savegame.%d",&g_install_path,param_1 + 1);
  iStack_24 = runtime_b0d1e(auStack_128,"rb");
  if (iStack_24 != 0) {
    bridge_6231d(1);
    sounds_set_channel_mode(2,3);
    if (runtime_b0dcd(auStack_228,0xb,1,iStack_24) == 1) {
      if (runtime_b1101(auStack_228,"STTNG_GAME",0xb) == 0) {
        for (uStack_18 = 0; uStack_18 < 9; uStack_18 = uStack_18 + 1) {
          if (runtime_b0dcd(&iStack_20,4,1,iStack_24) != 1) {
            mono_print("Failed to read iotype!\n");
            break;
          }
          if (iStack_20 != *(int *)("GNT" + uStack_18 * 8)) {
            mono_print("Not cookie we expect!\n");
            break;
          }
          if (runtime_b0dcd(&iStack_1c,4,1,iStack_24) != 1) {
            mono_print("Read size of block in error!\n");
            break;
          }
          if ((**(code **)(&DAT_00102a64 + uStack_18 * 8))(iStack_24,iStack_1c + -4) < 0) {
            mono_print("FuncPtr(%d) returned errorcode!\n",uStack_18);
            break;
          }
          dbgmenu_tools_memory_sanity_check();
        }
        if (8 < uStack_18) {
          iStack_14 = 1;
        }
      }
    }
    runtime_b0f7e(iStack_24);
  }
  awaycurs_idle_cursor_timer(0);
  if (iStack_14 == 0) {
    mono_print("Load game error in ADMINMNU.CPP\n");
    DAT_00189534 = 1;
    uStack_28 = 0xffffffff;
  }
  else {
    uStack_28 = CONCAT22((short)((uint)g_vmstate->world >> 0x10), CONCAT11(0xff,(signed char)g_vmstate->world));
  }
  return uStack_28;
}

void write_savegame(int param_1)

{
  uint uVar1;
  undefined1 local_22c [256];
  int local_12c;
  FILE *local_128;
  undefined1 local_124 [256];
  int local_24;
  long local_20;
  long local_1c;
  int local_18;
  uint local_14;
  
  local_24 = 0;
  runtime_b0b03(local_124,"%ssavegame\\savegame.%d",&g_install_path,param_1 + 1);
  local_128 = (FILE *)runtime_b0d1e(local_124,"wb");
  if (local_128 != (FILE *)0x0) {
    uVar1 = runtime_b1123("STTNG_GAME",0xb,1,local_128);
    if (uVar1 == 1) {
      for (local_14 = 0; local_14 < 9; local_14 = local_14 + 1) {
        uVar1 = runtime_b1123("GNT" + local_14 * 8,4,1,local_128);
        if (uVar1 != 1) {
          mono_print("Failed to write IO type\n");
          break;
        }
        local_20 = ftell(local_128);
        uVar1 = runtime_b1123(&local_20,4,1,local_128);
        if (uVar1 != 1) {
          mono_print("Failed to write filler\n");
          break;
        }
        if ((**(code **)(&DAT_00102a64 + local_14 * 8))(local_128,0) < 0) {
          mono_print("FuncPtr return error code\n");
          break;
        }
        local_1c = ftell(local_128);
        local_18 = local_1c - local_20;
        runtime_b138d(local_128,local_20,0);
        uVar1 = runtime_b1123(&local_18,4,1,local_128);
        if (uVar1 != 1) {
          mono_print("Block size incorrect\n");
          break;
        }
        runtime_b138d(local_128,local_1c,0);
      }
      if (8 < local_14) {
        local_24 = 1;
      }
    }
    runtime_b0f7e(local_128);
  }
  if (local_24 == 0) {
    mono_print("Save game failed in somewhere in ADMINMNU.CPP!\n");
  }
  else if (param_1 != -1) {
    runtime_b0b03(local_22c,"%ssavegame\\savegame.idx",&g_install_path);
    local_12c = runtime_b0d1e(local_22c,"wb");
    if (local_12c != 0) {
      runtime_b1123(g_savegame_index,0x117,1,local_12c);
      runtime_b0f7e(local_12c);
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x104bd, 65 bytes. */
undefined4 adminmnu_104bd(undefined4 param_1)

{
  undefined1 local_14;
  int iStack_18;
  int iStack_1c;
  
  sounds_play_sample(DAT_0021092c,adminmnu_get_dat_102ac4());
  DAT_00102abc = !(DAT_00102abc);
  local_14 = DAT_00102abc;
  if ((bool)DAT_00102abc) {
    iStack_1c = resmgr_entry_ptr(DAT_00189548,0xe);
    iStack_18 = resmgr_entry_ptr(DAT_00189548,0xf);
  }
  else {
    iStack_1c = resmgr_entry_ptr(DAT_00189548,0xc);
    iStack_18 = resmgr_entry_ptr(DAT_00189548,0xd);
  }
  newwins_1ca5d(param_1,&iStack_1c,&iStack_18,0);
  DAT_00189535 = 1;
  return 0xfffffffe;
}

undefined4 adminmnu_10593(undefined4 param_1)

{
  undefined4 uVar1;
  int local_1c;
  int local_18;
  uint local_14;
  
  uVar1 = adminmnu_get_dat_102ac4();
  sounds_play_sample(DAT_0021092c,uVar1);
  g_difficulty = (int)(g_difficulty + 1) % 3;
  local_14 = g_difficulty;
  if (g_difficulty == 0) {
    local_1c = resmgr_entry_ptr(DAT_00189548,6);
    local_18 = resmgr_entry_ptr(DAT_00189548,7);
  }
  else if (g_difficulty < 2) {
    local_1c = resmgr_entry_ptr(DAT_00189548,8);
    local_18 = resmgr_entry_ptr(DAT_00189548,9);
  }
  else {
    local_1c = resmgr_entry_ptr(DAT_00189548,10);
    local_18 = resmgr_entry_ptr(DAT_00189548,0xb);
  }
  newwins_1ca5d(param_1,&local_1c,&local_18,0);
  DAT_00189535 = 1;
  return 0xfffffffe;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x106be, 49 bytes. */
undefined4 adminmnu_106be(void)

{
  
  sounds_play_sample(DAT_0021092c,adminmnu_get_dat_102ac4());
  return 0;
}

undefined4 adminmnu_start_new_game(void)

{
  
  sounds_play_sample(DAT_00210930,adminmnu_get_dat_102ac4());
  DAT_00189530 = (undefined4)("Start new game");
  sprite_24492(DAT_00189538,3);
  DAT_00189534 = 5;
  return 0xffffffff;
}

undefined4 adminmnu_quit_game(void)

{
  
  sounds_play_sample(DAT_00210930,adminmnu_get_dat_102ac4());
  DAT_00189530 = (undefined4)("Quit game");
  sprite_24492(DAT_00189538,4);
  DAT_00189534 = 6;
  return 0xffffffff;
}

/** @brief (inferred [inf]) contains the string "Select sound volume"
 *  @note DOS VA 0x10793, 126 bytes. */
undefined4 adminmnu_select_sound_volume(void)

{
  
  sounds_play_sample(DAT_00210930,adminmnu_get_dat_102ac4());
  DAT_00189530 = (undefined4)("Select sound volume");
  if (DAT_00189534 == '\x04') {
    sprite_24492(DAT_00189538,0);
    DAT_00189534 = 0;
    DAT_00189530 = (undefined4)("Game paused");
  }
  else {
    sprite_24492(DAT_00189538,5);
    DAT_00189534 = 4;
  }
  return 0xffffffff;
}

undefined4 adminmnu_select_game_load(void)

{
  
  sounds_play_sample(DAT_00210930,adminmnu_get_dat_102ac4());
  DAT_00189530 = (undefined4)("Select game to load");
  sprite_24492(DAT_00189538,1);
  DAT_00189534 = 1;
  return 0xffffffff;
}

undefined4 adminmnu_select_slot_save(void)

{
  
  sounds_play_sample(DAT_00210930,adminmnu_get_dat_102ac4());
  DAT_00189530 = (undefined4)("Select slot to save");
  sprite_24492(DAT_00189538,2);
  DAT_00189534 = 3;
  *(byte *)(DAT_0018954c + 0x14) |= 4;
  return 0xfffffffe;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x108be, 129 bytes. */
void adminmnu_108be(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4,
                 undefined4 param_5)

{
  
  awayteam_32b99((int)(short)param_2,(int)(short)param_3,resmgr_entry_ptr(DAT_00189548,(int)(short)param_1));
  awayteam_update_span_bounds(param_2,param_3,param_4,param_5);
  sprite_2769f();
  cpputils_14804(1);
  write_savegame_index();
  sprite_24492(DAT_00189538,0);
  DAT_00189530 = (undefined4)("Game paused");
  return;
}

/** @brief (inferred [inf]) contains the string "Press Enter to save"
 *  @note DOS VA 0x1093f, 1326 bytes. */
/** Click coordinates passed to the administration window callback. */
struct AdminClick {
  char reserved_00[12];
  int x;
  int y;
};

/** Save-slot hit bounds and click state for the administration menu. */
struct AdminMenuClickFrame {
  int saved_volume;
  int slot_selected;
  undefined4 result;
  AdminClick *mouse;
  int slot;
  int row_top;
  int row_bottom;
};

/** Handle save-slot, confirmation, and volume clicks in the administration menu.
 *  @note DOS VA 0x1093f, 1351 bytes. */
undefined4 adminmnu_handle_panel_click(int window, char *event, int event_data)
{
  AdminMenuClickFrame frame;

  frame.mouse = (AdminClick *)event_data;
  switch (DAT_00189534) {
  case 3:
    DAT_00189530 = (undefined4)("Press Enter to save");
    *(byte *)(DAT_0018954c + 0x14) |= 4;
    /* Fall through to the save-slot selection handler. */
  case 1:
    sounds_play_sample(DAT_00210924,adminmnu_get_dat_102ac4());
    if (*event == '\x03') {
      frame.slot_selected = 0;
      for (frame.slot = 0; frame.slot < 9; ++frame.slot) {
        frame.row_top = (*(int *)(window + 0x20) >> 16) + 0x12 + frame.slot * 0x15;
        frame.row_bottom = (*(int *)(window + 0x20) >> 16) + 0x12 + (frame.slot + 1) * 0x15;
        if (frame.row_top < frame.mouse->y && frame.row_bottom > frame.mouse->y) {
          DAT_0018952c = frame.slot;
          *(byte *)(DAT_00189538 + 0x14) |= 4;
          newwins_1b2e2(DAT_00189538,4,DAT_00189538 + 0x20,1);
          frame.slot_selected = 1;
          if (DAT_00189534 == '\x01') {
            DAT_00189534 = '\x02';
          }
        }
      }
      if ((((frame.slot_selected == 0) && (0x112 < frame.mouse->x)) && (frame.mouse->x < 0x16c)) && ((0x10d < frame.mouse->y && (frame.mouse->y < 0x180)))) {
        DAT_00189534 = '\0';
        adminmnu_108be(0x19,0x112,0x10d,0x16c,0x180);
      }
    }
    break;
  case 5:
    sounds_play_sample(DAT_00210924,adminmnu_get_dat_102ac4());
    if (*event == '\x03') {
      if (((0xbc < frame.mouse->x) && (frame.mouse->x < 0x11a)) && ((0xa8 < frame.mouse->y && (frame.mouse->y < 0xb9)))) {
        awayteam_32b99(0xbc,0xa8,resmgr_entry_ptr(DAT_00189548,0x1b));
        awayteam_update_span_bounds(0xbc,0xa8,0x11a,0xb9);
        frame.result = load_savegame(0xffffffff);
        goto finish;
      }
      if ((((0x165 < frame.mouse->x) && (frame.mouse->x < 0x1c7)) && (0xa8 < frame.mouse->y)) && (frame.mouse->y < 0xb9)) {
        DAT_00189534 = '\0';
        adminmnu_108be(0x1a,0x165,0xa8,0x1c7,0xb9);
      }
    }
    break;
  case 6:
    sounds_play_sample(DAT_00210924,adminmnu_get_dat_102ac4());
    if (*event == '\x03') {
      if ((((0xbc < frame.mouse->x) && (frame.mouse->x < 0x11a)) && (0xa8 < frame.mouse->y)) && (frame.mouse->y < 0xb9)) {
        awayteam_32b99(0xbc,0xa8,resmgr_entry_ptr(DAT_00189548,0x1b));
        awayteam_update_span_bounds(0xbc,0xa8,0x11a,0xb9);
        sprite_2769f();
        cpputils_14804(1);
        g_vmstate->world = 0;
        g_vmstate->screen = 0xfe;
        g_vmstate->f_28 = 0x20;
        frame.result = 0x20fe;
        goto finish;
      }
      if (((0x165 < frame.mouse->x) && (frame.mouse->x < 0x1c7)) && ((0xa8 < frame.mouse->y && (frame.mouse->y < 0xb9)))) {
        DAT_00189534 = '\0';
        adminmnu_108be(0x1a,0x165,0xa8,0x1c7,0xb9);
      }
    }
    break;
  case 4:
    if (frame.mouse->x > 0x14e && frame.mouse->x < 0x1cd && frame.mouse->y > 0x51 && frame.mouse->y < 0xf3) {
      DAT_00102ac0 = ((0xf3 - frame.mouse->y + 1) * 0x7fff) / 0xa2;
      if ((int)DAT_00102ac0 < 800) {
        DAT_00102ac0 = 0;
      }
      frame.saved_volume = DAT_00102ac4;
      DAT_00102ac4 = DAT_00102ac0;
      sounds_play_sample(DAT_00210924, adminmnu_get_dat_102ac4());
      DAT_00102ac4 = frame.saved_volume;
    }
    else if (frame.mouse->x > 0xb0 && frame.mouse->x < 0x12e && frame.mouse->y > 0x51 && frame.mouse->y < 0xf3) {
      DAT_00102ac4 = ((0xf3 - frame.mouse->y + 1) * 0x7fff) / 0xa2;
      if ((int)DAT_00102ac4 < 800) {
        DAT_00102ac4 = 0;
      }
      else {
        DAT_0018955a = 1;
      }
      sounds_play_sample(DAT_00210924, adminmnu_get_dat_102ac4());
      mono_print("%d\n", DAT_00102ac4);
    }
    *(byte *)(DAT_0018954c + 0x14) |= 4;
    DAT_00189535 = 1;
    break;
  }
  frame.result = 0xfffffffe;
finish:
  return frame.result;
}

#define DAT_00189530 (*(Doab **)&DAT_00189530)
/** @brief (not yet identified)
 *  @note DOS VA 0x10e86, 217 bytes. */
undefined4 adminmnu_10e86(int param_1)

{
  size_t sVar1;
  uint uVar2;
  
  awayteam_save_draw_state();
  awayteam_select_font(3);
  if (DAT_00189530 != 0) {
    sVar1 = strlen(&DAT_00189530->field0_0x0);
    uVar2 = awayteam_33d30(DAT_00189530,sVar1);
    awayteam_33e06((*(int *)(param_1 + 0x1e) >> 0x10) + (int)(((*(int *)(param_1 + 0x22) >> 0x10) - (*(int *)(param_1 + 0x1e) >> 0x10)) - uVar2) / 2,(*(int *)(param_1 + 0x20) >> 0x10) + 5,DAT_00189530);
    awayteam_update_span_bounds (*(int *)(param_1 + 0x1e) >> 0x10,*(int *)(param_1 + 0x20) >> 0x10, *(int *)(param_1 + 0x22) >> 0x10,*(int *)(param_1 + 0x24) >> 0x10);
  }
  awayteam_restore_draw_state();
  return 0xffffffff;
}
#undef DAT_00189530

/** @brief (not yet identified)
 *  @note DOS VA 0x10f5f, 1083 bytes. */
undefined4 adminmnu_10f5f(int param_1)

{
  int iVar2;
  int local_68;
  int local_64;
  int local_60;
  signed char local_4c [36];
  int local_28;
  int *local_24;
  short *local_20;
  int local_1c;
  int local_18;
  byte local_14;
  
  local_18 = 0;
  local_14 = DAT_00189534;
  if (DAT_00189534 != (undefined1)0) {
    if (DAT_00189534 < 4) {
      for (local_28 = 0; local_28 < 9; local_28 = local_28 + 1) {
        strcpy(local_4c,(char *)(&g_savegame_index)[local_28]);
        if ((local_28 == DAT_0018952c) && (DAT_00189534 != (undefined1)1)) {
          awayteam_select_font(3);
          if (DAT_00189534 == (undefined1)2) {
            if (local_28 == 8) {
              local_24 = (int *)resmgr_entry_ptr(DAT_00189548,5);
            }
            else {
              local_24 = (int *)resmgr_entry_ptr(DAT_00189548,3);
            }
          }
          else if (DAT_00189534 == (undefined1)3) {
            if (local_28 == 8) {
              local_24 = (int *)resmgr_entry_ptr(DAT_00189548,4);
            }
            else {
              local_24 = (int *)resmgr_entry_ptr(DAT_00189548,2);
            }
            strcat(local_4c,"_  ");
          }
          local_20 = (short *)((*(int *)(DAT_0018954c + 0x20) >> 0x10) + 0xf + local_28 * 0x15);
          local_1c = (*(int *)(DAT_0018954c + 0x20) >> 0x10) + 0xf + (local_28 + 1) * 0x15;
          awayteam_329bc((int)(short)*local_24 / 2 + (*(int *)(DAT_0018954c + 0x1e) >> 0x10) + -9, (int)local_20 + ((*local_24 >> 0x10) - (*local_24 >> 0x1f) >> 1) + -6, local_24);
          awayteam_update_span_bounds ((*(int *)(DAT_0018954c + 0x1e) >> 0x10) + -10,local_20 + -2, (*(int *)(DAT_0018954c + 0x22) >> 0x10) + 10,local_1c + 10);
          if (DAT_00189534 == (undefined1)2) {
            awayteam_33e06((*(int *)(param_1 + 0x1e) >> 0x10) + 2, (local_28 + 1) * 0x15 + (*(int *)(param_1 + 0x20) >> 0x10),(Menu *)local_4c );
            DAT_00189534 = 0;
            local_18 = 1;
          }
        }
        awayteam_33e06((*(int *)(param_1 + 0x1e) >> 0x10) + 2, (local_28 + 1) * 0x15 + (*(int *)(param_1 + 0x20) >> 0x10),(Menu *)local_4c);
        awayteam_select_font(2);
      }
      if (local_18 != 0) {
        sprite_2769f();
        cpputils_14804(1);
        return load_savegame(DAT_0018952c);
      }
    }
    else if (DAT_00189534 == (undefined1)4) {
      awayteam_32b99((*(int *)(DAT_00189538 + 0x1e) >> 0x10) + 0x22, (*(int *)(DAT_00189538 + 0x20) >> 0x10) + 0x141,resmgr_entry_ptr(DAT_00189548,0x16));
      awayteam_update_span_bounds ((*(int *)(DAT_00189538 + 0x1e) >> 0x10) + 0x22, (*(int *)(DAT_00189538 + 0x20) >> 0x10) + 0x141, (*(int *)(DAT_00189538 + 0x1e) >> 0x10) + 0xb0, (*(int *)(DAT_00189538 + 0x20) >> 0x10) + 0x16b);
      iVar2 = DAT_00102ac4 * 0xa2;
      for (local_60 = 0xed; 0x50 < local_60; local_60 = local_60 + -6) {
        if (local_60 < 0xf0 - iVar2 / 0x7fff) {
          local_64 = resmgr_entry_ptr(DAT_00189548,0x17);
        }
        else {
          local_64 = resmgr_entry_ptr(DAT_00189548,0x18);
        }
        awayteam_32b99(0xb0,local_60,local_64);
        if (local_60 < 0xf0 - (DAT_00102ac0 * 0xa2) / 0x7fff) {
          local_68 = resmgr_entry_ptr(DAT_00189548,0x17);
        }
        else {
          local_68 = resmgr_entry_ptr(DAT_00189548,0x18);
        }
        awayteam_32b99(0x14e,local_60,local_68);
      }
      awayteam_update_span_bounds(0xb0,0x51,0x1cd,0xf3);
    }
  }
  return 0xffffffff;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x1139a, 612 bytes. */
undefined4 adminmnu_1139a(void)

{
  int local_30 [6];
  int local_18;
  
  local_30[0] = resmgr_entry_ptr(DAT_00189548,0x12);
  local_30[1] = resmgr_entry_ptr(DAT_00189548,0x13);
  local_30[2] = resmgr_entry_ptr(DAT_00189548,0x14);
  local_30[3] = 0;
  for (local_30[4] = 10; -1 < local_30[4]; local_30[4] = local_30[4] + -1) {
    local_30[5] = (*(int *)(DAT_00189538 + 0x1e) >> 0x10) + 0x2d + local_30[4] * 0xd;
    local_18 = (*(int *)(DAT_00189538 + 0x20) >> 0x10) + 0xe;
    awayteam_32b99(local_30[5],local_18,local_30[*(int *)(&DAT_001894e9 + local_30[4]) >> 0x18]);
    awayteam_update_span_bounds(local_30[5] + -0x1a,local_18,local_30[5] + 0xd,local_18 + 0x1a);
    if ((&DAT_001894ec)[local_30[4]] != '\0') {
      (&DAT_001894ec)[local_30[4]] = (&DAT_001894ec)[local_30[4]] + -1;
      if ((((&DAT_001894ec)[local_30[4]] != '\0') && (DAT_00102a5c != 0)) && ((local_30[4] + 1 < 0xb || (local_30[4] == 0)))) {
        *(undefined1 *)(local_30[4] + 0x1894ed) = 2;
      }
      local_30[3] = 1;
    }
    else {
      if (DAT_00102a5c == 0) {
        (&DAT_001894ec)[local_30[4]] = 2;
      }
    }
  }
  if (local_30[3] == 0) {
    DAT_001894ec = 2;
  }
  local_30[3] = 0;
  for (local_30[4] = 0xd; -1 < local_30[4]; local_30[4] = local_30[4] + -1) {
    local_30[5] = (*(int *)(DAT_00189538 + 0x1e) >> 0x10) + 0xc1 + local_30[4] * 0xd;
    local_18 = (*(int *)(DAT_00189538 + 0x20) >> 0x10) + 0x183;
    awayteam_32b99(local_30[5],local_18, local_30[*(int *)((int)&DAT_001894f2 + local_30[4] + 3) >> 0x18]);
    awayteam_update_span_bounds(local_30[5] + -0x1a,local_18,local_30[5] + 0xd,local_18 + 0x1a);
    if ((&DAT_001894f8)[local_30[4]] != '\0') {
      (&DAT_001894f8)[local_30[4]] = (&DAT_001894f8)[local_30[4]] + -1;
      if ((((&DAT_001894f8)[local_30[4]] != '\0') && (DAT_00102a5c != 0)) && ((local_30[4] + 1 < 0xe || (local_30[4] == 0)))) {
        *(undefined1 *)(local_30[4] + 0x1894f9) = 2;
      }
      local_30[3] = 1;
    }
    else {
      if (DAT_00102a5c == 0) {
        (&DAT_001894f8)[local_30[4]] = 2;
      }
    }
  }
  if (local_30[3] == 0) {
    DAT_001894f8 = 2;
  }
  return 0xffffffff;
}

#ifndef HAVE_NEW_newwins_1ae45_38
#define HAVE_NEW_newwins_1ae45_38 1
struct NEW_newwins_1ae45_38 { char pad[56]; NEW_newwins_1ae45_38(...); };
#endif
#ifndef HAVE_NEW_newwins_1c959_4c
#define HAVE_NEW_newwins_1c959_4c 1
struct NEW_newwins_1c959_4c { char pad[76]; NEW_newwins_1c959_4c(...); };
#endif
void adminmnu_115fe(undefined4 param_1,int param_2)

{
  int *local_a8;
  int *local_a0;
  undefined1 local_84 [12];
  undefined4 local_78;
  code *local_74;
  int local_70;
  int local_6c;
  int *local_68;
  void *local_44;
  void *local_40;
  void *local_3c;
  void *local_38;
  
  local_68 = (int *)new("..\\main\\adminmnu.cpp",0x33a) NEW_newwins_1ae45_38(param_1,0x2d,0xfd,0x93,0x10f,0);
  local_84[0] = 3;
  local_78 = 0;
  local_74 = (code *)(adminmnu_select_game_load);
  newwins_add_item(local_68,local_84);
  if (param_2 != 0) {
    local_68 = (int *)new("..\\main\\adminmnu.cpp",0x33e) NEW_newwins_1ae45_38(param_1,0x10f,0xfe,0x174,0x10f,0);
    local_84[0] = 3;
    local_78 = 0;
    local_74 = (code *)(adminmnu_select_slot_save);
    newwins_add_item(local_68,local_84);
  }
  local_68 = (int *)new("..\\main\\adminmnu.cpp",0x342) NEW_newwins_1ae45_38(param_1,0x2d,0x11c,0x92,0x12d,0);
  local_84[0] = 3;
  local_78 = 0;
  local_74 = (code *)(adminmnu_start_new_game);
  newwins_add_item(local_68,local_84);
  local_68 = (int *)new("..\\main\\adminmnu.cpp",0x345) NEW_newwins_1ae45_38(param_1,0x111,0x11c,0x176,0x12d,0);
  local_84[0] = 3;
  local_78 = 0;
  local_74 = (code *)(adminmnu_quit_game);
  newwins_add_item(local_68,local_84);
  local_68 = (int *)new("..\\main\\adminmnu.cpp",0x348) NEW_newwins_1ae45_38(param_1,0x22,0x141,0xb0,0x16b,0);
  local_84[0] = 3;
  local_78 = 0;
  local_74 = (code *)(adminmnu_select_sound_volume);
  newwins_add_item(local_68,local_84);
  if (!!(DAT_00102abc)) {
    local_70 = resmgr_entry_ptr(DAT_00189548,0xe);
    local_6c = resmgr_entry_ptr(DAT_00189548,0xf);
  }
  else {
    local_70 = resmgr_entry_ptr(DAT_00189548,0xc);
    local_6c = resmgr_entry_ptr(DAT_00189548,0xd);
  }
  local_44 = util_alloc_zeroed(0x4c,"..\\main\\adminmnu.cpp",0x355);
  local_40 = local_44;
  if (local_44 != (void *)0x0) {
    local_a0 = newwins_1c959(local_44,param_1,0x22,0x171,0xb0,0x19b,local_70,local_6c,0,adminmnu_104bd) ;
  }
  else {
    local_a0 = (int *)0x0;
  }
  DAT_0018953c = (undefined1)(local_a0);
  if (g_difficulty == 0) {
    local_70 = resmgr_entry_ptr(DAT_00189548,6);
    local_6c = resmgr_entry_ptr(DAT_00189548,7);
  }
  else if (g_difficulty < 2) {
    local_70 = resmgr_entry_ptr(DAT_00189548,8);
    local_6c = resmgr_entry_ptr(DAT_00189548,9);
  }
  else {
    local_70 = resmgr_entry_ptr(DAT_00189548,10);
    local_6c = resmgr_entry_ptr(DAT_00189548,0xb);
  }
  local_3c = util_alloc_zeroed(0x4c,"..\\main\\adminmnu.cpp",0x367);
  local_38 = local_3c;
  if (local_3c != (void *)0x0) {
    local_a8 = newwins_1c959(local_38,param_1,0xb8,0x142,0x180,0x16d,local_70,local_6c,resmgr_entry_ptr(DAT_00189548,0x1c),adminmnu_10593);
  }
  else {
    local_a8 = (int *)0x0;
  }
  DAT_00189540 = (undefined4)(local_a8);
  if ((g_vmstate->awayTeam != (void *)0x0) || (g_vmstate->stunnedCrew != (void *)0x0)) {
    *(byte *)((char *)local_a8 + 0x15) |= 0x10;
  }
  if (param_2 != 0) {
    DAT_00189544 = (undefined1)new("..\\main\\adminmnu.cpp",0x36e) NEW_newwins_1c959_4c(param_1,0x108,0x1ae,0x180,0x1d7,resmgr_entry_ptr(DAT_00189548,0x10),resmgr_entry_ptr(DAT_00189548,0x11),0,adminmnu_106be);
  }
  else {
    DAT_00189544 = (undefined1)((int *)0x0);
  }
  DAT_0018954c = (undefined4)new("..\\main\\adminmnu.cpp",0x377) NEW_newwins_1ae45_38(param_1,0x3e,0x28,0x166,0xf5,0);
  local_84[0] = 8;
  local_78 = 0;
  local_74 = (code *)(adminmnu_10f5f);
  newwins_add_item(DAT_0018954c,local_84);
  local_84[0] = 3;
  local_78 = 0;
  local_74 = (code *)(adminmnu_handle_panel_click);
  newwins_add_item(DAT_0018954c,local_84);
  local_84[0] = 1;
  local_78 = 0;
  local_74 = (code *)(adminmnu_handle_panel_click);
  newwins_add_item(DAT_0018954c,local_84);
  *(ushort *)(DAT_0018954c + 5) |= 0x404;
  local_68 = (int *)new("..\\main\\adminmnu.cpp",0x37d) NEW_newwins_1ae45_38(param_1,0xa6,0x10c,0x101,0x11d,0);
  local_84[0] = 3;
  local_78 = 0;
  local_74 = (code *)(adminmnu_handle_panel_click);
  newwins_add_item(local_68,local_84);
  DAT_00189550 = (undefined4)new("..\\main\\adminmnu.cpp",0x380) NEW_newwins_1ae45_38(param_1,5,5,10,10,0);
  *(byte *)((char *)DAT_00189550 + 0x15) |= 4;
  local_84[0] = 8;
  local_78 = 0;
  local_74 = (code *)(adminmnu_1139a);
  newwins_add_item(DAT_00189550,local_84);
  local_68 = (int *)new("..\\main\\adminmnu.cpp",900) NEW_newwins_1ae45_38(param_1,0xd8,0x15,0x178,0x25,0);
  *(byte *)((char *)local_68 + 0x15) |= 4;
  local_84[0] = 8;
  local_78 = 0;
  local_74 = (code *)(adminmnu_10e86);
  newwins_add_item(local_68,local_84);
  return;
}

undefined4 adminmnu_11e06(void)

{
  if (DAT_001894e8 < g_game_clock) {
    DAT_001894e8 = g_game_clock + 0x14;
    *(byte *)(DAT_00189550 + 0x14) |= 4;
  }
  return 0xfffffffe;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x11e46, 451 bytes. */
undefined4 adminmnu_11e46(undefined4 param_1,undefined4 param_2,byte *param_3)

{
  int iVar1;
  byte local_14 [4];
  
  iVar1 = DAT_0018952c;
  local_14[0] = *param_3;
  local_14[1] = 0;
  if (local_14[0] == 0x1b) {
    return 0;
  }
  if (DAT_00189534 != '\x03') {
    return 0xfffffffe;
  }
  if (local_14[0] == 8) {
    if (*(signed char *)(&g_savegame_index)[DAT_0018952c] != '\0') {
      *(undefined1 *)(strlen((char *)(&g_savegame_index)[DAT_0018952c]) + (&g_savegame_index)[iVar1] + -1) = 0;
    }
  }
  else {
    if (local_14[0] == 0xd) {
      write_savegame(DAT_0018952c);
      return 0;
    }
    if (strlen((char *)(&g_savegame_index)[DAT_0018952c]) < 0x1e) {
      if (((int)awayteam_33d30((Menu *)(&g_savegame_index)[DAT_0018952c],strlen((char *)(&g_savegame_index)[DAT_0018952c])) <= 0x100) && (((&DAT_00102880)[(byte)(local_14[0] + 1)] & 8) != 0)) {
        if (local_14[0] < 0x5e) {
          if ((0x5a < local_14[0]) || (local_14[0] == 0x40)) goto LAB_00011ff3;
        }
        else {
          if (local_14[0] <= 0x5e) goto LAB_00011ff3;
          if (local_14[0] < 0x7c) {
            if ((0x5f < local_14[0]) && ((local_14[0] < 0x61 || (local_14[0] == 0x7b)))) goto LAB_00011ff3;
          }
          else if ((local_14[0] < 0x7d) || ((local_14[0] < 0x7e || (local_14[0] == 0x7e)))) goto LAB_00011ff3;
        }
        strcat((char *)(&g_savegame_index)[DAT_0018952c],(char *)local_14);
      }
    }
  }
LAB_00011ff3:
  *(byte *)(DAT_0018954c + 0x14) |= 4;
  return 0xfffffffe;
}

#ifndef HAVE_NEW_sprite_23ce6_b8
#define HAVE_NEW_sprite_23ce6_b8 1
struct NEW_sprite_23ce6_b8 { char pad[184]; NEW_sprite_23ce6_b8(...); };
#endif
#ifndef HAVE_NEW_resmgr_21aa9_10
#define HAVE_NEW_resmgr_21aa9_10 1
struct NEW_resmgr_21aa9_10 { char pad[16]; NEW_resmgr_21aa9_10(...); };
#endif
uint adminmnu_title(undefined4 param_1)

{
  int iVar2;
  undefined1 local_174 [12];
  undefined4 local_168;
  code *local_164;
  undefined1 local_158 [284];
  int local_3c;
  Menu *local_38;
  int local_34;
  int local_30;
  uint local_1c;
  int local_18;
  int *local_14;
  
  DAT_00189535 = '\0';
  DAT_001894e8 = 0;
  local_38 = (Menu *)sound_load_sample("rgcd.mac",0,0);
  if (local_38 != (Menu *)0x0) {
    sounds_play_sample(local_38,adminmnu_get_dat_102ac4());
  }
  for (local_3c = 0; local_3c < 9; local_3c = local_3c + 1) {
    runtime_b0b03(local_158 + local_3c * 0x1f,"Save Game %d",local_3c + 1);
  }
  for (local_3c = 0; local_3c < 9; local_3c = local_3c + 1) {
    (&g_savegame_index)[local_3c] = (undefined4)(local_158 + local_3c * 0x1f);
  }
  write_savegame_index();
  DAT_00189530 = (undefined4)("Game paused");
  DAT_00189538 = (undefined4)new("..\\main\\adminmnu.cpp",0x3f0) NEW_sprite_23ce6_b8("adminmnu.spr",1);
  DAT_00189548 = (undefined4)new("..\\main\\adminmnu.cpp",0x3f1) NEW_resmgr_21aa9_10("adminmnu.mrg");
  adminmnu_124b8(DAT_00189538,0xfffff830);
  *(byte *)((char *)DAT_00189538 + 0x15) |= 0x28;
  awayteam_save_draw_state();
  awayteam_select_font(2);
  awayteam_set_text_colors(0x92,0);
  adminmnu_115fe(DAT_00189538,param_1);
  local_174[0] = 10;
  local_168 = 0;
  local_164 = (code *)(adminmnu_11e06);
  newwins_add_item(DAT_00189538,local_174);
  local_174[0] = 5;
  local_168 = 0;
  local_164 = (code *)(adminmnu_11e46);
  newwins_add_item(DAT_00189538,local_174);
  memset(&DAT_001894ec,0,0xb);
  DAT_001894ec = 2;
  memset(&DAT_001894f8,0,0xe);
  DAT_001894f8 = 2;
  DAT_00189534 = 0;
  DAT_0018952c = 0;
  awaycurs_cursor_stack(1);
  sounds_22ce4(0);
  local_34 = (int)(*(undefined4 *)((char *)&DAT_00189554 + 2)) >> 0x18;
  (*(undefined4 *)((char *)&DAT_00189554 + 2)) = (*(undefined4 *)((char *)&DAT_00189554 + 2)) & 0xffffff;
  local_30 = g_game_clock;
  local_1c = newwins_run_window_events(DAT_00189538,1);
  if ((local_1c & 0xff00) == 0) {
    iVar2 = g_game_clock - local_30;
    g_game_clock = local_30;
    sprite_2754c(&DAT_0020fa10,iVar2);
    (*(undefined4 *)((char *)&DAT_00189554 + 2)) = CONCAT13((undefined1)local_34,(*(undefined4 *)((char *)&DAT_00189554 + 2)));
    if ((local_1c & 0xff) != 0xfe) {
      sounds_22ce4(1);
    }
  }
  else {
    DAT_0020fd85 = 1;
    DAT_0020fd86 = 0;
    DAT_0020fd87 = 1;
    (*(undefined4 *)((char *)&DAT_00189554 + 2)) = CONCAT13((undefined1)local_34,(*(undefined4 *)((char *)&DAT_00189554 + 2)));
    sounds_load_ambient_track((char *)(&DAT_000f0390),0,0,0x3fff);
    sounds_22ce4(1);
  }
  awaycurs_cursor_stack(0);
  awayteam_restore_draw_state();
  if (local_38 != (Menu *)0x0) {
    sound_free_sample(local_38);
  }
  *(byte *)((char *)DAT_00189538 + 0x15) &= 0xdf;
  newwins_1b2e2(DAT_00189538,4,DAT_00189538 + 8,1);
  for (local_3c = 0; local_3c < 3; local_3c = local_3c + 1) {
    if ((*(int *)(&DAT_0018953c + local_3c * 4) != 0) && (*(int *)(&DAT_0018953c + local_3c * 4) != 0)) {
      util_free((Menu *)newwins_1cad6(*(int *)(&DAT_0018953c + local_3c * 4),0));
    }
  }
  local_18 = DAT_00189548;
  if (DAT_00189548 != 0) {
    util_free((Menu *)resmgr_free_entry_data(DAT_00189548,0));
  }
  local_14 = (int *)(DAT_00189538);
  if (DAT_00189538 != 0) {
    util_free((Menu *)sprite_destroy(DAT_00189538,0));
  }
  DAT_00189538 = (undefined4)((int *)0x0);
  if (!!(DAT_00189535)) {
    config_stdio_failure();
  }
  do {
  } while (key_read_scancode() != 0);
  return local_1c;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x193484.
 *  @note DOS VA 0x124b8, 33 bytes. */
void adminmnu_124b8(int param_1,undefined4 param_2)

{
  *(undefined4 *)(param_1 + 0x10) = param_2;
  DAT_0018aa59 = DAT_0018aa59 | 0x40;
  return;
}

/** @brief (inferred [inf]) contains the string "[dec] trivial body: return DAT_00102ac4"
 *  @note DOS VA 0x124dc, 30 bytes. */
undefined4 adminmnu_get_dat_102ac4(void)

{
  return DAT_00102ac4;
}
