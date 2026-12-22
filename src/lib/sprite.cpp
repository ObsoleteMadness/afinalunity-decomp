/** @file sprite.cpp
 *  @brief Hand-merged sprite routines.
 */

#include "platform.h"
#include "types.h"

class Menu;
void util_free(Menu *memory);

/** @brief Discard the sprite's active movement path.
 *  @note DOS 0x24d94 [asm], Mac 0x19450c [dec].
 */
void sprite_24d94(int sprite)
{
    if (*(Menu **)(sprite + 0xb0) != 0) {
        util_free(*(Menu **)(*(int *)(sprite + 0xb0) + 0x10));
        util_free(*(Menu **)(sprite + 0xb0));
        *(Menu **)(sprite + 0xb0) = 0;
    }
}

#define NOPROTO_sprite_23c9f
#define NOPROTO_sprite_24ed4
#define NOPROTO_dbgmenu_tools_start_frame_grabs
#define NOPROTO_sprite_2767d
#define NOPROTO_sprite_2768e
#define NOPROTO_sprite_2769f
#define NOPROTO_sprite_sprite_lst
#define NOPROTO_sprite_26358
#define NOPROTO_sprite_276b5

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
int crt_rand(...);
int runtime_b2860(...);
#include "win_handler.h"

/** Framebuffer width in pixels (used for the clip span in result_general/result_ship). [asm] Was Ghidra DAT_00105340 (DOS 0x105340). */
#define g_screen_width (DAT_00105340)

/** Main screen window record pumped by newwins_run_window_events (boot legal screen, energize effect, ...). [inf] Was Ghidra DAT_0018aa44 (DOS 0x18aa44). */
#define g_main_window (DAT_0018aa44)

/** Loaded SPRITE.LST resource (first dword = entry count). [dec] Was Ghidra DAT_0020fa04 (DOS 0x20fa04). */
#define g_sprite_lst (DAT_0020fa04)

/** Number of sprite names in SPRITE.LST. [dec] Was Ghidra DAT_0020fa08 (DOS 0x20fa08). */
#define g_sprite_name_count (DAT_0020fa08)

/** Allocated table of sprite file name pointers ("SprName"). [dec] Was Ghidra DAT_0020fa0c (DOS 0x20fa0c). */
#define g_sprite_name_table (DAT_0020fa0c)

/** Head of the active sprite chain (stored at sprite +0xb4). [inf] Was Ghidra DAT_0020fa18 (DOS 0x20fa18). */
#define g_sprite_head (DAT_0020fa18)

/** Set while sprite_update_all runs so destroys are deferred. [inf] Was Ghidra DAT_0020fa14 (DOS 0x20fa14). */
#define g_sprite_update_deferred (DAT_0020fa14)

/** Scratch buffer for the sprite file name (name + ".SPR"). [dec] Was Ghidra DAT_0020f9e8 (DOS 0x20f9e8). */
#define g_sprite_path_buf (DAT_0020f9e8)

/** Non-zero when sprite scripts may run (tested in sprite_run_script). [inf] Was Ghidra DAT_00189538 (DOS 0x189538). */
#define g_sprite_script_enabled (DAT_00189538)

/** Re-entrancy flag of sprite_update_all. [inf] Was Ghidra DAT_0020f9fc (DOS 0x20f9fc). */
#define g_sprite_update_busy (DAT_0020f9fc)

/** Update pass counter in sprite_update_all, capped at 0x40. [inf] Was Ghidra DAT_0020fa00 (DOS 0x20fa00). */
#define g_sprite_update_depth (DAT_0020fa00)
void sprite_23c9f(void);
void sprite_24ed4(void);
void dbgmenu_tools_start_frame_grabs(void);
void sprite_2767d(void);
void sprite_2768e(void);
void sprite_2769f(void);

int runtime_b290c(...);
void sprite_sprite_lst(void);
undefined4 sprite_26358(undefined4 param_1,int param_2);
void sprite_276b5(void);

/** Loaded SPRITE.LST resource (first dword = entry count). [dec] Was Ghidra DAT_0020fa04 (DOS 0x20fa04). */
#define DAT_0020fa04 (*(int **)&DAT_0020fa04)

void sprite_sprite_lst(void)

{
  int *local_18;
  int local_14;

  g_sprite_lst = (int *)((undefined4)((int *)resmgr_2160c("SPRITE.LST",(SCRIPT *)fvfaudio_16894())));
  local_18 = (int *)(g_sprite_lst + 1);
  g_sprite_name_count = *g_sprite_lst;
  g_sprite_name_table = (undefined4)(_ncalloc(g_sprite_name_count << 2,"SprName","..\\lib\\sprite.cpp",0x3d));
  if (g_sprite_name_table == 0) {
    sttng_fatal_error(6,"SpriteFileName",g_sprite_name_count << 2);
  }
  for (local_14 = 0; local_14 < g_sprite_name_count; local_14 = local_14 + 1) {
    *(int **)((int)g_sprite_name_table + local_14 * 4) = local_18;
    local_18 = (int *)((int)local_18 + strlen(*(char **)((int)g_sprite_name_table + local_14 * 4)) + 1);
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x23c9f, 71 bytes. */
void sprite_23c9f(void)

{
  if (g_sprite_name_table != 0) {
    sprite_free(g_sprite_name_table,"..\\lib\\sprite.cpp",0x4f);
  }
  if (g_sprite_lst != 0) {
    resmgr_free(g_sprite_lst);
  }
  return;
}

int * sprite_23ce6(int *param_1,int param_2,undefined4 param_3)

{
  int *piVar1;
  WinHandler paint_handler = {0};
  int local_24;
  int *local_20;
  int local_1c;
  int local_18;
  undefined4 *local_14;
  
  param_1 = newwins_window_init(param_1,&g_main_window,0,0,0,0,param_3);
  local_14 = (undefined4 *)(&param_1);
  local_18 = (int)g_sprite_head;
  piVar1 = param_1;
  param_1[0x2d] = (int)g_sprite_head;
  g_sprite_head = (undefined4)(piVar1);
  param_1[0xe] = 1;
  *(undefined2 *)(param_1 + 0x14) = 0x140;
  *(undefined2 *)((char *)param_1 + 0x52) = 0xf0;
  *(undefined2 *)(param_1 + 0x1c) = 0;
  *(undefined2 *)((char *)param_1 + 0x72) = 0;
  *(undefined2 *)(param_1 + 0x19) = 0;
  *(undefined2 *)((char *)param_1 + 0x66) = 0;
  param_1[0xf] = 0;
  adminmnu_set_layer(param_1,0);
  param_1[0x29] = 0;
  param_1[0x26] = 0;
  param_1[0x28] = 0;
  param_1[0x2c] = 0;
  param_1[0x16] = 0;
  param_1[0x21] = 0;
  param_1[0x17] = 0;
  param_1[0x18] = 0;
  if (param_2 != 0) {
    param_1[0x10] = resmgr_2160c(param_2,(SCRIPT *)&local_1c);
    param_1[0x12] = local_1c + param_1[0x10];
    local_20 = (int *)param_1[0x10];
    if (*local_20 != 0x53505254) {
      sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
    }
    piVar1 = local_20 + 3;
    param_1[0x22] = 0;
    param_1[0x25] = 0;
    if (*piVar1 == 0x4c495354) {
      piVar1 = local_20 + 6;
      param_1[0x25] = local_20[5];
      param_1[0x22] = (int)piVar1;
      param_1[0x11] = (int)(piVar1 + param_1[0x25]);
      local_20 = piVar1;
    }
    else {
      param_1[0x11] = (int)piVar1;
      local_20 = piVar1;
    }
    local_24 = param_1[0x11];
    sprite_run_script(param_1);
    param_1[0x11] = local_24;
    param_1[0xe] = 1;
  }
  else {
    *(byte *)(param_1 + 0xe) |= 0x40;
  }
  param_1[0x16] = 0;
  param_1[0x23] = -1;
  param_1[0x27] = g_game_clock;
  param_1[0x24] = 0;
  *(undefined2 *)(param_1 + 0x15) = 0;
  *(undefined2 *)((char *)param_1 + 0x56) = 0;
  paint_handler.event = WIN_DRAW;
  paint_handler.arg = (long)param_1;
  paint_handler.callback = (void *)sprite_26358;
  newwins_add_item(param_1, &paint_handler);
  return param_1;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x23f6b, 186 bytes. */
void sprite_23f6b(int param_1,undefined4 param_2)

{
  int *piVar1;
  
  *(undefined4 *)(param_1 + 0x40) = param_2;
  piVar1 = *(int **)(param_1 + 0x40);
  if (*piVar1 != 0x53505254) {
    sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
  }
  *(undefined4 *)(param_1 + 0x88) = 0;
  *(undefined4 *)(param_1 + 0x94) = 0;
  if (piVar1[3] == 0x4c495354) {
    *(int *)(param_1 + 0x94) = piVar1[5];
    *(int **)(param_1 + 0x88) = piVar1 + 6;
    *(int **)(param_1 + 0x44) = piVar1 + 6 + *(int *)(param_1 + 0x94);
  }
  else {
    *(int **)(param_1 + 0x44) = piVar1 + 3;
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x24025, 107 bytes. */
void sprite_24025(int param_1,int param_2)

{
  *(undefined4 *)(param_1 + 0x40) = *(undefined4 *)(param_2 + 0x40);
  *(undefined4 *)(param_1 + 0x48) = *(undefined4 *)(param_2 + 0x48);
  *(undefined4 *)(param_1 + 0x88) = *(undefined4 *)(param_2 + 0x88);
  *(undefined4 *)(param_1 + 0x94) = *(undefined4 *)(param_2 + 0x94);
  *(undefined4 *)(param_1 + 0x8c) = *(undefined4 *)(param_2 + 0x8c);
  *(undefined4 *)(param_1 + 0x44) = *(undefined4 *)(param_2 + 0x44);
  return;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x193aa8.
 *  @note DOS VA 0x24090, 98 bytes. */
void sprite_24090(int param_1)

{
  *(byte *)(param_1 + 0x38) &= 0xfe;
  newwins_mark_overlapped(param_1,4,param_1 + 0x20,1);
  *(ushort *)(param_1 + 0x14) |= 0x228;
  if (*(int *)(param_1 + 0xa0) != 0) {
    sound_stop(*(undefined4 *)(param_1 + 0xa0));
  }
  *(undefined4 *)(param_1 + 0x8c) = 0xffffffff;
  return;
}

int * sprite_destroy(int param_1,undefined4 param_2)

{
  uint local_18;
  int *local_14;

  local_18 = false;
  result_reaction_beam(param_1);
  g_sprite_update_deferred = 1;
  local_14 = (int *)(&g_sprite_head);
  do {
    if (*local_14 == 0) {
    sprite_destroy_halt:
      if (!local_18) {
        mono_print("%s\n","Couldn\'t find sprite to destroy");
        mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\lib\\sprite.cpp",0xec);
        sttng_fatal_error(0,"Couldn\'t find sprite to destroy",config_error_exit_code());
      }
      if (*(int *)(param_1 + 0xa0) != 0) {
        sound_free_sample(*(Menu **)(param_1 + 0xa0));
      }
      if ((*(unsigned *)(param_1 + 0x38) & 0x40) == 0) {
        resmgr_free(*(Menu **)(param_1 + 0x40));
      }
      if (*(int *)(param_1 + 0x5c) != 0) {
        sprite_free(*(undefined4 *)(param_1 + 0x5c),"..\\lib\\sprite.cpp",0xf6);
      }
      return newwins_window_destroy(param_1,1);
    }
    if (*local_14 == param_1) {
      local_18 = true;
      *local_14 = *(int *)(*local_14 + 0xb4);
      goto sprite_destroy_halt;
    }
    local_14 = (int *)(*local_14 + 0xb4);
  } while ( true );
}

#ifndef HAVE_BLK_8
#define HAVE_BLK_8 1
struct BLK_8 { unsigned long d[2]; };
#endif
void sprite_2421e(int param_1,int param_2,int param_3,undefined4 param_4)

{
  undefined2 local_28;
  undefined2 local_24;
  short local_20;
  short local_1c;
  short local_18;
  short local_14;
  
  if ((param_2 <= 0) || (param_3 <= 0)) {
    param_2 = 0x140;
    param_3 = 0xf0;
  }
  if ((*(unsigned *)(param_1 + 0x38) & 0x10) != 0) {
    if ((*(unsigned *)(param_1 + 0x38) & 2) != 0) {
      local_18 = (short)((uint)((*(int *)(param_1 + 0x6e) >> 0x10) * *(int *)(param_1 + 0x98) + 0x80 ) >> 8);
    }
    else {
      local_18 = (short)((uint)*(undefined4 *)(param_1 + 0x6e) >> 0x10);
    }
    *(short *)(param_1 + 0x68) = (short)param_2 + local_18;
    if ((*(unsigned *)(param_1 + 0x38) & 2) != 0) {
      local_14 = (short)((uint)((*(int *)(param_1 + 0x70) >> 0x10) * *(int *)(param_1 + 0x98) + 0x80 ) >> 8);
    }
    else {
      local_14 = (short)((uint)*(undefined4 *)(param_1 + 0x70) >> 0x10);
    }
    *(short *)(param_1 + 0x6a) = (short)param_3 + local_14;
  }
  else {
    if ((*(unsigned *)(param_1 + 0x38) & 2) != 0) {
      local_1c = (short)((uint)((*(int *)(param_1 + 0x6e) >> 0x10) * *(int *)(param_1 + 0x98) + 0x80 ) >> 8);
    }
    else {
      local_1c = (short)((uint)*(undefined4 *)(param_1 + 0x6e) >> 0x10);
    }
    *(short *)(param_1 + 0x50) = (short)param_2 + local_1c;
    if ((*(unsigned *)(param_1 + 0x38) & 2) != 0) {
      local_20 = (short)((uint)((*(int *)(param_1 + 0x70) >> 0x10) * *(int *)(param_1 + 0x98) + 0x80 ) >> 8);
    }
    else {
      local_20 = (short)((uint)*(undefined4 *)(param_1 + 0x70) >> 0x10);
    }
    *(short *)(param_1 + 0x52) = (short)param_3 + local_20;
  }
  if ((*(unsigned *)(param_1 + 0x38) & 2) != 0) {
    if ((*(unsigned *)(param_1 + 0x38) & 2) != 0) {
      local_24 = (undefined2) ((uint)((*(int *)(param_1 + 0x4a) >> 0x10) * *(int *)(param_1 + 0x98) + 0x80) >> 8) ;
    }
    else {
      local_24 = (undefined2)((uint)*(undefined4 *)(param_1 + 0x4a) >> 0x10);
    }
    *(undefined2 *)(param_1 + 0x54) = local_24;
    if ((*(unsigned *)(param_1 + 0x38) & 2) != 0) {
      local_28 = (undefined2) ((uint)((*(int *)(param_1 + 0x4c) >> 0x10) * *(int *)(param_1 + 0x98) + 0x80) >> 8) ;
    }
    else {
      local_28 = (undefined2)((uint)*(undefined4 *)(param_1 + 0x4c) >> 0x10);
    }
    *(undefined2 *)(param_1 + 0x56) = local_28;
    adminmnu_set_layer(param_1,-((*(int *)(param_1 + 0x70) >> 0x10) + (*(int *)(param_1 + 0x50) >> 0x10))) ;
  }
  *(short *)(param_1 + 0x18) =
       (short)((uint)*(undefined4 *)(param_1 + 0x4e) >> 0x10) - (short)((*(int *)(param_1 + 0x52) >> 0x10) - (*(int *)(param_1 + 0x52) >> 0x1f) >> 1);
  *(short *)(param_1 + 0x1a) = *(short *)(param_1 + 0x52) - *(short *)(param_1 + 0x56);
  *(short *)(param_1 + 0x1c) = *(short *)(param_1 + 0x18) + *(short *)(param_1 + 0x54) + -1;
  *(short *)(param_1 + 0x1e) = *(short *)(param_1 + 0x52) + -1;
  *(BLK_8 *)(param_1 + 0x20) = *(BLK_8 *)(param_1 + 0x18);
  *(byte *)(param_1 + 0x14) |= 0x1c;
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x24492, 695 bytes. */
void sprite_24492(int param_1,int param_2)

{
  short local_2c;

  {
  short local_1c;
  short local_38;
  short local_14;
  short local_24;
  short local_40;

  *(undefined4 *)(param_1 + 0x90) = 0;
  if ((((-1 < param_2) && (param_2 < *(int *)(param_1 + 0x94))) && (*(int *)(*(int *)(param_1 + 0x88) + param_2 * 4) != 0)) && (*(int *)(param_1 + 0x8c) != param_2)) {
    *(byte *)(param_1 + 0x38) &= 0xdb;
    if ((*(unsigned *)(param_1 + 0x38) & 0x10) != 0) {
      if ((*(unsigned *)(param_1 + 0x38) & 2) != 0) {
        local_2c = (short)((uint)((*(int *)(param_1 + 0x6e) >> 0x10) * *(int *)(param_1 + 0x98) + 0x80) >> 8);
      }
      else {
        local_2c = (short)((uint)*(undefined4 *)(param_1 + 0x6e) >> 0x10);
      }
      *(short *)(param_1 + 0x68) = *(short *)(param_1 + 0x68) - local_2c;
      if ((*(unsigned *)(param_1 + 0x38) & 2) != 0) {
        local_24 = (short)((uint)((*(int *)(param_1 + 0x70) >> 0x10) * *(int *)(param_1 + 0x98) + 0x80) >> 8);
      }
      else {
        local_24 = (short)((uint)*(undefined4 *)(param_1 + 0x70) >> 0x10);
      }
      *(short *)(param_1 + 0x6a) = *(short *)(param_1 + 0x6a) - local_24;
      if ((*(unsigned *)(param_1 + 0x38) & 2) != 0) {
        local_1c = (short)((uint)((*(int *)(param_1 + 0x7e) >> 0x10) * *(int *)(param_1 + 0x98) + 0x80) >> 8);
      }
      else {
        local_1c = (short)((uint)*(undefined4 *)(param_1 + 0x7e) >> 0x10);
      }
      *(short *)(param_1 + 0x50) = *(short *)(param_1 + 0x50) - local_1c;
      if ((*(unsigned *)(param_1 + 0x38) & 2) != 0) {
        local_14 = (short)((uint)((*(int *)(param_1 + 0x80) >> 0x10) * *(int *)(param_1 + 0x98) + 0x80) >> 8);
      }
      else {
        local_14 = (short)((uint)*(undefined4 *)(param_1 + 0x80) >> 0x10);
      }
      *(short *)(param_1 + 0x52) = *(short *)(param_1 + 0x52) - local_14;
    }
    else {
      if ((*(unsigned *)(param_1 + 0x38) & 2) != 0) {
        local_38 = (short)((uint)((*(int *)(param_1 + 0x6e) >> 0x10) * *(int *)(param_1 + 0x98) + 0x80) >> 8);
      }
      else {
        local_38 = (short)((uint)*(undefined4 *)(param_1 + 0x6e) >> 0x10);
      }
      *(short *)(param_1 + 0x50) = *(short *)(param_1 + 0x50) - local_38;
      if ((*(unsigned *)(param_1 + 0x38) & 2) != 0) {
        local_40 = (short)((uint)((*(int *)(param_1 + 0x70) >> 0x10) * *(int *)(param_1 + 0x98) + 0x80) >> 8);
      }
      else {
        local_40 = (short)((uint)*(undefined4 *)(param_1 + 0x70) >> 0x10);
      }
      *(short *)(param_1 + 0x52) = *(short *)(param_1 + 0x52) - local_40;
    }
    *(undefined2 *)(param_1 + 0x70) = 0;
    *(undefined2 *)(param_1 + 0x72) = 0;
    if ((*(unsigned *)(param_1 + 0x38) & 1) != 0) {
      *(byte *)(param_1 + 0x14) |= 0x1c;
    }
    *(int *)(param_1 + 0x8c) = param_2;
    *(int *)(param_1 + 0x44) =
         *(int *)(param_1 + 0x88) + -0xc + *(int *)(*(int *)(param_1 + 0x88) + param_2 * 4);
    sprite_24f2f(param_1);
  }
  return;
  }
}

void sprite_24749(int param_1,int param_2)

{
  undefined2 local_18;
  undefined2 local_14;

  if (((param_2 > 0) && (param_2 < 256))) {
    *(int *)(param_1 + 0x98) = param_2;
    *(byte *)(param_1 + 0x38) |= 2;
  }
  else {
    *(byte *)(param_1 + 0x38) &= 0xfd;
  }
  if ((*(unsigned *)(param_1 + 0x38) & 2) != 0) {
    local_18 = (undefined2) ((uint)((*(int *)(param_1 + 0x4a) >> 0x10) * *(int *)(param_1 + 0x98) + 0x80) >> 8);
  }
  else {
    local_18 = (undefined2)((uint)*(undefined4 *)(param_1 + 0x4a) >> 0x10);
  }
  *(undefined2 *)(param_1 + 0x54) = local_18;
  if ((*(unsigned *)(param_1 + 0x38) & 2) != 0) {
    local_14 = (undefined2) ((uint)((*(int *)(param_1 + 0x4c) >> 0x10) * *(int *)(param_1 + 0x98) + 0x80) >> 8);
  }
  else {
    local_14 = (undefined2)((uint)*(undefined4 *)(param_1 + 0x4c) >> 0x10);
  }
  *(undefined2 *)(param_1 + 0x56) = local_14;
  return;
}

void sprite_24809(int param_1,undefined2 *param_2,undefined4 *param_3)

{
  undefined4 local_30;
  undefined4 local_2c;
  int local_28;
  Menu *local_24;
  int local_20;
  undefined2 * local_1c;
  int local_18;
  int local_14;
  
  local_1c = param_2;
  *param_2 = (short)sprite_2763c(param_1);
  local_1c[1] = (short)sprite_27618(param_1);
  if (*(int *)(param_1 + 0x34) == 0) {
    *(byte *)(param_1 + 0x14) |= 0x10;
    newwins_run_window_events(&g_main_window,5);
  }
  *param_3 = *(undefined4 *)(param_1 + 0x34);
  local_18 = (*(int *)(*(int *)(param_1 + 0x34) + 6) >> 0x10) + -1;
  local_14 = (*(int *)(*(int *)(param_1 + 0x34) + 8) >> 0x10) + -1;
  if (local_18 <= 0) {
    local_18 = 1;
  }
  if (local_14 <= 0) {
    local_14 = 1;
  }
  cpputils_fill_rect(*(int *)(*(int *)(param_1 + 0x34) + 2) >> 0x10, *(int *)(*(int *)(param_1 + 0x34) + 4) >> 0x10, (*(int *)(*(int *)(param_1 + 0x34) + 2) >> 0x10) + local_18, (*(int *)(*(int *)(param_1 + 0x34) + 4) >> 0x10) + local_14,0xd);
  if ((*(unsigned *)(param_1 + 0x38) & 8) == 0) {
    if ((*(unsigned *)(param_1 + 0x38) & 2) != 0) {
      local_20 = (*(int *)(param_1 + 0x4c) >> 0x10) * (*(int *)(param_1 + 0x4a) >> 0x10);
      local_24 = (Menu *)(_ncalloc(local_20 + 0x14,"getpic","..\\lib\\sprite.cpp",0x16a));
      if ((*(unsigned *)(param_1 + 0x38) & 0x10) != 0) {
        local_2c = *(undefined4 *)(param_1 + 0x84);
      }
      else {
        local_2c = *(undefined4 *)(param_1 + 0x58);
      }
      awayteam_333ad(*(int *)(param_1 + 0x4a) >> 0x10,*(int *)(param_1 + 0x4c) >> 0x10,local_2c,local_24 );
      awayteam_32c44(*(int *)(*(int *)(param_1 + 0x34) + 2) >> 0x10, *(int *)(*(int *)(param_1 + 0x34) + 4) >> 0x10,local_24,local_20 + 4, *(undefined4 *)(param_1 + 0x98),0,0);
      sprite_free(local_24,"..\\lib\\sprite.cpp",0x177);
    }
    else {
      if ((*(unsigned *)(param_1 + 0x38) & 0x10) != 0) {
        local_30 = *(undefined4 *)(param_1 + 0x84);
      }
      else {
        local_30 = *(undefined4 *)(param_1 + 0x58);
      }
      awayteam_337df(*(int *)(*(int *)(param_1 + 0x34) + 2) >> 0x10, *(int *)(*(int *)(param_1 + 0x34) + 4) >> 0x10, *(int *)(*(int *)(param_1 + 0x34) + 6) >> 0x10, *(int *)(*(int *)(param_1 + 0x34) + 8) >> 0x10,local_30);
    }
    awayteam_330b6(*(int *)(*(int *)(param_1 + 0x34) + 2) >> 0x10, *(int *)(*(int *)(param_1 + 0x34) + 4) >> 0x10,*(int *)(param_1 + 0x52) >> 0x10, *(int *)(param_1 + 0x54) >> 0x10,local_1c + 2,0);
  }
  screen_draw_image(*(int *)(*(int *)(param_1 + 0x34) + 2) >> 0x10, *(int *)(*(int *)(param_1 + 0x34) + 4) >> 0x10,*(int *)(param_1 + 0x34) + 8);
  *(byte *)(param_1 + 0x14) |= 0xc;
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x24ab5, 189 bytes. */
void sprite_24ab5(int param_1,undefined2 *param_2)

{
  undefined4 local_14;
  int local_18;

  if (param_2 != (undefined2 *)0x0) {
    *(undefined2 **)(param_1 + 0x58) = param_2;
    *(undefined2 *)(param_1 + 0x54) = *param_2;
    *(undefined2 *)(param_1 + 0x56) = param_2[1];
    *(undefined4 *)(param_1 + 0x4c) = *(undefined4 *)(param_1 + 0x54);
    *(byte *)(param_1 + 0x38) |= 0xc;
  }
  else {
    *(undefined4 *)(param_1 + 0x58) = 0;
    *(undefined2 *)(param_1 + 0x54) = 0;
    *(undefined2 *)(param_1 + 0x56) = 0;
    *(undefined2 *)(param_1 + 0x4c) = 0;
    *(undefined2 *)(param_1 + 0x4e) = 0;
    *(byte *)(param_1 + 0x38) &= 0xd3;
    local_14 = *(undefined4 *)(param_1 + 0x8c);
    *(undefined4 *)(param_1 + 0x8c) = 0xffffffff;
    sprite_24492(param_1,local_14);
  }
  *(byte *)(param_1 + 0x14) |= 0xc;
  return;
}

void sprite_24b72(int param_1,int param_2,void *param_3,int param_4)

{
  void *pvVar1;
  byte local_24 [4];
  int local_20;
  int local_1c;
  int local_18;
  int *local_14;
  
  if (*(int *)(param_1 + 0xb0) != 0) {
    util_free(*(Menu **)(*(int *)(param_1 + 0xb0) + 0x10));
    util_free(*(Menu **)(param_1 + 0xb0));
  }
  pvVar1 = util_alloc_zeroed(0x20,"..\\lib\\sprite.cpp",0x1ae);
  *(void **)(param_1 + 0xb0) = pvVar1;
  local_14 = *(int **)(param_1 + 0xb0);
  if ((*(unsigned *)(param_1 + 0x38) & 2) != 0) {
    local_20 = (*(int *)(param_1 + 0x6e) >> 0x10) * *(int *)(param_1 + 0x98) + 0x80 >> 8;
  }
  else {
    local_20 = *(int *)(param_1 + 0x6e) >> 0x10;
  }
  *(short *)local_14 = (short)((uint)*(undefined4 *)(param_1 + 0x4e) >> 0x10) - (short)local_20;
  if ((*(unsigned *)(param_1 + 0x38) & 2) != 0) {
    local_1c = (*(int *)(param_1 + 0x70) >> 0x10) * *(int *)(param_1 + 0x98) + 0x80 >> 8;
  }
  else {
    local_1c = *(int *)(param_1 + 0x70) >> 0x10;
  }
  *(short *)((char *)local_14 + 2) =
       (short)((uint)*(undefined4 *)(param_1 + 0x50) >> 0x10) - (short)local_1c;
  pvVar1 = util_alloc_zeroed_b(param_2 << 4,"..\\lib\\sprite.cpp",0x1b3);
  local_14[4] = (int)pvVar1;
  memcpy((void *)local_14[4],param_3,param_2 << 4);
  local_14[2] = 1;
  local_14[3] = param_2;
  *(int *)local_14[4] = (int)(short)*local_14;
  *(int *)(local_14[4] + 4) = *local_14 >> 0x10;
  if (param_4 != 0) {
    for (local_18 = 0; local_18 < param_2; local_18 = local_18 + 1) {
      if (local_18 != 0) {
        awaycurs_3fa61(2,*(undefined4 *)(local_14[4] + local_18 * 0x10), *(undefined4 *)(local_14[4] + local_18 * 0x10 + 4),0,local_24);
        *(ushort *)(local_14[4] + local_18 * 0x10 + 0xe) = (ushort)local_24[0];
      }
      else {
        *(undefined2 *)(local_14[4] + 0xe) = *(undefined2 *)(param_1 + 0x98);
      }
    }
  }
  sprite_24492(param_1,local_14[5] * 0xc + (*(int *)(local_14[4] + 0x16) >> 0x10));
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x24de3, 47 bytes. */
void sprite_24de3(int param_1,undefined4 param_2,undefined4 param_3)

{
  *(undefined4 *)(*(int *)(param_1 + 0xb0) + 0x18) = param_3;
  *(undefined4 *)(*(int *)(param_1 + 0xb0) + 0x1c) = param_2;
  return;
}

undefined * sprite_24e12(undefined4 param_1,int param_2,uint param_3)

{
  byte *pbVar1;
  
  strcpy(&g_sprite_path_buf,*(char **)(param_2 * 4 + g_sprite_name_table));
  pbVar1 = (byte *)(runtime_b290c(&g_sprite_path_buf,0x20));
  if (pbVar1 != (byte *)0x0) {
    *pbVar1 = 0;
  }
  if (param_3 == 0) {
    strcat(&g_sprite_path_buf,".SPR");
  }
  else if (param_3 < 2) {
    strcat(&g_sprite_path_buf,".SPC");
  }
  else if (param_3 == 2) {
    strcat(&g_sprite_path_buf,".SPT");
  }
  return &g_sprite_path_buf;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x24ed4, 91 bytes. */
void sprite_24ed4(void)

{
  int iStack_14;
  
  for (iStack_14 = g_sprite_head; iStack_14 != 0; iStack_14 = *(int *)(iStack_14 + 0xb4)) {
    if (*(int *)(iStack_14 + 0xa0) != 0) {
      Menu::sound_free_sample(*(Menu **)(iStack_14 + 0xa0));
      *(undefined4 *)(iStack_14 + 0xa0) = 0;
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x24f2f, 250 bytes. */
void sprite_24f2f(int param_1)

{
  int local_1c;
  int local_18;
  int local_14;
  
  local_14 = *(int *)(param_1 + 0xa4);
  if (local_14 != 0) {
    if ((*(unsigned *)(param_1 + 0x38) & 2) != 0) {
      local_1c = (*(int *)(param_1 + 0x6e) >> 0x10) * *(int *)(param_1 + 0x98) + 0x80 >> 8;
    }
    else {
      local_1c = *(int *)(param_1 + 0x6e) >> 0x10;
    }
    *(int *)(local_14 + 0x10) = (*(int *)(param_1 + 0x4e) >> 0x10) - local_1c;
    if ((*(unsigned *)(param_1 + 0x38) & 2) != 0) {
      local_18 = (*(int *)(param_1 + 0x70) >> 0x10) * *(int *)(param_1 + 0x98) + 0x80 >> 8;
    }
    else {
      local_18 = *(int *)(param_1 + 0x70) >> 0x10;
    }
    *(int *)(local_14 + 0x14) = (*(int *)(param_1 + 0x50) >> 0x10) - local_18;
    if (*(int *)(local_14 + 0x1c) == -1) {
      if (*(int *)(local_14 + 0x3c) >> 0x10 != -1) {
        *(undefined2 *)(local_14 + 0x3e) = *(undefined2 *)(param_1 + 0x54);
      }
      if (*(int *)(local_14 + 0x3e) >> 0x10 != -1) {
        *(undefined2 *)(local_14 + 0x40) = *(undefined2 *)(param_1 + 0x56);
      }
    }
  }
  return;
}

/** Run a sprite's animation script: from the cursor (+0x44) execute blocks (four-character opcode, length, data)
 *  until one stops the sprite (EXIT/PAUS, a timed wait, an image).  Before each block the sprite's position record
 *  (+0xb0) gets the hotspot-adjusted x/y (scaled by +0x98 when flag +0x38 & 2).  Opcodes as in AFU/Sprite.py:
 *  EXIT/PAUS stop, TIME/RAND wait, COMP/SCOM show an image (normal/speech), POSN/RPOS/MPOS/MOVE place it,
 *  JUMP/LIST/MARK branch, DIGI/SNDF/PLAY/SNDW/SILE sound, RGBP palette, SETF/SETI/UNSE/STAT/MASK/OBJS/BSON flags.
 *  @note DOS VA 0x25029 [asm]: one function (Ghidra split its switch cases into sprite_25105..sprite_26198). */
void sprite_run_script(int sprite)
{
  int local_28;
  int local_2c;
  int local_9c;
  int local_60;
  int off_y;
  int local_98;
  int local_64;
  int local_24;
  int local_90;
  int local_70;
  int local_74;
  int local_34;
  int local_7c;
  int local_8c;
  int local_40;
  int local_44;
  int local_94;
  int local_a0;
  int local_50;
  int local_5c;
  int local_54;
  int local_58;
  int local_4c;
  int local_48;
  int local_68;
  int local_6c;
  int local_3c;
  int local_38;
  int local_78;
  int local_30;
  int local_80;
  int local_84;
  int local_88;
  int local_20;
  int local_a4;
  int off_x;
  int local_a8;
  int pos;
  int block;
  int length;
  int cursor;

  pos = *(int *)(sprite + 0xb0);
  cursor = *(int *)(sprite + 0x44);
  for (;;) {
  
    if (pos != 0) {
      if (*(int *)(sprite + 0x38) & 2)
        off_x = ((*(int *)(sprite + 0x6e) >> 0x10) * *(int *)(sprite + 0x98) + 0x80) >> 8;
      else
        off_x = *(int *)(sprite + 0x6e) >> 0x10;
      *(short *)pos = (*(int *)(sprite + 0x4e) >> 0x10) - off_x;
      if (*(int *)(sprite + 0x38) & 2)
        off_y = ((*(int *)(sprite + 0x70) >> 0x10) * *(int *)(sprite + 0x98) + 0x80) >> 8;
      else
        off_y = *(int *)(sprite + 0x70) >> 0x10;
      *(short *)(pos + 2) = (*(int *)(sprite + 0x50) >> 0x10) - off_y;
    }
    block = cursor;
    length = *(undefined4 *)(block + 4);
    switch (*(long *)block) {
    case 'EXIT':
    case 'PAUS':
    {
  
      *(byte *)(sprite + 0x38) |= 4;
      *(undefined4 *)(sprite + 0x44) = cursor;
    }
    case 'TIME':
    {
  
      *(int *)(sprite + 0x9c) =
           (*(int *)(block + 8) >> 4) + g_game_clock;
      *(byte *)(sprite + 0x38) |= 0x20;
      cursor = cursor + length;
      *(undefined4 *)(sprite + 0x44) = cursor;
    }
    case 'OBJS':
    {
  
      local_20 = *(undefined4 *)(sprite + 0xa4);
      if (local_20 != 0) {
        *(undefined1 *)(local_20 + 8) =
             *(undefined1 *)(block + 8);
      }
      cursor = cursor + length;
      *(undefined4 *)(sprite + 0x44) = cursor;
    }
    case 'SETI':
    {
  
      local_24 = *(undefined4 *)(sprite + 0xa4);
      if (local_24 != 0) {
        *(short *)(local_24 + 0xc) = (short)*(signed char *)(block + 8)
        ;
      }
      cursor = cursor + length;
      *(undefined4 *)(sprite + 0x44) = cursor;
    }
    case 'UNSE':
    {
  
      if (*(int *)(block + 8) > 0x21) {
        mono_print("%s\n","BAD UNSETF in sprite\n");
        mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\lib\\sprite.cpp",0x281);
        sttng_fatal_error(0,"BAD UNSETF in sprite\n",config_error_exit_code());
      }
      else {
        local_28 = *(undefined4 *)(block + 8);
        if (local_28 == 0x20) {
          *(byte *)(sprite + 0x15) &= 0xfd;
        }
        else {
          *(uint *)(sprite + 0x3c) &= ~(1 << (*(byte *)(block + 8) & 0x1f));
        }
      }
      cursor = cursor + length;
      break;
    }
    case 'SETF':
    {
  
      if (*(int *)(block + 8) > 0x21) {
        mono_print("%s\n","BAD UNSETF in sprite\n");
        mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\lib\\sprite.cpp",0x295);
        sttng_fatal_error(0,"BAD UNSETF in sprite\n",config_error_exit_code());
      }
      else {
        local_2c = *(undefined4 *)(block + 8);
        if (local_2c == 0x20) {
          *(byte *)(sprite + 0x15) |= 2;
        }
        else {
          *(uint *)(sprite + 0x3c) |= 1 << (*(byte *)(block + 8) & 0x1f);
        }
      }
      cursor = cursor + length;
      break;
    }
    case 'MPOS':
    {
  
      *(undefined2 *)(sprite + 100) =
           *(undefined2 *)(block + 8);
      *(undefined2 *)(sprite + 0x66) =
           *(undefined2 *)(block + 0xc);
      cursor = cursor + length;
      break;
    }
    case 'RAND':
    {
  
      *(int *)(sprite + 0x9c) = *(int *)(block + 0xc) >> 4;
      *(int *)(sprite + 0x9c) += (int)((int)(crt_rand() >> 4) % ((*(int *)(block + 8)) >> 4)) +
                          g_game_clock;
      *(byte *)(sprite + 0x38) |= 0x20;
      cursor = cursor + length;
      *(undefined4 *)(sprite + 0x44) = cursor;
    }
    case 'STAT':
    {
  
      *(byte *)(sprite + 0x15) &= 0xfe;
      cursor = cursor + length;
      *(undefined4 *)(sprite + 0x44) = cursor;
      break;
    }
    case 'MASK':
    {
  
      *(byte *)(sprite + 0x15) |= 4;
      *(byte *)(sprite + 0x15) &= 0xfe;
      cursor = cursor + length;
      *(undefined4 *)(sprite + 0x44) = cursor;
      break;
    }
    case 'BSON':
    {
  
      *(byte *)(sprite + 0x15) |= 1;
      *(byte *)(sprite + 0x15) &= 0xfb;
      cursor = cursor + length;
      *(undefined4 *)(sprite + 0x44) = cursor;
      break;
    }
    case 'SCOM':
    {
  
      if (*(int *)(sprite + 0x84) == 0) {
        cursor = cursor + length;
      }
      else {
        *(undefined2 *)(sprite + 0x6c) =
             *(undefined2 *)(block + 8);
        *(undefined2 *)(sprite + 0x6e) =
             *(undefined2 *)(block + 0xc);
        if ((*(unsigned *)(sprite + 0x38) & 0x10) == 0) {
          *(undefined4 *)(sprite + 0x68) =
               *(undefined4 *)(sprite + 0x50);
        }
        *(undefined4 *)((sprite) + 0x50) = *(undefined4 *)((sprite) + 0x74);
        *(undefined4 *)((sprite) + 0x54) = *(undefined4 *)((sprite) + 0x78);
        local_30 = sprite + 0x50;
        if ((*(unsigned *)(sprite + 0x38) & 2) != 0) {
          local_34 =
               (*(int *)(sprite + 0x7e) >> 0x10) * *(int *)(sprite + 0x98) + 0x80 >> 8;
        }
        else {
          local_34 = *(int *)(sprite + 0x7e) >> 0x10;
        }
        **(short * *)&local_30 =
             **(short * *)&local_30 + (short)local_34;
        local_38 = sprite + 0x52;
        if ((*(unsigned *)(sprite + 0x38) & 2) != 0) {
          local_3c =
               (*(int *)(sprite + 0x80) >> 0x10) * *(int *)(sprite + 0x98) + 0x80 >> 8;
        }
        else {
          local_3c = *(int *)(sprite + 0x80) >> 0x10;
        }
        **(short * *)&local_38 =
             **(short * *)&local_38 + (short)local_3c;
        *(undefined4 *)(sprite + 0x4c) =
             *(undefined4 *)(sprite + 0x7c);
        if ((*(unsigned *)(sprite + 0x38) & 2) != 0) {
          if ((*(unsigned *)(sprite + 0x38) & 2) != 0) {
            local_40 =
                 (*(int *)(sprite + 0x4a) >> 0x10) * *(int *)(sprite + 0x98) + 0x80 >> 8;
          }
          else {
            local_40 = *(int *)(sprite + 0x4a) >> 0x10;
          }
          *(short *)(sprite + 0x54) = (short)local_40;
          if ((*(unsigned *)(sprite + 0x38) & 2) == 0) {
            local_44 = *(int *)(sprite + 0x4c) >> 0x10;
          }
          else {
            local_44 =
                 (*(int *)(sprite + 0x4c) >> 0x10) * *(int *)(sprite + 0x98) + 0x80 >> 8;
          }
          *(short *)(sprite + 0x56) = (short)local_44;
        }
        else {
          *(undefined2 *)(sprite + 0x54) =
               *(undefined2 *)(sprite + 0x4c);
          *(undefined2 *)(sprite + 0x56) =
               *(undefined2 *)(sprite + 0x4e);
        }
        if (pos != 0) {
          *(undefined4 *)(pos + 4) =
               *(undefined4 *)(sprite + 0x54);
        }
        *(byte *)(sprite + 0x38) |= 0x10;
        *(byte *)(sprite + 0x14) |= 4;
        newwins_mark_overlapped(sprite,4,sprite + 0x20,0);
        if (*(int *)(sprite + 0x34) == 0) {
          *(byte *)(sprite + 0x38) |= 0x80;
        }
        else if (((((((*(short *)(*(int *)(sprite + 0x34) + 8) != *(short *)(sprite + 0x7c)) || (*(short *)(*(int *)(sprite + 0x34) + 10) != *(short *)(sprite + 0x7e)))) || (*(short *)(*(int *)(sprite + 0x34) + 4) != *(short *)(sprite + 0x74)))) || (*(short *)(*(int *)(sprite + 0x34) + 6) != *(short *)(sprite + 0x76)))) {
          *(byte *)(sprite + 0x14) |= 0x18;
        }
        else {
          *(byte *)(sprite + 0x38) |= 0x80;
        }
        *(int *)(sprite + 0x90) += 1;
        *(int *)(sprite + 0x58) = block + 0x10;
        cursor = cursor + length;
        if ((**(int * *)&cursor == 0x434f4d50) || (**(int * *)&cursor == 0x53434f4d)) {
          *(undefined4 *)(sprite + 0x9c) = g_game_clock;
          *(byte *)(sprite + 0x38) |= 0x20;
          *(undefined4 *)(sprite + 0x44) = cursor;
          return;
        }
      }
      break;
    }
    case 'COMP':
    {
  
      *(byte *)(sprite + 0x38) &= 0xef;
      *(undefined2 *)(sprite + 0x4c) =
           *(undefined2 *)(block + 8);
      *(undefined2 *)(sprite + 0x4e) =
           *(undefined2 *)(block + 0xc);
      if ((*(unsigned *)(sprite + 0x38) & 2) != 0) {
        if ((*(unsigned *)(sprite + 0x38) & 2) != 0) {
          local_48 =
               (*(int *)(sprite + 0x4a) >> 0x10) * *(int *)(sprite + 0x98) + 0x80 >> 8;
        }
        else {
          local_48 = *(int *)(sprite + 0x4a) >> 0x10;
        }
        *(short *)(sprite + 0x54) = (short)local_48;
        if ((*(unsigned *)(sprite + 0x38) & 2) == 0) {
          local_4c = *(int *)(sprite + 0x4c) >> 0x10;
        }
        else {
          local_4c =
               (*(int *)(sprite + 0x4c) >> 0x10) * *(int *)(sprite + 0x98) + 0x80 >> 8;
        }
        *(short *)(sprite + 0x56) = (short)local_4c;
      }
      else {
        *(undefined2 *)(sprite + 0x54) =
             *(undefined2 *)(sprite + 0x4c);
        *(undefined2 *)(sprite + 0x56) =
             *(undefined2 *)(sprite + 0x4e);
      }
      if (pos != 0) {
        *(undefined2 *)(pos + 4) =
             *(undefined2 *)(sprite + 0x54);
        *(undefined2 *)(pos + 6) =
             *(undefined2 *)(sprite + 0x56);
      }
      if (*(int *)(sprite + 0x34) != 0) {
        *(byte *)(sprite + 0x14) |= 4;
        if ((((*(short *)(*(int *)(sprite + 0x34) + 8) != *(short *)(sprite + 0x54)) || (*(short *)(*(int *)(sprite + 0x34) + 10) != *(short *)(sprite + 0x56))) || (*(short *)(*(int *)(sprite + 0x34) + 4) != *(short *)(sprite + 0x50))) || (*(short *)(*(int *)(sprite + 0x34) + 6) != *(short *)(sprite + 0x52))) {
          *(byte *)(sprite + 0x14) |= 0x18;
        }
      }
      else {
        *(byte *)(sprite + 0x14) |= 0x14;
      }
      *(int *)(sprite + 0x90) += 1;
      *(int *)(sprite + 0x58) = block + 0x10;
      cursor = cursor + length;
      sprite_24f2f(sprite);
      if ((**(int * *)&cursor == 0x434f4d50) || (**(int * *)&cursor == 0x53434f4d)) {
        *(undefined4 *)(sprite + 0x9c) = g_game_clock;
        *(byte *)(sprite + 0x38) |= 0x20;
        *(undefined4 *)(sprite + 0x44) = cursor;
        return;
      }
      break;
    }
    case 'MARK':
    {
  
      *(undefined4 *)(sprite + 0x84) =
           *(undefined4 *)(sprite + 0x58);
      *(BLK_8 *)(sprite + 0x74) = *(BLK_8 *)(sprite + 0x50);
      local_50 = sprite + 0x74;
      if ((*(unsigned *)(sprite + 0x38) & 2) != 0) {
        local_54 =
             (*(int *)(sprite + 0x6e) >> 0x10) * *(int *)(sprite + 0x98) + 0x80 >> 8;
      }
      else {
        local_54 = *(int *)(sprite + 0x6e) >> 0x10;
      }
      **(short * *)&local_50 =
           **(short * *)&local_50 - (short)local_54;
      local_58 = sprite + 0x76;
      if ((*(unsigned *)(sprite + 0x38) & 2) == 0) {
        local_5c = *(int *)(sprite + 0x70) >> 0x10;
      }
      else {
        local_5c =
             (*(int *)(sprite + 0x70) >> 0x10) * *(int *)(sprite + 0x98) + 0x80 >> 8;
      }
      **(short * *)&local_58 =
           **(short * *)&local_58 - (short)local_5c;
      *(undefined4 *)(sprite + 0x80) =
           *(undefined4 *)(sprite + 0x70);
      *(undefined4 *)(sprite + 0x7c) =
           *(undefined4 *)(sprite + 0x4c);
      cursor = cursor + length;
      break;
    }
    case 'JUMP':
    {
  
      if (*(int *)(*(int *)(sprite + 0x88) + *(int *)(block + 8) * 4) != 0) {
        cursor =
             *(int *)(*(int *)(sprite + 0x88) +
                     *(int *)(block + 8) * 4) +
             *(int *)(sprite + 0x88) + -0xc;
        *(undefined4 *)(sprite + 0x8c) =
             *(undefined4 *)(block + 8);
      }
      else {
        cursor = cursor + length;
      }
      if ((*(unsigned *)(sprite + 0x38) & 0x10) != 0) {
        local_60 = sprite + 0x68;
        if ((*(unsigned *)(sprite + 0x38) & 2) == 0) {
          local_64 = *(int *)(sprite + 0x6e) >> 0x10;
        }
        else {
          local_64 =
               (*(int *)(sprite + 0x6e) >> 0x10) * *(int *)(sprite + 0x98) + 0x80 >> 8;
        }
        **(short * *)&local_60 =
             **(short * *)&local_60 - (short)local_64;
        local_68 = sprite + 0x6a;
        if ((*(unsigned *)(sprite + 0x38) & 2) == 0) {
          local_6c = *(int *)(sprite + 0x70) >> 0x10;
        }
        else {
          local_6c =
               (*(int *)(sprite + 0x70) >> 0x10) * *(int *)(sprite + 0x98) + 0x80 >> 8;
        }
        **(short * *)&local_68 =
             **(short * *)&local_68 - (short)local_6c;
      }
      else {
        local_70 = sprite + 0x50;
        if ((*(unsigned *)(sprite + 0x38) & 2) != 0) {
          local_74 =
               (*(int *)(sprite + 0x6e) >> 0x10) * *(int *)(sprite + 0x98) + 0x80 >> 8;
        }
        else {
          local_74 = *(int *)(sprite + 0x6e) >> 0x10;
        }
        **(short * *)&local_70 =
             **(short * *)&local_70 - (short)local_74;
        local_78 = sprite + 0x52;
        if ((*(unsigned *)(sprite + 0x38) & 2) != 0) {
          local_7c =
               (*(int *)(sprite + 0x70) >> 0x10) * *(int *)(sprite + 0x98) + 0x80 >> 8;
        }
        else {
          local_7c = *(int *)(sprite + 0x70) >> 0x10;
        }
        **(short * *)&local_78 =
             **(short * *)&local_78 - (short)local_7c;
      }
      if ((*(short *)(sprite + 0x70) != 0) || (*(short *)(sprite + 0x72) != 0)) {
        *(byte *)(sprite + 0x14) |= 0x1c;
      }
      *(undefined4 *)(sprite + 0x90) = 0;
      *(undefined2 *)(sprite + 0x70) = 0;
      *(undefined2 *)(sprite + 0x72) = 0;
      break;
    }
    case 'DIGI':
    {
  
      if (*(int *)(sprite + 0xa0) != 0) {
        sound_free_sample(*(Menu **)(sprite + 0xa0));
      }
      if (g_sprite_script_enabled == 0) {
        if (*(int *)(sprite + 0x48) != 0) {
          local_80 = *(undefined4 *)(sprite + 0x48);
        }
        else {
          *(char * *)&local_80 = "hack";
        }
        *(SpriteSound **)(sprite + 0xa0) = sounds_play_sprite_sound(cursor + 8,length + -8, *(char * *)&local_80);
      }
      else {
        *(undefined4 *)(sprite + 0xa0) = 0;
      }
      cursor = cursor + length;
      break;
    }
    case 'SNDF':
    {
  
      if (*(int *)(sprite + 0xa0) != 0) {
        if (runtime_b2860(block + 0x10,sound_name(*(Menu **)(sprite + 0xa0))) != 0) {
          sound_free_sample(*(Menu **)(sprite + 0xa0));
          *(undefined4 *)(sprite + 0xa0) = 0;
        }
      }
      if (g_sprite_script_enabled == 0) {
        if (*(int *)(sprite + 0xa0) == 0) {
          *(undefined4 **)(sprite + 0xa0) = sound_open_stream(0,block + 0x10, *(int *)(block + 9) >> 0x18,0, (*(int *)(block + 8) * 0x7fff) / 100);
        }
        else {
          sound_stop(*(undefined4 *)(sprite + 0xa0));
          sound_play(*(undefined4 *)(sprite + 0xa0),adminmnu_get_dat_102ac4());
        }
      }
      else {
        if (*(int *)(sprite + 0xa0) != 0) {
          sound_free_sample(*(Menu **)(sprite + 0xa0));
        }
        *(undefined4 *)(sprite + 0xa0) = 0;
      }
      cursor = cursor + length;
      break;
    }
    case 'PLAY':
    {
  
      if (*(int *)(sprite + 0xa0) != 0) {
        sound_play(*(undefined4 *)(sprite + 0xa0),adminmnu_get_dat_102ac4());
      }
      cursor = cursor + length;
      break;
    }
    case 'SILE':
    {
  
      if (*(int *)(sprite + 0xa0) != 0) {
        sound_free_sample(*(Menu **)(sprite + 0xa0));
        *(undefined4 *)(sprite + 0xa0) = 0;
      }
      cursor = cursor + length;
      break;
    }
    case 'RGBP':
    {
  
      cpputils_set_palette(cursor + 8,0x100,0,0);
      cursor = cursor + length;
      break;
    }
    case 'SNDW':
    {
  
      if (sound_is_playing(*(undefined4 *)(sprite + 0xa0))) {
        *(int *)(sprite + 0x9c) = g_game_clock + 0x12;
        *(byte *)(sprite + 0x38) |= 0x20;
        return;
      }
      cursor = cursor + length;
      break;
    }
    case 'LIST':
    {
  
      *(undefined4 *)(sprite + 0x94) =
           *(undefined4 *)(block + 8);
      *(int *)(sprite + 0x88) = block + 0xc;
      *(undefined4 *)(sprite + 0x8c) = 0xffffffff;
      *(undefined4 *)(sprite + 0x90) = 0;
      *(int *)(sprite + 0x44) =
           block + *(int *)(sprite + 0x94) * 4 + 0xc;
      cursor =
           cursor + (*(int *)(sprite + 0x94) + 3) * 4;
      break;
    }
    case 'POSN':
    {
  
      if ((*(unsigned *)(sprite + 0x38) & 0x10) != 0) {
        if ((*(int *)(sprite + 0x66) >> 0x10 != *(int *)(block + 8)) || (*(int *)(sprite + 0x68) >> 0x10 != *(int *)(block + 0xc))) {
          *(byte *)(sprite + 0x14) |= 0x1c;
        }
        *(undefined2 *)(sprite + 0x68) =
             *(undefined2 *)(block + 8);
        *(undefined2 *)(sprite + 0x6a) =
             *(undefined2 *)(block + 0xc);
      }
      else {
        if ((*(int *)(sprite + 0x4e) >> 0x10 != *(int *)(block + 8)) || (*(int *)(sprite + 0x50) >> 0x10 != *(int *)(block + 0xc))) {
          *(byte *)(sprite + 0x14) |= 0x1c;
        }
        *(undefined2 *)(sprite + 0x50) =
             *(undefined2 *)(block + 8);
        *(undefined2 *)(sprite + 0x52) =
             *(undefined2 *)(block + 0xc);
      }
      cursor = cursor + length;
      break;
    }
    case 'RPOS':
    {
  
      *(undefined2 *)(sprite + 0x70) =
           *(undefined2 *)(block + 8);
      *(undefined2 *)(sprite + 0x72) =
           *(undefined2 *)(block + 0xc);
      if ((*(unsigned *)(sprite + 0x38) & 0x10) != 0) {
        local_84 = sprite + 0x68;
        if ((*(unsigned *)(sprite + 0x38) & 2) != 0) {
          local_88 =
               (*(int *)(sprite + 0x6e) >> 0x10) * *(int *)(sprite + 0x98) + 0x80 >> 8;
        }
        else {
          local_88 = *(int *)(sprite + 0x6e) >> 0x10;
        }
        **(short * *)&local_84 =
             **(short * *)&local_84 + (short)local_88;
        local_8c = sprite + 0x6a;
        if ((*(unsigned *)(sprite + 0x38) & 2) == 0) {
          local_90 = *(int *)(sprite + 0x70) >> 0x10;
        }
        else {
          local_90 =
               (*(int *)(sprite + 0x70) >> 0x10) * *(int *)(sprite + 0x98) + 0x80 >> 8;
        }
        **(short * *)&local_8c =
             **(short * *)&local_8c + (short)local_90;
      }
      else {
        local_94 = sprite + 0x50;
        if ((*(unsigned *)(sprite + 0x38) & 2) == 0) {
          local_98 = *(int *)(sprite + 0x6e) >> 0x10;
        }
        else {
          local_98 =
               (*(int *)(sprite + 0x6e) >> 0x10) * *(int *)(sprite + 0x98) + 0x80 >> 8;
        }
        **(short * *)&local_94 =
             **(short * *)&local_94 + (short)local_98;
        local_9c = sprite + 0x52;
        if ((*(unsigned *)(sprite + 0x38) & 2) == 0) {
          local_a0 = *(int *)(sprite + 0x70) >> 0x10;
        }
        else {
          local_a0 =
               (*(int *)(sprite + 0x70) >> 0x10) * *(int *)(sprite + 0x98) + 0x80 >> 8;
        }
        **(short * *)&local_9c =
             **(short * *)&local_9c + (short)local_a0;
      }
      *(byte *)(sprite + 0x14) |= 0x1c;
      cursor = cursor + length;
      break;
    }
    case 'MOVE':
    {
  
      local_a4 = (*(int *)(block + 8) * *(int *)(sprite + 0x98) + 0x80) / 0x100;
      local_a8 = (*(int *)(block + 0xc) * *(int *)(sprite + 0x98) + 0x80) / 0x100;
      if ((*(unsigned *)(sprite + 0x38) & 0x10) != 0) {
        *(short *)(sprite + 0x68) = (short)local_a4;
        *(short *)(sprite + 0x6a) = (short)local_a8;
      }
      else {
        *(short *)(sprite + 0x50) = (short)local_a4;
        *(short *)(sprite + 0x52) = (short)local_a8;
      }
      *(byte *)(sprite + 0x14) |= 0x1c;
      cursor = cursor + length;
      break;
    }
    default:
    {
  
      cursor = cursor + length;
      break;
    }
    }
  }
}

/** @brief (not yet identified)
 *  @note DOS VA 0x2619f, 29 bytes. */
void sprite_2619f(undefined4 param_1)

{
  sprite_run_script(param_1);
  return;
}

void sprite_261bc(int param_1,char *param_2,int param_3)

{
  int local_14;
  int *local_1c;
  char * local_18;
  int iVar2;

  local_18 = param_2;
  if (param_2 != *(char **)(param_1 + 0x60)) {
    if (((*param_2 != '\r') && (param_3 == 0))) {
      if (*(int *)(param_1 + 0x5c) != 0) {
        sprite_free(*(undefined4 *)(param_1 + 0x5c),"..\\lib\\sprite.cpp",0x3da);
      }
      *(undefined4 *)(param_1 + 0x5c) = 0;
      *(undefined4 *)(param_1 + 0x60) = 0;
    }
    else {
      local_14 = (*(int *)(param_1 + 0x4c) >> 0x10) * (*(int *)(param_1 + 0x4a) >> 0x10);
      iVar2 = local_14 + 0xf;
      local_1c = *(int **)(param_1 + 0x5c);
      if ((local_1c == (int *)0x0) || (*local_1c < iVar2)) {
        if (0x10000 < iVar2) {
          if (param_3 == 0) {
            if (local_1c == (int *)0x0) {
              return;
            }
            sprite_free(local_1c,"..\\lib\\sprite.cpp",0x3e9);
            *(undefined4 *)(param_1 + 0x5c) = 0;
            *(undefined4 *)(param_1 + 0x60) = 0;
            return;
          }
        }
        if (local_1c != (int *)0x0) {
          sprite_free(local_1c,"..\\lib\\sprite.cpp",0x3f1);
        }
        *(void **)(param_1 + 0x5c) = _ncalloc(local_14 + 0x1f,"cache","..\\lib\\sprite.cpp",0x3f3);
        local_1c = *(int **)(param_1 + 0x5c);
        *local_1c = iVar2;
      }
      *(undefined2 *)(local_1c + 2) = *(undefined2 *)(param_1 + 0x4c);
      *(undefined2 *)((char *)local_1c + 10) = *(undefined2 *)(param_1 + 0x4e);
      awayteam_333ad(*(int *)(param_1 + 0x4a) >> 0x10,*(int *)(param_1 + 0x4c) >> 0x10,param_2, (Menu *)(local_1c + 2));
      *(int **)(param_1 + 0x5c) = local_1c;
      *(char **)(param_1 + 0x60) = param_2;
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x26358, 1074 bytes. */
undefined4 sprite_26358(undefined4 param_1,int param_2)

{
  int local_44;
  int local_4c;
  int local_48;
  int local_40;
  int local_3c;
  undefined4 local_38;
  char *local_34;
  char *local_30;
  int local_2c;
  int local_28;
  Menu *local_24;
  int local_20;
  int local_1c;
  int local_18;
  int local_14;

  local_28 = *(int *)(param_2 + 0xc);
  if ((*(unsigned *)(local_28 + 0x15) & 1) != 0) {
    if (*(int *)(local_28 + 0x34) == 0) {
      return 0xffffffff;
    }
    local_20 = *(int *)(*(int *)(local_28 + 0x34) + 2) >> 0x10;
    local_1c = *(int *)(*(int *)(local_28 + 0x34) + 4) >> 0x10;
    local_18 = *(int *)(*(int *)(local_28 + 0x34) + 6);
    local_14 = *(int *)(*(int *)(local_28 + 0x34) + 8);
  }
  else {
    local_20 = (*(int *)(local_28 + 0x4e) >> 0x10) - ((*(int *)(local_28 + 0x52) >> 0x10) - (*(int *)(local_28 + 0x52) >> 0x1f) >> 1);
    local_1c = (*(int *)(local_28 + 0x50) >> 0x10) - (*(int *)(local_28 + 0x54) >> 0x10);
    local_18 = *(int *)(local_28 + 0x52);
    local_14 = *(int *)(local_28 + 0x54);
  }
  local_14 = local_14 >> 0x10;
  local_18 = local_18 >> 0x10;
  if ((((local_18 != 0) && (local_14 != 0)) && ((*(unsigned *)(local_28 + 0x38) & 1) != 0)) && (*(int *)(local_28 + 0x58) != 0)) {
    if ((*(unsigned *)(local_28 + 0x38) & 8) != 0) {
      screen_draw_image_clipped(local_18 / 2 + local_20,local_14 / 2 + local_1c,*(undefined4 *)(local_28 + 0x58));
    }
    else {
      if (((*(unsigned *)(local_28 + 0x38) & 0x10) == 0) || ((*(unsigned *)(local_28 + 0x38) & 0x80) == 0)) {
        if ((*(unsigned *)(local_28 + 0x38) & 2) != 0) {
          local_2c = (*(int *)(local_28 + 0x4c) >> 0x10) * (*(int *)(local_28 + 0x4a) >> 0x10) + 4;
          if (8 < local_2c) {
            if ((*(unsigned *)(local_28 + 0x38) & 0x10) != 0) {
              local_30 = *(char **)(local_28 + 0x84);
            }
            else {
              local_30 = *(char **)(local_28 + 0x58);
            }
            sprite_261bc(local_28,local_30,1);
            awayteam_32c44(local_20,local_1c,(Menu *)(*(int *)(local_28 + 0x5c) + 8),local_2c, *(undefined4 *)(local_28 + 0x98),0,0);
          }
        }
        else {
          if ((*(unsigned *)(local_28 + 0x38) & 0x10) != 0) {
            local_34 = *(char **)(local_28 + 0x84);
          }
          else {
            local_34 = *(char **)(local_28 + 0x58);
          }
          sprite_261bc(local_28,local_34,0);
          if (*(int *)(local_28 + 0x5c) != 0) {
            screen_draw_transparent(local_20,local_1c,*(int *)(local_28 + 0x5c) + 8);
          }
          else {
            if ((*(unsigned *)(local_28 + 0x38) & 0x10) != 0) {
              local_38 = *(undefined4 *)(local_28 + 0x84);
            }
            else {
              local_38 = *(undefined4 *)(local_28 + 0x58);
            }
            awayteam_337df(local_20,local_1c,local_18,local_14,local_38);
          }
        }
      }
      if ((*(unsigned *)(local_28 + 0x38) & 0x10) != 0) {
        if ((*(unsigned *)(local_28 + 0x38) & 2) != 0) {
          local_2c = (*(int *)(local_28 + 0x4c) >> 0x10) * (*(int *)(local_28 + 0x4a) >> 0x10);
          local_24 = (Menu *)(_ncalloc(local_2c + 0x14,"sprt","..\\lib\\sprite.cpp",0x445));
          awayteam_333ad(*(int *)(local_28 + 0x6a) >> 0x10,*(int *)(local_28 + 0x6c) >> 0x10, *(undefined4 *)(local_28 + 0x58),local_24);
          if ((*(unsigned *)(local_28 + 0x38) & 2) != 0) {
            local_44 = (*(int *)(local_28 + 0x6a) >> 0x10) * *(int *)(local_28 + 0x98) + 0x80 >> 8;
          }
          else {
            local_44 = *(int *)(local_28 + 0x6a) >> 0x10;
          }
          if ((*(unsigned *)(local_28 + 0x38) & 2) != 0) {
            local_40 = (*(int *)(local_28 + 0x6c) >> 0x10) * *(int *)(local_28 + 0x98) + 0x80 >> 8;
          }
          else {
            local_40 = *(int *)(local_28 + 0x6c) >> 0x10;
          }
          if ((2 < local_44) && (2 < local_40)) {
            awayteam_32c44((*(int *)(local_28 + 0x66) >> 0x10) - local_44 / 2, (*(int *)(local_28 + 0x68) >> 0x10) - local_40,local_24,local_2c + 4, *(undefined4 *)(local_28 + 0x98),0,0);
          }
          sprite_free(local_24,"..\\lib\\sprite.cpp",0x456);
        }
        else {
          awayteam_337df((*(int *)(local_28 + 0x66) >> 0x10) - ((*(int *)(local_28 + 0x6a) >> 0x10) - (*(int *)(local_28 + 0x6a) >> 0x1f) >> 1), (*(int *)(local_28 + 0x68) >> 0x10) - (*(int *)(local_28 + 0x6c) >> 0x10), *(int *)(local_28 + 0x6a) >> 0x10,*(int *)(local_28 + 0x6c) >> 0x10, *(undefined4 *)(local_28 + 0x58));
        }
        *(byte *)(local_28 + 0x38) &= 0x7f;
      }
    }
  }
  return 0xffffffff;
}

/** One destination in a sprite path with animation, region, and perspective scale. */
struct SpriteWaypoint {
  int x;
  int y;
  short animation;
  short reserved_0a;
  short region;
  short scale;
};

/** State of a sprite walking its waypoint list. */
struct SpritePath {
  union {
    struct {
      short x;
      short y;
    } position;
    int packed_position;
  };
  int reserved_04;
  int next_waypoint;
  int waypoint_count;
  SpriteWaypoint *waypoints;
  int animation_group;
  void (*on_complete)(Object *object);
  int callback_data;
};

/** The four screen bounds copied to the sprite's previous-bounds record. */
struct SpriteBounds {
  short left;
  short top;
  short right;
  short bottom;
};

/** @brief Advances active sprite animations and movement paths. */
void sprite_update_all(void * /* table */, int mode)
{
  void adminmnu_set_layer(int sprite, undefined4 depth);
  void newwins_sprite_show(int sprite);
  void newwins_mark_overlapped(int sprite, uint flags, int *bounds, int arg);
  undefined4 sprite_275f4(int sprite);
  undefined4 sprite_275d0(int sprite);
  undefined4 newwins_sprite_get_object(int sprite);
  Object *object_find_action_square(int region);
  void sprite_run_script(int sprite);
  void sprite_24492(int sprite, int animation);
  int sprite;
  SpritePath *path;
  int previous_update;
  unsigned deferred_update;
  unsigned modifiers;
  int ignore_fast_forward;

  previous_update = g_sprite_update_busy;
  if (g_sprite_update_busy == 0) {
    g_sprite_update_deferred = 0;
    deferred_update = g_sprite_update_deferred;
    g_sprite_update_busy = 1;
  }
  modifiers = bios_kbd_access(2) & 3;
  if (mode == 5) {
    modifiers = 0;
    mode = 1;
  }
  if (modifiers != 0) {
    g_sprite_update_depth = g_sprite_update_depth + 1;
    if ((int)g_sprite_update_depth > 0x40) {
      g_sprite_update_depth = 0;
      modifiers = 0;
    }
  }
  else {
    g_sprite_update_depth = 0;
  }
  ignore_fast_forward = (mode != 1 && mode != 6) ? 1 : 0;
  sprite = g_sprite_head;
  while (sprite != 0) {
    path = *(SpritePath **)(sprite + 0xb0);
    if ((modifiers == 0 || path == 0) || ignore_fast_forward) {
      if ((*(unsigned *)(sprite + 0x38) & 4) == 0 && (*(unsigned *)(sprite + 0x38) & 1) != 0) {
        if (*(unsigned *)(sprite + 0x38) & 0x20) {
          if ((int)g_game_clock >= *(int *)(sprite + 0x9c)) {
            *(byte *)(sprite + 0x38) &= 0xdf;
            sprite_run_script(sprite);
          }
        }
        else {
          sprite_run_script(sprite);
        }
      }
    }
    else {
      sprite_run_script(sprite);
      *(byte *)(sprite + 0x14) |= 4;
    }
    if ((path != 0 && (*(volatile short *)(sprite + 0x54) != 0 && *(volatile short *)(sprite + 0x56) != 0)) &&
        (*(unsigned *)(sprite + 0x38) & 1)) {
      switch (mode) {
      case 0: {
        Object *object = *(Object **)(sprite + 0xa4);
        if (object != 0 && (*(int *)object < 0x10 || (*(unsigned *)((char *)object + 5) & 0x80))) {
          sprite_24492(sprite, 0x4e);
        }
        break;
      }
      case 3:
        if ((int)sprite_275d0(sprite) >= 0xc) {
          sprite = *(int *)(sprite + 0xb4);
          continue;
        }
        // An idle sprite also uses the animation for its pending waypoint.
      case 2:
        sprite_24492(sprite, path->animation_group * 0xc + (*(int *)((char *)&path->waypoints[path->next_waypoint] + 6) >> 0x10));
        sprite = *(int *)(sprite + 0xb4);
        continue;
      default:
        if ((*(unsigned *)(sprite + 0x14) & 4) != 0) {
          int difference_x, difference_y, step_x, step_y;
          int speed_divisor;

          difference_x = abs(path->waypoints[path->next_waypoint].x - (int)path->position.x);
          difference_y = abs(path->waypoints[path->next_waypoint].y - (path->packed_position >> 0x10));
          speed_divisor = (int)sprite_275f4(sprite) < 0x96 ? 8 : 10;
          if (difference_x >= difference_y) {
            if (difference_x == 0) {
              step_y = 0;
              step_x = step_y;
            }
            else {
              step_x = (*(int *)(sprite + 0x52) >> 0x10) / speed_divisor;
              if (step_x < 1) {
                step_x = 1;
              }
              step_y = (difference_y * step_x) / difference_x;
            }
          }
          else {
            step_y = (*(int *)(sprite + 0x52) >> 0x10) / speed_divisor;
            if (step_y < 1) {
              step_y = 1;
            }
            step_x = (difference_x * step_y) / difference_y;
          }
          if (path->waypoints[path->next_waypoint].x < (int)path->position.x) {
            step_x = -step_x;
          }
          if (path->waypoints[path->next_waypoint].y < path->packed_position >> 0x10) {
            step_y = -step_y;
          }
          if (path->next_waypoint != 0) {
            difference_x = path->waypoints[path->next_waypoint].x - path->waypoints[path->next_waypoint - 1].x;
            difference_y = path->waypoints[path->next_waypoint].y - path->waypoints[path->next_waypoint - 1].y;
            if ((difference_x != 0) || (difference_y != 0)) {
              if (abs(difference_x) > abs(difference_y)) {
                path->position.x += step_x;
                path->position.y = path->waypoints[path->next_waypoint - 1].y + difference_y *
                    abs((int)path->position.x - path->waypoints[path->next_waypoint - 1].x) / abs(difference_x);
              }
              else {
                path->position.y += step_y;
                path->position.x = path->waypoints[path->next_waypoint - 1].x + difference_x *
                    abs((path->packed_position >> 0x10) - path->waypoints[path->next_waypoint - 1].y) / abs(difference_y);
              }
            }
          }
          if (step_x < 0) {
            if ((int)path->position.x < path->waypoints[path->next_waypoint].x) {
              path->position.x = (short)path->waypoints[path->next_waypoint].x;
            }
          }
          else if (0 < step_x) {
            if (path->waypoints[path->next_waypoint].x < (int)path->position.x) {
              path->position.x = (short)path->waypoints[path->next_waypoint].x;
            }
          }
          if (step_y < 0) {
            if (path->packed_position >> 0x10 < path->waypoints[path->next_waypoint].y) {
              path->position.y = (short)path->waypoints[path->next_waypoint].y;
            }
          }
          else if (0 < step_y) {
            if (path->waypoints[path->next_waypoint].y < path->packed_position >> 0x10) {
              path->position.y = (short)path->waypoints[path->next_waypoint].y;
            }
          }
          if (path->next_waypoint != 0) {
            int segment_x = path->waypoints[path->next_waypoint].x - path->waypoints[path->next_waypoint - 1].x;
            int segment_x_squared = segment_x * segment_x;
            int segment_y = path->waypoints[path->next_waypoint].y - path->waypoints[path->next_waypoint - 1].y;
            int segment_y_squared = segment_y * segment_y;
            int progress_x = (int)path->position.x - path->waypoints[path->next_waypoint - 1].x;
            int progress_x_squared = progress_x * progress_x;
            int progress_y = (path->packed_position >> 0x10) - path->waypoints[path->next_waypoint - 1].y;
            int progress_y_squared = progress_y * progress_y;
            int scale_change = (*(int *)((char *)&path->waypoints[path->next_waypoint] + 0xc) >> 0x10)
                - path->waypoints[path->next_waypoint - 1].scale;
            int segment_length = (int)sqrt((double)(segment_x_squared + segment_y_squared));
            int scale_adjustment;

            if (scale_change && segment_length) {
              scale_adjustment = (int)(sqrt((double)(progress_x_squared + progress_y_squared)) * scale_change /
                                       sqrt((double)(segment_x_squared + segment_y_squared)));
            }
            else {
              scale_adjustment = 0;
            }
            *(int *)(sprite + 0x98) = scale_adjustment + path->waypoints[path->next_waypoint - 1].scale;
          }
          else {
            *(int *)(sprite + 0x98) = *(int *)((char *)path->waypoints + 0xc) >> 0x10;
          }
          *(undefined2 *)(sprite + 0x54) = ((*(unsigned *)(sprite + 0x38) & 2) != 0
              ? ((*(int *)(sprite + 0x4a) >> 0x10) * *(int *)(sprite + 0x98) + 0x80) >> 8
              : (*(int *)(sprite + 0x4a) >> 0x10));
          *(undefined2 *)(sprite + 0x56) = ((*(unsigned *)(sprite + 0x38) & 2) != 0
              ? ((*(int *)(sprite + 0x4c) >> 0x10) * *(int *)(sprite + 0x98) + 0x80) >> 8
              : (*(int *)(sprite + 0x4c) >> 0x10));
          adminmnu_set_layer(sprite,-((path->packed_position >> 0x10) + ((*(unsigned *)(sprite + 0x38) & 2) != 0
              ? ((*(int *)(sprite + 0x70) >> 0x10) * *(int *)(sprite + 0x98) + 0x80) >> 8
              : (*(int *)(sprite + 0x70) >> 0x10))));
          if ((int)path->position.x - ((*(int *)(sprite + 0x52) >> 0x10) / 2) < 0 ||
              ((*(int *)(sprite + 0x52) >> 0x10) / 2) + (int)path->position.x >= (int)g_screen_width ||
              (path->packed_position >> 0x10) < (*(int *)(sprite + 0x54) >> 0x10)) {
            if ((path->position.x > 0x140 && (int)path->position.x < path->waypoints[path->next_waypoint].x) ||
                (path->position.x < 0x140 && (int)path->position.x > path->waypoints[path->next_waypoint].x)) {
              path->position.x = (short)path->waypoints[path->next_waypoint].x;
              path->position.y = (short)path->waypoints[path->next_waypoint].y;
            }
          }
          if (*(int *)(sprite + 0x34) != 0) {
            newwins_mark_overlapped(sprite, 2, (int *)(sprite + 0x20), 0);
            awayteam_update_span_bounds (*(int *)(sprite + 0x16) >> 0x10,*(int *)(sprite + 0x18) >> 0x10, *(int *)(sprite + 0x1a) >> 0x10,*(int *)(sprite + 0x1c) >> 0x10);
          }
          if (0 < path->next_waypoint) {
            *(int *)(sprite + 0xac) = (int)path->waypoints[path->next_waypoint - 1].region;
          }
          *(undefined2 *)(sprite + 0xa8) = *(undefined2 *)(*(int *)(sprite + 0xa4) + 0x10);
          *(undefined2 *)(sprite + 0xaa) = *(undefined2 *)(*(int *)(sprite + 0xa4) + 0x14);
          if ((mode == 6 && *(int *)(sprite + 0xa4) != 0) && object_find_action_square(*(undefined4 *)(sprite + 0xac))) {
            sprite_24492(sprite,0x4e);
          }
          else {
            *(short *)(sprite + 0x50) = ((*(unsigned *)(sprite + 0x38) & 2) != 0
              ? ((*(int *)(sprite + 0x6e) >> 0x10) * *(int *)(sprite + 0x98) + 0x80) >> 8
              : (*(int *)(sprite + 0x6e) >> 0x10)) + (int)path->position.x;
            *(short *)(sprite + 0x52) = ((*(unsigned *)(sprite + 0x38) & 2) != 0
              ? ((*(int *)(sprite + 0x70) >> 0x10) * *(int *)(sprite + 0x98) + 0x80) >> 8
              : (*(int *)(sprite + 0x70) >> 0x10)) + (path->packed_position >> 0x10);
            sprite_24f2f(sprite);
            if (*(int *)(sprite + 0xa4) != 0) {
              *(undefined4 *)(newwins_sprite_get_object(sprite) + 0xc4) = 0xffffffff;
            }
            if ((*(int *)(sprite + 0x4e) >> 0x10) - ((*(int *)(sprite + 0x52) >> 0x10) / 2) < 0) {
              *(short *)(sprite + 0x50) =
                   (short)((*(int *)(sprite + 0x52) >> 0x10) / 2);
            }
            if ((*(int *)(sprite + 0x50) >> 0x10) - (*(int *)(sprite + 0x54) >> 0x10) < 0) {
              *(undefined2 *)(sprite + 0x52) = *(undefined2 *)(sprite + 0x56);
            }
            if ((path->packed_position >> 0x10 == path->waypoints[path->next_waypoint].y) && ((int)path->position.x == path->waypoints[path->next_waypoint].x)) {
              newwins_sprite_show(sprite);
              path->next_waypoint++;
              if (path->next_waypoint >= path->waypoint_count) {
                if (mode == 6) {
                  path->next_waypoint--;
                  sprite_24492(sprite,0x4e);
                }
                else {
                  void (*on_complete)(Object *) = path->on_complete;
                  sprite_24d94(sprite);
                  int previous_screen = g_vmstate->screen;
                  if (on_complete != 0) {
                    on_complete(*(Object **)(sprite + 0xa4));
                  }
                  if (g_vmstate->screen != previous_screen)
                    break;
                }
              }
              else {
                int pending_frames = *(int *)(sprite + 0x90);
                int animation = path->animation_group * 0xc + (*(int *)((char *)&path->waypoints[path->next_waypoint] + 6) >> 0x10);
                if (sprite_275d0(sprite) != animation) {
                  sprite_24492(sprite, animation);
                  do {
                    pending_frames += -1;
                    if (pending_frames <= 0)
                      break;
                    sprite_run_script(sprite);
                  } while (true);
                }
              }
            }
          }
        }
        break;
      case 4:
        break;
      }
      if (g_sprite_update_deferred != 0) {
        g_sprite_update_deferred = 0;
        deferred_update = 1;
        sprite = g_sprite_head;
        continue;
      }
    }
    *(short *)(sprite + 0x18) = (*(int *)(sprite + 0x4e) >> 0x10) - ((*(int *)(sprite + 0x52) >> 0x10) / 2);
    *(short *)(sprite + 0x1a) = *(short *)(sprite + 0x52) - *(short *)(sprite + 0x56);
    *(short *)(sprite + 0x1c) = *(short *)(sprite + 0x18) + *(short *)(sprite + 0x54) + -1;
    *(short *)(sprite + 0x1e) = *(short *)(sprite + 0x52) + -1;
    *(SpriteBounds *)(sprite + 0x20) = *(SpriteBounds *)(sprite + 0x18);
    sprite = *(int *)(sprite + 0xb4);
  }
  g_sprite_update_busy = previous_update;
  if (g_sprite_update_busy != 0) {
    deferred_update = 1;
  }
  g_sprite_update_deferred = deferred_update;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x196e50.
 *  @note DOS VA 0x2754c, 61 bytes. */
void sprite_2754c(undefined4 param_1,int param_2)

{
  int local_14;
  
  for (local_14 = g_sprite_head; local_14 != 0; local_14 = *(int *)(local_14 + 0xb4)) {
    *(int *)(local_14 + 0x9c) = *(int *)(local_14 + 0x9c) - param_2;
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x27589, 56 bytes. */
void sprite_27589(undefined4 param_1,undefined4 param_2)

{
  
  while( true ) {
    if ((sttng_142c8(param_2) & 4) != 0) break;
    newwins_run_window_events(&g_main_window,9);
    sprite_2769f();
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x275d0, 34 bytes. */
undefined4 sprite_275d0(int param_1)

{
  return *(undefined4 *)(param_1 + 0x8c);
}

/** @brief (not yet identified)
 *  @note DOS VA 0x275f4, 34 bytes. */
undefined4 sprite_275f4(int param_1)

{
  return *(undefined4 *)(param_1 + 0x98);
}

/** @brief (not yet identified)
 *  @note DOS VA 0x27618, 34 bytes. */
int sprite_27618(int param_1)

{
  return *(int *)(param_1 + 0x54) >> 0x10;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x2763c, 34 bytes. */
int sprite_2763c(int param_1)

{
  return *(int *)(param_1 + 0x52) >> 0x10;
}

void dbgmenu_tools_start_frame_grabs(void)

{
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x2767d, 17 bytes. */
void sprite_2767d(void)

{
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x2768e, 17 bytes. */
void sprite_2768e(void)

{
  return;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x1876f4.
 *  @note DOS VA 0x2769f, 22 bytes. */
void sprite_2769f(void)

{
  awayteam_343ee();
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x276b5, 21 bytes. */
void sprite_276b5(void)

{
  return;
}
