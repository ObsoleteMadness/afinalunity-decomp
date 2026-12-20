/** @file newwins.cpp */

#define NOPROTO_newwins_icon_map
#define NOPROTO_newwins_1aa2e
#define NOPROTO_newwins_1b598
#define NOPROTO_newwins_1b6a1
#define NOPROTO_newwins_1c7b5
#define NOPROTO_newwins_1c889
#define NOPROTO_newwins_1c917
#define NOPROTO_newwins_1d15b
#define NOPROTO_newwins_1d339
#define NOPROTO_newwins_1d481
#define NOPROTO_newwins_1d575
#define NOPROTO_newwins_1d91a
#define NOPROTO_newwins_1d9f6
#define NOPROTO_newwins_1df96
#define NOPROTO_newwins_1e070
#define NOPROTO_newwins_1e26d
#define NOPROTO_newwins_1e310
#define NOPROTO_newwins_1ee85
#define NOPROTO_newwins_1ef76
#define NOPROTO_newwins_1f09b
#define NOPROTO_newwins_1f442
#define NOPROTO_newwins_1fe10

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <dos.h>
#include <math.h>
#include <sys/stat.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
#include "mouse_poll.h"
#include "win_handler.h"

int runtime_b0b03(...);
int runtime_b290c(...);
int runtime_b5935(...);
int runtime_b595a(...);
void newwins_icon_map(void);
void newwins_1aa2e(void);
int newwins_1b598(undefined4 *param_1,undefined4 *param_2);
void newwins_1b6a1(int param_1,short *param_2);
undefined4 newwins_1c7b5(int param_1,undefined4 param_2,int param_3);
int newwins_1c889(int param_1,int param_2,undefined4 param_3);
undefined4 newwins_1c917(undefined4 param_1,int param_2);

undefined4 newwins_1d15b(undefined4 param_1,int param_2,int param_3);
undefined4 newwins_1d339(undefined4 param_1,int param_2,undefined4 param_3);
undefined4 newwins_1d481(undefined4 param_1,int param_2,int param_3);
undefined4 newwins_1d575(undefined4 param_1,int param_2,int param_3);
undefined4 newwins_1d91a(int param_1,char *param_2);
undefined4 newwins_1d9f6(undefined4 param_1,char *param_2,int *param_3);
undefined4 newwins_1df96(int param_1,int param_2);
undefined4 newwins_1e070(int param_1,int param_2);
undefined4 newwins_1e26d(undefined4 param_1,char *param_2,int *param_3);
undefined4 newwins_1e310(int param_1);
undefined4 newwins_1ee85(undefined4 param_1);
undefined4 newwins_1ef76(undefined4 param_1);
undefined4 newwins_1f09b(int param_1,undefined4 param_2,undefined4 *param_3);
undefined4 newwins_1f442(undefined4 param_1,undefined4 param_2,int *param_3);
undefined4 newwins_1fe10(int param_1,char *param_2);

void newwins_icon_map(void)

{
  char *pcVar1;
  signed char cVar2;
  signed char local_13c [256];
  void *local_3c;
  void *local_38;
  size_t local_34;
  Menu *local_30;
  Menu *local_2c;
  char *local_28;
  int local_24;
  undefined1 local_20 [4];
  int local_1c;
  char *local_18;
  int local_14;
  
  local_3c = util_alloc_zeroed(0x10,"..\\lib\\newwins.cpp",0x8f);
  local_38 = local_3c;
  if (local_3c != (void *)0x0) {
    local_14 = resmgr_21aa9(local_3c,"dialog.mrg");
  }
  else {
    local_14 = 0;
  }
  DAT_0018aa7c = local_14;
  local_34 = 0;
  local_30 = (Menu *)resmgr_2160c("icon.map",(SCRIPT *)&local_24);
  local_28 = &local_30->field0_0x0 + local_24;
  DAT_0018aa80 = 0;
  local_2c = local_30;
  do {
    if (local_2c->field0_0x0 != 0x23) {
      runtime_b5935(local_2c,"%lx %s",local_20,local_13c);
      local_34 = local_34 + strlen(local_13c) + 9;
      DAT_0018aa80 = DAT_0018aa80 + 1;
    }
    local_2c = (Menu *)runtime_b290c(local_2c,10);
  } while ((local_2c != (Menu *)0x0) && (local_2c = (Menu *)((int)local_2c + 1), (uint)local_2c < (uint)local_28));
  DAT_0018aa84 = (undefined4)(_ncalloc(local_34,0xf10fd));
  if (DAT_0018aa84 == 0) {
    sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
  }
  local_18 = (char *)((int)DAT_0018aa84 + DAT_0018aa80 * 8);
  local_2c = local_30;
  local_1c = 0;
  while (local_1c < DAT_0018aa80) {
    if (local_2c->field0_0x0 != 0x23) {
      runtime_b5935(local_2c,"%lx %s",(void *)(local_1c * 8 + (int)DAT_0018aa84),local_18);
      *(char **)((int)DAT_0018aa84 + local_1c * 8 + 4) = local_18;
      do {
        pcVar1 = local_18 + 1;
        cVar2 = *local_18;
        local_18 = pcVar1;
      } while (!!(cVar2));
      local_1c = local_1c + 1;
    }
    local_2c = (Menu *)(runtime_b290c(local_2c,10) + 1);
  }
  resmgr_free(local_30);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x1aa2e, 130 bytes. */
void newwins_1aa2e(void)

{
  Menu *self;
  
  if (DAT_0018aa7c != 0) {
    if (DAT_0018aa7c != 0) {
      self = (Menu *)resmgr_free_entry_data(DAT_0018aa7c,0);
      util_free(self);
    }
    DAT_0018aa7c = 0;
  }
  if (DAT_0018aa84 != 0) {
    sprite_free(DAT_0018aa84,"..\\lib\\newwins.cpp",0xc4);
    DAT_0018aa84 = 0;
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x1aab0, 893 bytes. */
int newwins_1aab0(int *param_1,undefined4 param_2,int param_3,uint param_4)

{
  int local_64;
  int local_40;
  int local_3c;
  int local_38;
  int local_34;
  int local_30;
  byte *local_2c;
  int local_28;
  int local_24;
  int local_20;
  int local_1c;
  uint local_18;
  int local_14;
  
  local_14 = -1;
  local_18 = false;
  local_1c = param_3;
  if (param_1 != (int *)&DAT_0018aa44) {
    *(short *)(param_1 + 8) = *(short *)(*param_1 + 0x20) + (short)param_1[6];
    *(short *)((char *)param_1 + 0x22) = *(short *)(*param_1 + 0x22) + *(short *)((char *)param_1 + 0x1a);
    *(short *)(param_1 + 9) = *(short *)(*param_1 + 0x20) + (short)param_1[7];
    *(short *)((char *)param_1 + 0x26) = *(short *)(*param_1 + 0x22) + *(short *)((char *)param_1 + 0x1e);
  }
  if (((*(unsigned *)((char *)param_1 + 0x15) & 0x10) == 0) || ((byte)param_2 == 8)) {
    if (param_1[10] != 0) {
      if (((((byte)param_2 != 8) && ((byte)param_2 != 9)) && ((byte)param_2 != 5)) && ((byte)param_2 != 10)) {
        if (((*(int *)(local_1c + 0xc) < *(int *)((char *)param_1 + 0x1e) >> 0x10) || (*(int *)((char *)param_1 + 0x22) >> 0x10 < *(int *)(local_1c + 0xc))) || ((*(int *)(local_1c + 0x10) < param_1[8] >> 0x10 || (param_1[9] >> 0x10 < *(int *)(local_1c + 0x10))))) {
          local_20 = 1;
        }
        else {
          local_20 = 0;
        }
        local_24 = local_20;
      }
      if ((param_1[0xb] & 1 << ((byte)param_2 & 0x1f)) != 0) {
        for (local_28 = 0; local_28 < param_1[10]; local_28 = local_28 + 1) {
          local_2c = (byte *)(param_1[0xc] + local_28 * 0x14);
          if (*local_2c == (byte)param_2) {
            switch(*local_2c) {
            case 5:
            case 8:
            case 9:
            case 10:
              if (*(int *)(local_2c + 0x10) != 0) {
                local_14 = (**(code **)(local_2c + 0x10))(param_1,local_2c,param_3);
                local_18 = true;
              }
              break;
            case 6:
              if (((local_24 == 0) && ((*(unsigned *)(param_1 + 5) & 1) == 0))) {
                *(byte *)(param_1 + 5) = *(byte *)(param_1 + 5) | 1;
                if ((*(int *)(local_2c + 0x10) != 0)) {
                  local_14 = (**(code **)(local_2c + 0x10))(param_1,local_2c,param_3);
                  local_18 = true;
                              }
              }
              break;
            case 7:
              if (((local_24 != 0) && ((*(unsigned *)(param_1 + 5) & 1) != 0))) {
                *(byte *)(param_1 + 5) = *(byte *)(param_1 + 5) & 0xfe;
                if ((*(int *)(local_2c + 0x10) != 0)) {
                  local_14 = (**(code **)(local_2c + 0x10))(param_1,local_2c,param_3);
                  local_18 = true;
                              }
              }
              break;
            default:
              if ((local_24 == 0) && (*(int *)(local_2c + 0x10) != 0)) {
                local_14 = (**(code **)(local_2c + 0x10))(param_1,local_2c,param_3);
                local_18 = true;
              }
            }
            if (local_14 != -1) {
              return local_14;
            }
          }
        }
      }
    }
    if ((*(unsigned *)((char *)param_1 + 0x15) & 0x10) == 0) {
      if (((*(unsigned *)((char *)param_1 + 0x15) & 8) != 0) && (((byte)param_2 < 8 || (9 < (byte)param_2)))) {
        param_4 = 2;
      }
      if ((((local_14 == -1) && ((param_4 & 2) != 0)) && (param_1[3] != 0))) {
        local_14 = newwins_1aab0((int *)param_1[3],(int)(signed char)(byte)param_2,param_3,3);
        if ((-1 < local_14)) {
          return local_14;
              }
      }
    }
  }
  if (((local_14 == -1) && ((param_4 & 1) != 0)) && (param_1[2] != 0)) {
    local_38 = newwins_1aab0((int *)param_1[2],(int)(signed char)(byte)param_2,param_3,3);
    local_14 = local_38;
    if (-1 < local_38) goto LAB_0001ae3b;
  }
  if ((param_4 == 0) && (!local_18)) {
    local_14 = -2;
  }
  local_38 = local_14;
LAB_0001ae3b:
  return local_38;
}

int * newwins_1ae45(int *param_1,int param_2,undefined4 param_3,undefined4 param_4,undefined4 param_5
                  ,undefined4 param_6,int param_7)

{
  int iVar1;
  int local_14;
  
  param_1[5] = 4;
  if (param_2 != 0) {
    local_14 = *(int *)(param_2 + 0x10) + -1;
  }
  else {
    local_14 = -100;
  }
  adminmnu_124b8(param_1,local_14);
  *(undefined2 *)(param_1 + 6) = (undefined2)param_3;
  *(undefined2 *)((char *)param_1 + 0x1a) = (undefined2)param_4;
  *(undefined2 *)(param_1 + 7) = (undefined2)param_5;
  *(undefined2 *)((char *)param_1 + 0x1e) = (undefined2)param_6;
  param_1[10] = 0;
  param_1[0xc] = 0;
  param_1[0xb] = 0;
  param_1[0xd] = 0;
  if (param_7 != 0) {
    *(ushort *)(param_1 + 5) |= 0x110;
  }
  iVar1 = DAT_0018a640;
  DAT_0018a640 = DAT_0018a640 + 1;
  *(int **)(&DAT_0018a644 + iVar1 * 4) = param_1;
  param_1[3] = 0;
  param_1[2] = 0;
  param_1[1] = 0;
  *param_1 = param_2;
  if (param_2 == 0) {
    *(undefined2 *)(param_1 + 8) = (undefined2)param_3;
    *(undefined2 *)((char *)param_1 + 0x22) = (undefined2)param_4;
    *(undefined2 *)(param_1 + 9) = (undefined2)param_5;
    *(undefined2 *)((char *)param_1 + 0x26) = (undefined2)param_6;
  }
  else {
    param_1[2] = *(int *)(param_2 + 0xc);
    if (param_1[2] != 0) {
      *(int **)(param_1[2] + 4) = param_1;
    }
    *(int **)(param_2 + 0xc) = param_1;
    DAT_0018aa59 = DAT_0018aa59 | 0x40;
  }
  return param_1;
}

int * newwins_1af91(int *param_1,undefined4 param_2)

{
  Menu *self;
  undefined4 uVar1;
  int local_14;
  
  if (param_1 != (int *)&DAT_0018aa44) {
    for (local_14 = 0; local_14 < DAT_0018a640; local_14 = local_14 + 1) {
      if (*(int **)(&DAT_0018a644 + local_14 * 4) == param_1) {
        *(int *)(&DAT_0018a644 + local_14 * 4) = (&DAT_0018a640)[DAT_0018a640];
        DAT_0018a640 = DAT_0018a640 + -1;
        break;
      }
    }
    while (param_1[3] != 0) {
      if (param_1[3] != 0) {
        self = (Menu *)newwins_1af91((int *)param_1[3],0);
        util_free(self);
      }
    }
    if (param_1[1] != 0) {
      *(int *)(param_1[1] + 8) = param_1[2];
      if (param_1[2] != 0) {
        *(int *)(param_1[2] + 4) = param_1[1];
      }
    }
    else {
      if ((*param_1 != 0)) {
        *(int *)(*param_1 + 0xc) = param_1[2];
        if ((param_1[2] != 0)) {
          *(undefined4 *)(param_1[2] + 4) = 0;
              }
      }
    }
    if (param_1[0xc] != 0) {
      util_free((Menu *)param_1[0xc]);
    }
    DAT_0018aa59 = DAT_0018aa59 | 0x40;
    if (((*(unsigned *)((char *)param_1 + 0x15) & 1) != 0) && (param_1[0xd] != 0)) {
      if (*(int *)(param_1[0xd] + 4) >> 0x10 < 0) {
        uVar1 = config_error_exit_code();
        sttng_fatal_error(1,"Internal Error\n",uVar1);
      }
      newwins_1b6a1((int)(param_1),(short *)(param_1[0xd] + 4));
      if (param_1[0xd] != 0) {
        util_free((Menu *)param_1[0xd]);
      }
    }
  }
  return param_1;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x1b126, 404 bytes. */
void newwins_1b126(int param_1,int *param_2)

{
  int local_40;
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
  int local_14;
  
  if (*(short *)(param_1 + 4) <= (short)param_2[1]) {
    if ((short)*param_2 < *(short *)(param_1 + 4)) {
      local_38 = *(int *)(param_1 + 2) >> 0x10;
      local_28 = 0;
    }
    else {
      local_38 = (int)(short)*param_2;
      local_28 = (int)(short)*param_2 - (*(int *)(param_1 + 2) >> 0x10);
    }
    local_3c = (*(int *)(param_1 + 6) >> 0x10) + (*(int *)(param_1 + 2) >> 0x10) + -1;
    if (*(int *)((char *)param_2 + 2) >> 0x10 < local_3c) {
      local_3c = *(int *)((char *)param_2 + 2) >> 0x10;
    }
    if (local_38 <= local_3c) {
      if (*(short *)((char *)param_2 + 2) < *(short *)(param_1 + 6)) {
        local_34 = *(int *)(param_1 + 4);
        local_24 = 0;
      }
      else {
        local_34 = *param_2;
        local_24 = (*param_2 >> 0x10) - (*(int *)(param_1 + 4) >> 0x10);
      }
      local_34 = local_34 >> 0x10;
      local_40 = (*(int *)(param_1 + 8) >> 0x10) + (*(int *)(param_1 + 4) >> 0x10) + -1;
      if (param_2[1] >> 0x10 < local_40) {
        local_40 = param_2[1] >> 0x10;
      }
      for (local_14 = local_34; local_14 <= local_40; local_14++) {
        memcpy((void *)((&DAT_00150350)[local_14] + local_38), (void *)((*(int *)(param_1 + 6) >> 0x10) * local_24 + param_1 + 0xc + local_28), (local_3c - local_38) + 1);
        local_24++;
      }
    }
  }
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x1b2ba, 40 bytes. */
undefined * newwins_1b2ba(undefined4 param_1,undefined4 *param_2)

{
  *param_2 = DAT_0018a640;
  return &DAT_0018a644;
}

void newwins_1b2e2(int param_1,uint param_2,int *param_3,int param_4)

{
  int iVar1;
  int iVar2;
  undefined2 local_40;
  undefined2 local_3e;
  undefined2 local_3c;
  undefined2 local_3a;
  int local_38;
  int local_34;
  int local_30;
  int local_2c;
  int local_28;
  int local_24;
  int local_20;
  int local_1c;
  undefined *local_18;
  int local_14;
  
  if (((*(unsigned *)(param_1 + 0x2d) & 1) != 0) && ((*(unsigned *)(param_1 + 0x15) & 2) == 0)) {
    for (local_14 = 0; local_14 < DAT_0018a640; local_14 = local_14 + 1) {
      local_18 = *(undefined **)(&DAT_0018a644 + local_14 * 4);
      if ((local_18 != &DAT_0018aa44) && ((*(uint *)(local_18 + 0x14) & param_2) != param_2)) {
        if ((param_4 == 0) && (((*(unsigned *)(param_1 + 0x15) & 0x20) != 0 && ((param_2 & 8) == 0)))) {
          iVar1 = newwins_20d78(param_1);
          iVar2 = newwins_20d78(local_18);
          if (iVar1 < iVar2) goto LAB_0001b30e;
        }
        if ((*(unsigned *)(param_1 + 0x15) & 4) == 0) {
          if ((local_18[0x15] & 4) != 0) {
            iVar1 = newwins_20d78(param_1);
            iVar2 = newwins_20d78(local_18);
            if (iVar1 < iVar2) goto LAB_0001b30e;
          }
LAB_0001b3f3:
          if ((((*(short *)(local_18 + 0x20) <= (short)param_3[1]) && ((short)*param_3 <= *(short *)(local_18 + 0x24))) && (*(short *)(local_18 + 0x22) <= *(short *)((char *)param_3 + 6))) && (*(short *)((char *)param_3 + 2) <= *(short *)(local_18 + 0x26))) {
            if ((((param_2 & 8) != 0) && ((local_18[0x15] & 1) != 0)) && (*(int *)(local_18 + 0x34) != 0)) {
              local_38 = *(int *)(*(int *)(local_18 + 0x34) + 2) >> 0x10;
              local_30 = (*(int *)(*(int *)(local_18 + 0x34) + 6) >> 0x10) + local_38 + -1;
              local_34 = *(int *)(*(int *)(local_18 + 0x34) + 4) >> 0x10;
              local_2c = (*(int *)(*(int *)(local_18 + 0x34) + 8) >> 0x10) + local_34 + -1;
              if ((short)*param_3 < local_38) {
                local_28 = local_38;
              }
              else {
                local_28 = (int)(short)*param_3;
              }
              local_40 = (undefined2)local_28;
              if (*param_3 >> 0x10 < local_34) {
                local_24 = local_34;
              }
              else {
                local_24 = *param_3 >> 0x10;
              }
              local_3e = (undefined2)local_24;
              if (local_30 < *(int *)((char *)param_3 + 2) >> 0x10) {
                local_20 = local_30;
              }
              else {
                local_20 = *(int *)((char *)param_3 + 2) >> 0x10;
              }
              local_3c = (undefined2)local_20;
              if (local_2c < param_3[1] >> 0x10) {
                local_1c = local_2c;
              }
              else {
                local_1c = param_3[1] >> 0x10;
              }
              local_3a = (undefined2)local_1c;
              newwins_1b126(*(undefined4 *)(local_18 + 0x34),&local_40);
            }
            if (((local_18[0x2d] & 1) != 0) && ((local_18[0x15] & 2) == 0)) {
              *(uint *)(local_18 + 0x14) = *(uint *)(local_18 + 0x14) | param_2 & 0xfffffff7;
              newwins_1b2e2((int)local_18,param_2 & 0xfffffff7,(int *)(local_18 + 0x20),0);
            }
          }
        }
        else if ((local_18[0x15] & 4) == 0) {
          iVar1 = newwins_20d78(param_1);
          iVar2 = newwins_20d78(local_18);
          if (iVar2 <= iVar1) goto LAB_0001b3f3;
        }
      }
LAB_0001b30e: ;
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x1b598, 69 bytes. */
int newwins_1b598(undefined4 *param_1,undefined4 *param_2)

{
  int local_1c;
  undefined4 local_18;
  int local_14;
  
  local_18 = *param_1;
  local_14 = newwins_20d78(*param_2);
  local_1c = newwins_20d78(local_18);
  return local_14 - local_1c;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x1b5dd, 196 bytes. */
void newwins_1b5dd(undefined4 *param_1,uint param_2,undefined4 param_3,code *param_4)

{
  undefined4 uVar1;
  uint local_2c;
  uint local_28;
  uint local_24;
  undefined4 *local_20;
  undefined4 *local_1c;
  undefined4 *local_18;
  int local_14;
  
  local_24 = false;
  local_2c = 0;
  local_20 = param_1;
  while (local_28 = local_2c, local_1c = local_20, local_2c < param_2) {
    while( true ) {
      local_1c++;
      local_28++;
      if (param_2 <= local_28) break;
      local_14 = (*param_4)(local_20,local_1c);
      if (0 < local_14) {
        uVar1 = *local_20;
        for (local_18 = local_20; local_18 < local_1c; local_18++) {
          *local_18 = local_18[1];
        }
        *local_18 = uVar1;
        local_24 = true;
      }
    }
    if (!(local_24)) {
      local_2c++;
      local_20++;
    }
    else {
      local_24 = false;
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x1b6a1, 230 bytes. */
void newwins_1b6a1(int param_1,short *param_2)

{
  undefined2 local_28;
  undefined2 local_26;
  undefined2 local_24;
  undefined2 local_22;
  undefined4 local_20;
  int local_1c;
  undefined4 local_18;
  int local_14;
  
  local_18 = CONCAT22((undefined2)((uint)param_2 >> 0x10),*param_2);
  local_1c = CONCAT22((undefined2)((uint)param_2 >> 0x10),*param_2 + param_2[2]) + -1;
  local_20 = CONCAT22((undefined2)((uint)param_2 >> 0x10),param_2[1]);
  local_14 = CONCAT22((undefined2)((uint)param_2 >> 0x10),param_2[1] + param_2[3]) + -1;
  if (param_2[1] < 0) {
    sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
  }
  local_28 = (undefined2)local_18;
  local_26 = (undefined2)local_20;
  local_24 = (undefined2)local_1c;
  local_22 = (undefined2)local_14;
  newwins_1b2e2(param_1,4,&local_28,0);
  newwins_1b126(*(undefined4 *)(param_1 + 0x34),&local_28);
  awayteam_update_span_bounds ((int)(short)local_18,(int)(short)local_20,(int)(short)local_1c,(int)(short)local_14);
  if ((*(unsigned *)(param_1 + 0x14) & 0x20) != 0) {
    util_free(*(Menu **)(param_1 + 0x34));
    *(undefined4 *)(param_1 + 0x34) = 0;
  }
  return;
}

/** Saved pixels and their capture rectangle for an overlapping window. */
struct WindowBackingStore {
  int capacity;
  short left;
  short top;
  short width;
  short height;
  unsigned char pixels[1];
};

/** The parent window position used when translating child rectangles. */
struct WindowAnchor {
  char reserved_00[0x20];
  short x;
  short y;
};

/** A managed window's bounds before and after translation to screen coordinates. */
struct WindowDispatchEntry {
  WindowAnchor *parent;
  char reserved_04[0x10];
  union {
    unsigned int value;
    unsigned char bytes[4];
  } status;
  short local_left;
  short local_top;
  short local_right;
  short local_bottom;
  short screen_left;
  short screen_top;
  short screen_right;
  short screen_bottom;
  char reserved_28[0xc];
  WindowBackingStore *backing_store;
};

#define g_managed_windows ((WindowDispatchEntry **)&DAT_0018a644)
#define g_managed_window_count DAT_0018a640
#define g_root_window ((WindowDispatchEntry *)&DAT_0018aa44)

/** Scratch state for translating, clipping, and repainting windows. */
struct WindowRefreshFrame {
  WindowDispatchEntry *capture_window;  /**< Window saved before invoking the capture routine. */
  int width;
  int height;
  int needed_bytes;
  int dirty_below;
  unsigned int repaint_mask;
  int below;
  short *bounds;
  WindowDispatchEntry *window;
  WindowDispatchEntry *occluder;
  int index;
  int old_left;
  int old_top;
};

/** Update managed window bounds, saved backgrounds, and paint events.
 *  @note DOS VA 0x1b787, 1635 bytes. */
void newwins_refresh_and_paint(int *result)
{
  WindowRefreshFrame frame;

  for (frame.index = 0; frame.index < (int)g_managed_window_count; ++frame.index) {
    frame.window = g_managed_windows[frame.index];
    if (g_root_window != frame.window) {
      frame.window->screen_left = frame.window->parent->x + frame.window->local_left;
      frame.window->screen_top = frame.window->parent->y + frame.window->local_top;
      frame.window->screen_right = frame.window->parent->x + frame.window->local_right;
      frame.window->screen_bottom = frame.window->parent->y + frame.window->local_bottom;
    }
  }
  if ((g_root_window->status.value & 0x4000)) {
    newwins_1b5dd(&DAT_0018a644, g_managed_window_count, 4, newwins_1b598);
    DAT_0018aa59 &= 0xbf;
  }

  /* Suppress paint requests for windows that are fully covered. */
  frame.occluder = 0;
  for (frame.index = 0; frame.index < (int)g_managed_window_count; ++frame.index) {
    frame.window = g_managed_windows[frame.index];
    if ((frame.window->status.value & 0x200) == 0) {
      if ((frame.window->status.value & 0x10) != 0) {
        newwins_1b2e2((int)frame.window, 10, (int *)&frame.window->screen_left, 0);
        if ((frame.window->status.value & 0x2000) != 0) {
          frame.occluder = frame.window;
          for (frame.below = frame.index - 1; frame.below >= 0; frame.below--) {
            frame.bounds = &g_managed_windows[frame.below]->screen_left;
            if (frame.bounds[0] >= frame.window->screen_left && frame.bounds[2] <= frame.window->screen_right &&
                frame.bounds[1] >= frame.window->screen_top && frame.bounds[3] <= frame.window->screen_bottom) {
              g_managed_windows[frame.below]->status.bytes[0] &= 0xf9;
            }
          }
        }
      }
      else if ((frame.window->status.value & 6) != 0) {
        if ((frame.window->status.value & 0x2000) != 0) {
          frame.occluder = frame.window;
          for (frame.dirty_below = frame.index - 1; frame.dirty_below >= 0; frame.dirty_below--) {
            frame.bounds = &g_managed_windows[frame.dirty_below]->screen_left;
            if (frame.bounds[0] >= frame.window->screen_left && frame.bounds[2] <= frame.window->screen_right &&
                frame.bounds[1] >= frame.window->screen_top && frame.bounds[3] <= frame.window->screen_bottom) {
              frame.repaint_mask = 6;
              if (frame.window->backing_store != 0) {
                frame.repaint_mask |= 8;
              }
              g_managed_windows[frame.dirty_below]->status.value &= ~frame.repaint_mask;
            }
          }
        }
        if (frame.occluder != 0) {
          frame.bounds = &frame.window->screen_left;
          if (frame.bounds[0] < frame.occluder->screen_left || frame.bounds[2] > frame.occluder->screen_right ||
              frame.bounds[1] < frame.occluder->screen_top || frame.bounds[3] > frame.occluder->screen_bottom) {
            newwins_1b2e2((int)frame.window, 10, (int *)&frame.window->screen_left, 0);
          }
        }
        else {
          newwins_1b2e2((int)frame.window, 10, (int *)&frame.window->screen_left, 0);
        }
      }
    }
  }

  /* Restore saved pixels before capturing the new frame.window positions. */
  for (frame.index = 0; frame.index < (int)g_managed_window_count; ++frame.index) {
    frame.window = g_managed_windows[frame.index];
    if ((frame.window->status.value & 0x108) == 0x108 && frame.window->backing_store != 0) {
      newwins_1b6a1((int)frame.window, &frame.window->backing_store->left);
    }
  }
  for (frame.index = 0; frame.index < (int)g_managed_window_count; ++frame.index) {
    frame.window = g_managed_windows[frame.index];
    if ((frame.window->status.value & 0x310) == 0x110) {
      frame.width = ((int)frame.window->screen_right - frame.window->screen_left) + 1;
      frame.height = ((int)frame.window->screen_bottom - frame.window->screen_top) + 1;
      if (frame.width + frame.height > 2) {
        frame.needed_bytes = frame.width * frame.height + 0xf;
        if (frame.window->backing_store != 0) {
          frame.old_left = -1;
          frame.old_top = -1;
          if (frame.window->backing_store->capacity < frame.needed_bytes) {
            util_free(frame.window->backing_store);
            frame.window->backing_store = (WindowBackingStore *)util_alloc_zeroed_b(frame.needed_bytes, "..\\lib\\newwins.cpp", 0x2e5);
            frame.window->backing_store->width = 0;
          }
          else {
            frame.old_left = (int)frame.window->backing_store->left;
            frame.old_top = (int)frame.window->backing_store->top;
            frame.needed_bytes = frame.window->backing_store->capacity;
          }
        }
        else {
          frame.old_left = -1;
          frame.old_top = -1;
          frame.window->backing_store = (WindowBackingStore *)util_alloc_zeroed_b(frame.needed_bytes, "..\\lib\\newwins.cpp", 0x2f1);
          frame.window->backing_store->width = 0;
        }
        frame.window->backing_store->left = frame.window->screen_left;
        frame.window->backing_store->top = frame.window->screen_top;
        frame.window->backing_store->capacity = frame.needed_bytes;
        if ((int)frame.window->backing_store->left != frame.old_left ||
            (int)frame.window->backing_store->top != frame.old_top ||
            (int)frame.window->backing_store->width != frame.width ||
            (int)frame.window->backing_store->height != frame.height) {
          frame.capture_window = frame.window;
          awayteam_330b6((int)frame.window->backing_store->left,
                         (int)frame.window->backing_store->top,
                         (int)(short)frame.width, (int)(short)frame.height, frame.window->backing_store->pixels, 0);
          frame.window->backing_store->width = (short)frame.width;
          frame.window->backing_store->height = (short)frame.height;
        }
      }
    }
  }

  /* Dispatch paint events until a window supplies a mode result. */
  for (frame.index = 0; frame.index < (int)g_managed_window_count; ++frame.index) {
    frame.window = g_managed_windows[frame.index];
    if ((frame.window->status.value & 6) != 0 && (frame.window->status.value & 0x200) == 0 &&
        frame.window->screen_right > frame.window->screen_left && frame.window->screen_bottom > frame.window->screen_top) {
      *result = newwins_1aab0((int *)frame.window, 8, 0, 0);
      if (*result >= 0) {
        return;
      }
      if ((frame.window->status.value & 4) != 0 && *result != -2) {
        awayteam_update_span_bounds((int)frame.window->screen_left,
                                    (int)frame.window->screen_top,
                                    (int)frame.window->screen_right,
                                    (int)frame.window->screen_bottom);
      }
    }
    frame.window->status.bytes[0] &= 0xc1;
  }
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x18ba74.
 *  @note DOS VA 0x1bdea, 99 bytes.
 *  @note Merged from the DOS and Mac builds (control flow 95% identical). Mac call -> DOS call: movie_189e58 -> util_free.
 */
void newwins_1bdea(undefined4 param_1)

{
  int local_18;
  int local_14;
  
  for (local_18 = 0; local_18 < DAT_0018a640; local_18 = local_18 + 1) {
    local_14 = *(int *)(&DAT_0018a644 + local_18 * 4);
    if (*(int *)(local_14 + 0x34) != 0) {
      util_free(*(Menu **)(local_14 + 0x34));
      *(undefined4 *)(local_14 + 0x34) = 0;
      *(byte *)(local_14 + 0x14) |= 0x14;
    }
  }
  return;
}

#define DAT_0018aa8c (*(code **)&DAT_0018aa8c)
#ifndef HAVE_BLK_30
#define HAVE_BLK_30 1
struct BLK_30 { unsigned long d[12]; };
#endif
/** Input dispatch state, including the synthesized mouse click for Enter. */
struct WindowDispatchFrame {
  int post_update_result;
  unsigned int finish_sprite_mode;
  MousePollState keyboard_click;
  int *key_event;
  signed char motion_event;
  char reserved_2b[3];
  int suppressed_presses;
  int window_index;
  WindowDispatchEntry *window;
  unsigned int saved_sprite_mode;
  int result;
  int pending_mode;
  unsigned int finish_mode;
  int repeat_click;
};

extern MousePollState window_mouse;             /* DOS 0x18aac0 */
extern MousePollState window_previous_mouse;    /* DOS 0x18aa90 */
extern WindowDispatchEntry *window_entries[];  /* DOS 0x18a644 */
extern int window_count;                        /* DOS 0x18a640 */
extern int window_left_presses;                        /* DOS 0x18aae0 */
extern int window_left_releases;                       /* DOS 0x18aae4 */
extern int window_right_presses;                       /* DOS 0x18aae8 */
extern int window_right_releases;                      /* DOS 0x18aaec */

/* The DOS caller sign-extends the event byte into the dispatcher's 32-bit stack argument. */
int window_dispatch_event(int *window, signed char event, void *data, unsigned int phase);
#pragma aux window_dispatch_event "W?newwins_1aab0$n(pniuliui)i"

/** Run the window input loop or refresh sprites, as selected by the caller's mode.
 *  @note DOS VA 0x1be4d, 2029 bytes. */
int newwins_run_window_events(undefined4 context, int mode)
{
  WindowDispatchFrame frame;

  frame.result = -1;
  frame.pending_mode = mode;
  frame.finish_mode = 1;
  frame.repeat_click = 0;
  frame.saved_sprite_mode = DAT_0018a63c;
  switch (frame.pending_mode) {
  case 0:
    DAT_0018a63c = 1;
    break;
  case 5:
    DAT_0018a63c = 1;
    frame.pending_mode = 0;
    break;
  case 7:
    frame.pending_mode = 0;
    DAT_0018a63c = 4;
    break;
  case 9:
    frame.pending_mode = 0;
    mode = 0;
    DAT_0018a63c = 6;
    break;
  case 1:
    DAT_0018a63c = 0;
    util_27af4(&window_mouse);
    mouse_poll(&window_mouse);
    window_mouse.x = (unsigned int)-1;
    window_mouse.y = (unsigned int)-1;
    break;
  case 6:
    DAT_0018a63c = 0;
    frame.finish_mode = 0;
    util_27af4(&window_mouse);
    mouse_poll(&window_mouse);
    window_mouse.x = (unsigned int)-1;
    window_mouse.y = (unsigned int)-1;
    break;
  case 2:
    DAT_0018a63c = 1;
    util_27af4(&window_mouse);
    mouse_poll(&window_mouse);
    break;
  case 3:
    DAT_0018a63c = 1;
    sprite_update_all(&DAT_0020fa10,DAT_0018a63c);
    for (frame.window_index = 0; frame.window_index < window_count; ++frame.window_index) {
      frame.window = window_entries[frame.window_index];
      if ((WindowDispatchEntry *)&DAT_0018aa44 != frame.window) {
        frame.window->screen_left = frame.window->parent->x + frame.window->local_left;
        frame.window->screen_top = frame.window->parent->y + frame.window->local_top;
        frame.window->screen_right = frame.window->parent->x + frame.window->local_right;
        frame.window->screen_bottom = frame.window->parent->y + frame.window->local_bottom;
      }
    }
    DAT_0018a63c = frame.saved_sprite_mode;
    return frame.result;
  case 4:
    DAT_0018a63c = 3;
    frame.finish_mode = 3;
    frame.pending_mode = 0;
    mode = 0;
    break;
  case 8:
    DAT_0018a63c = 0;
    frame.finish_mode = 0;
    frame.pending_mode = 0;
    mode = 0;
    break;
  }

dispatch_events:
  if (frame.pending_mode == 0) goto finish_dispatch;
  if (DAT_0018aa88 == 0) {
    sprite_update_all(&DAT_0020fa10,DAT_0018a63c);
    newwins_refresh_and_paint(&frame.result);
    sprite_2769f();
    if (frame.result < 0 && DAT_0018aa8c) {
      frame.result = (*DAT_0018aa8c)(context, 0, 0);
      if (frame.result >= 0) goto finish_dispatch;
    }
  }
  awayteam_3bc19(1);
  frame.result = window_dispatch_event((int *)&DAT_0018aa44,10,&frame.pending_mode,3);
  if (frame.result >= 0 || frame.result == -3) goto finish_dispatch;
  /* Preserve the last position before polling and draining button events. */
  window_previous_mouse = window_mouse;
  mouse_poll(&window_mouse);
  if (frame.repeat_click != 0) {
    frame.repeat_click = 0;
    if (window_left_releases != 0) {
      --window_left_releases;
    }
    else {
      ++window_left_presses;
    }
  }
  while (window_left_presses > 0 || window_left_releases > 0) {
    if (DAT_0018aa88 == 0) {
      if (window_left_presses > 0) {
        frame.result = window_dispatch_event((int *)&DAT_0018aa44,3,&window_mouse,3);
        if (frame.result >= 0 || frame.result == -3) goto after_left_button;
        if (frame.result == -4) {
          frame.repeat_click = 1;
        }
        else if (frame.result == -5) {
          frame.suppressed_presses = window_left_presses - 1;
          window_left_presses = window_left_presses - frame.suppressed_presses;
          window_left_releases = window_left_releases - frame.suppressed_presses;
          if (window_left_releases < 0) {
            window_left_releases = 0;
          }
        }
        --window_left_presses;
      }
    }
    else {
      window_left_presses = 0;
    }
    if (0 < window_left_releases) {
      frame.result = window_dispatch_event((int *)&DAT_0018aa44,4,&window_mouse,3);
      if (frame.result >= 0 || frame.result == -3) goto after_left_button;
      --window_left_releases;
      frame.repeat_click = 0;
    }
    if ((DAT_0018aa88 == 0) && (frame.result < 0)) {
      sprite_update_all(&DAT_0020fa10,DAT_0018a63c);
    }
    newwins_refresh_and_paint(&frame.result);
    sounds_sound_confused();
  }
after_left_button:
  if (frame.result >= 0 || frame.result == -3) goto finish_dispatch;
  while (window_right_presses > 0 || window_right_releases > 0) {
    if (0 < window_right_presses) {
      frame.result = window_dispatch_event((int *)&DAT_0018aa44,0xb,&window_mouse,3);
      if (frame.result >= 0 || frame.result == -3) goto after_right_button;
      --window_right_presses;
    }
    if (0 < window_right_releases) {
      frame.result = window_dispatch_event((int *)&DAT_0018aa44,0xc,&window_mouse,3);
      if (frame.result >= 0 || frame.result == -3) goto after_right_button;
      --window_right_releases;
    }
    if ((DAT_0018aa88 == 0) && (frame.result < 0)) {
      sprite_update_all(&DAT_0020fa10,DAT_0018a63c);
    }
    newwins_refresh_and_paint(&frame.result);
    sounds_sound_confused();
  }
after_right_button:
  if (frame.result >= 0 || frame.result == -3) goto finish_dispatch;
  if (window_mouse.x != window_previous_mouse.x || window_mouse.y != window_previous_mouse.y) {
    if (DAT_0018aa88 == 0) {
      window_dispatch_event((int *)&DAT_0018aa44,7,&window_mouse,3);
      window_dispatch_event((int *)&DAT_0018aa44,6,&window_mouse,3);
    }
    if (window_mouse.buttons == 0) {
      frame.motion_event = '\x02';
    }
    else {
      frame.motion_event = '\x01';
    }
    frame.result = window_dispatch_event((int *)&DAT_0018aa44,frame.motion_event,&window_mouse,3);
    if (frame.result >= 0 || frame.result == -3) goto finish_dispatch;
  }
  if (DAT_0018aa88 == 0) {
    frame.key_event = (int *)key_read_struct();
    if (*frame.key_event <= 0 && frame.key_event[2] == 0) goto reset_key_repeat;
    if ((DAT_0018a634 != *frame.key_event) || (0x48 < runtime_b595a(DAT_0018a634 - g_game_clock))) {
      DAT_0018a634 = g_game_clock;
      frame.result = window_dispatch_event((int *)&DAT_0018aa44,5,frame.key_event,3);
      if (frame.result >= 0 || frame.result == -3) goto finish_dispatch;
      /* Enter activates the focused control using synthetic press and release events. */
      if (*frame.key_event == 0xd) {
        frame.keyboard_click = window_mouse;
        frame.keyboard_click.buttons = 0;
        frame.result = window_dispatch_event((int *)&DAT_0018aa44,3,&frame.keyboard_click,3);
        if (frame.result >= 0 || frame.result == -3) goto finish_dispatch;
        frame.result = window_dispatch_event((int *)&DAT_0018aa44,4,&frame.keyboard_click,3);
        if (frame.result >= 0 || frame.result == -3) goto finish_dispatch;
      }
    }
  }
  goto dispatch_events;

reset_key_repeat:
  DAT_0018a634 = 0;
  goto dispatch_events;

finish_dispatch:
  if (DAT_0018aa88 == 0) {
    if (frame.pending_mode == 1) {
      frame.finish_sprite_mode = 2;
    }
    else {
      frame.finish_sprite_mode = frame.finish_mode;
    }
    sprite_update_all(&DAT_0020fa10,frame.finish_sprite_mode);
    if ((frame.result < 0) && (((mode == 0 || (mode == 1)) || (mode == 5)))) {
      frame.post_update_result = -1;
      newwins_refresh_and_paint(&frame.post_update_result);
      if ((frame.post_update_result >= 0) && (frame.result < 0)) {
        frame.result = frame.post_update_result;
      }
      if (mode != 5) {
        sprite_2769f();
      }
    }
    sounds_sound_confused();
  }
  DAT_0018a63c = frame.saved_sprite_mode;
  return frame.result;
}
#undef DAT_0018aa8c

undefined4 newwins_1c63a(int param_1,byte *param_2)

{
  Menu *self;
  void *dst;
  undefined4 *puVar1;
  
  self = *(Menu **)(param_1 + 0x30);
  dst = util_alloc_zeroed_b((*(int *)(param_1 + 0x28) + 1) * 0x14,"..\\lib\\newwins.cpp",0x44d);
  if (self != (Menu *)0x0) {
    if (*(int *)(param_1 + 0x28) != 0) {
      memcpy(dst,self,*(int *)(param_1 + 0x28) * 0x14);
    }
    util_free(self);
  }
  DAT_0018aaf0 = DAT_0018aaf0 + 1;
  *(int *)(param_2 + 4) = DAT_0018aaf0;
  puVar1 = (undefined4 *)(*(int *)(param_1 + 0x28) * 0x14 + (int)dst);
  *puVar1 = *(undefined4 *)param_2;
  puVar1[1] = *(undefined4 *)(param_2 + 4);
  puVar1[2] = *(undefined4 *)(param_2 + 8);
  puVar1[3] = *(undefined4 *)(param_2 + 0xc);
  puVar1[4] = *(undefined4 *)(param_2 + 0x10);
  *(void **)(param_1 + 0x30) = dst;
  *(uint *)(param_1 + 0x2c) = *(uint *)(param_1 + 0x2c) | 1 << (*param_2 & 0x1f);
  *(int *)(param_1 + 0x28) = *(int *)(param_1 + 0x28) + 1;
  return *(undefined4 *)(param_2 + 4);
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x18c4d4.
 *  @note DOS VA 0x1c6fc, 185 bytes. */
void newwins_1c6fc(int param_1,int param_2)

{
  undefined4 *puVar1;
  undefined4 *puVar2;
  int local_18;
  uint local_14;
  
  local_18 = 0;
  do {
    if (*(int *)(param_1 + 0x28) <= local_18) {
LAB_0001c76c:
      local_14 = 0;
      for (local_18 = 0; local_18 < *(int *)(param_1 + 0x28); local_18 = local_18 + 1) {
        local_14 = local_14 | 1 << (*(byte *)(*(int *)(param_1 + 0x30) + local_18 * 0x14) & 0x1f);
      }
      *(uint *)(param_1 + 0x2c) = local_14;
      return;
    }
    if (*(int *)(*(int *)(param_1 + 0x30) + local_18 * 0x14 + 4) == param_2) {
      if (*(int *)(param_1 + 0x28) + -1 != local_18) {
        puVar1 = (undefined4 *)(*(int *)(param_1 + 0x30) + (*(int *)(param_1 + 0x28) + -1) * 0x14);
        puVar2 = (undefined4 *)(local_18 * 0x14 + *(int *)(param_1 + 0x30));
        *puVar2 = *puVar1;
        puVar2[1] = puVar1[1];
        puVar2[2] = puVar1[2];
        puVar2[3] = puVar1[3];
        puVar2[4] = puVar1[4];
      }
      *(int *)(param_1 + 0x28) = *(int *)(param_1 + 0x28) + -1;
      goto LAB_0001c76c;
    }
    local_18 = local_18 + 1;
  } while( true );
}

/** @brief (not yet identified)
 *  @note DOS VA 0x1c7b5, 212 bytes. */
undefined4 newwins_1c7b5(int param_1,undefined4 param_2,int param_3)

{
  int local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  local_18 = param_1;
  if ((*(unsigned *)(local_18 + 0x15) & 0x10) != 0) {
    local_14 = *(int *)(local_18 + 0x40);
  }
  else {
    if (*(int *)(local_18 + 0x44) != 0) {
      local_20 = *(int *)(local_18 + 0x3c);
    }
    else {
      local_20 = *(int *)(local_18 + 0x38);
    }
    local_14 = local_20;
  }
  if (local_14 != 0) {
    awayteam_36113(*(int *)(local_18 + 0x1e) >> 0x10,*(int *)(local_18 + 0x20) >> 0x10,local_14);
  }
  awayteam_update_span_bounds (*(int *)(local_18 + 0x1e) >> 0x10,*(int *)(local_18 + 0x20) >> 0x10, *(int *)(local_18 + 0x22) >> 0x10,*(int *)(local_18 + 0x24) >> 0x10);
  if (((*(unsigned *)(local_18 + 0x15) & 0x10) == 0) && (param_3 != 0)) {
    *(byte *)(local_18 + 0x14) |= 4;
    sprite_2769f();
  }
  return 0xffffffff;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x1c889, 142 bytes. */
int newwins_1c889(int param_1,int param_2,undefined4 param_3)

{
  int iVar1;
  
  *(undefined4 *)(param_1 + 0x44) = 1;
  newwins_1c7b5(param_1,param_2,param_1);
  cpputils_14804(1);
  iVar1 = (**(code **)(param_2 + 0xc))(param_1,param_2,param_3);
  *(undefined4 *)(param_1 + 0x44) = 0;
  if (iVar1 < 0) {
    newwins_1c7b5(param_1,param_2,0);
  }
  return iVar1;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x1c917, 66 bytes. */
undefined4 newwins_1c917(undefined4 param_1,int param_2)

{
  if (*(int *)(param_2 + 0xc) == 0) {
    awaycurs_3d791(1);
  }
  else {
    awaycurs_3d791(0);
  }
  return 0xffffffff;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x18c788.
 *  @note DOS VA 0x1c959, 260 bytes. */
int * newwins_1c959(int *param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4,
                  undefined4 param_5,undefined4 param_6,int param_7,int param_8,int param_9,
                  undefined4 param_10)

{
  WinHandler handler = {0};
  
  param_1 = newwins_1ae45(param_1,param_2,param_3,param_4,param_5,param_6,0);
  param_1[0xe] = param_7;
  param_1[0xf] = param_8;
  param_1[0x10] = param_9;
  param_1[0x11] = 0;
  param_1[0x12] = awaycurs_3d791(0xffffffff);
  handler.event = 8;
  handler.arg = (long)param_1;
  handler.callback = (void *)newwins_1c7b5;
  newwins_1c63a(param_1, &handler);
  handler.event = 3;
  handler.arg = param_10;
  handler.callback = (void *)newwins_1c889;
  newwins_1c63a(param_1, &handler);
  handler.event = 6;
  handler.arg = 0;
  handler.callback = (void *)newwins_1c917;
  newwins_1c63a(param_1, &handler);
  handler.event = 7;
  handler.arg = 1;
  newwins_1c63a(param_1, &handler);
  return param_1;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x18c8ac.
 *  @note DOS VA 0x1ca5d, 121 bytes. */
void newwins_1ca5d(int param_1,undefined4 *param_2,undefined4 *param_3,undefined4 *param_4)

{
  undefined4 uVar1;
  
  if (param_2 != (undefined4 *)0x0) {
    uVar1 = *(undefined4 *)(param_1 + 0x38);
    *(undefined4 *)(param_1 + 0x38) = *param_2;
    *param_2 = uVar1;
  }
  if (param_3 != (undefined4 *)0x0) {
    uVar1 = *(undefined4 *)(param_1 + 0x3c);
    *(undefined4 *)(param_1 + 0x3c) = *param_3;
    *param_3 = uVar1;
  }
  if (param_4 != (undefined4 *)0x0) {
    uVar1 = *(undefined4 *)(param_1 + 0x40);
    *(undefined4 *)(param_1 + 0x40) = *param_4;
    *param_4 = uVar1;
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x1cad6, 77 bytes. */
int * newwins_1cad6(int param_1,undefined4 param_2)

{
  
  while( true ) {
    if (awaycurs_3d791(0xffffffff) <= *(int *)(param_1 + 0x48)) break;
    awaycurs_3d791(0);
  }
  return newwins_1af91(param_1,1);
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x18c984.
 *  @note DOS VA 0x1cb23, 97 bytes. */
char * newwins_1cb23(int param_1)

{
  int local_14;
  
  local_14 = 0;
  while( true ) {
    if (DAT_0018aa80 <= local_14) {
      return "deficon.spr";
    }
    if (*(int *)(local_14 * 8 + DAT_0018aa84) == param_1) break;
    local_14 = local_14 + 1;
  }
  return *(char **)(local_14 * 8 + DAT_0018aa84 + 4);
}

int * newwins_1cb84(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4,
                  int param_5)

{
  int *piVar1;
  int iVar2;
  
  piVar1 = newwins_1ae45(param_1,param_2,param_3,param_4,param_3,param_4,1);
  piVar1[0x16] = 2;
  piVar1[0x17] = 8;
  piVar1[0x18] = 0x10;
  piVar1[0x19] = 0;
  piVar1[0x1a] = 0;
  piVar1[0x1b] = 0;
  piVar1[0x1c] = 0;
  piVar1[0x10] = -1;
  piVar1[0x11] = -1;
  iVar2 = piVar1[0x18] >> 0x1f;
  piVar1[0x1d] = (int)((piVar1[0x18] + iVar2 * -4) - (uint)(iVar2 << 1 < 0)) >> 2;
  *(short *)(piVar1 + 0x1e) = (short)param_3;
  *(short *)((char *)piVar1 + 0x7a) = (short)param_4;
  *(short *)(piVar1 + 0x1f) = (short)param_3;
  *(short *)((char *)piVar1 + 0x7e) = (short)param_4;
  piVar1[0x14] = param_5;
  adminmnu_124b8(piVar1,0xfffff830);
  *(byte *)((char *)piVar1 + 0x15) |= 0x28;
  piVar1[0x20] = g_game_clock;
  return piVar1;
}

int * newwins_1cc98(int param_1,undefined4 param_2)

{
  int iVar1;
  
  *(byte *)(param_1 + 0x15) &= 0xdf;
  newwins_1b2e2(param_1,4,param_1 + 0x20,1);
  iVar1 = g_game_clock - *(int *)(param_1 + 0x80);
  g_game_clock = *(undefined4 *)(param_1 + 0x80);
  do {
  } while (key_read() != 0);
  sprite_2754c(&DAT_0020fa10,iVar1);
  return newwins_1af91(param_1,1);
}

/** Sprite index and size from one tile in a window's border theme. */
struct WindowBorderTile {
  signed char sprite;
  signed char width;
  signed char height;
};

/** Four corner tiles followed by the four repeating edge tiles. */
struct WindowBorderTheme {
  WindowBorderTile upper_left;
  WindowBorderTile upper_right;
  WindowBorderTile lower_left;
  WindowBorderTile lower_right;
  WindowBorderTile top;
  WindowBorderTile bottom;
  WindowBorderTile left;
  WindowBorderTile right;
};

/** Window rectangle and border theme used to render a themed frame. */
struct BorderedWindow {
  char reserved00[0x20];
  short left;
  short top;
  short right;
  short bottom;
  char reserved28[0x28];
  WindowBorderTheme *theme;
};

#define BORDER_COORD(window, edge) (*(int *)((char *)&(window)->edge - 2) >> 16)
#define BORDER_SIZE(field) (*(int *)((char *)&(field) - 3) >> 24)

/** Fills a window and tiles its four edges and corners from the border theme.
 *  @note DOS VA 0x1cd1d, 1086 bytes.
 */
undefined4 newwins_draw_themed_frame(BorderedWindow *window)
{
  BorderedWindow *record;
  int position;
  int end;
  WindowBorderTheme *theme;
  record = window;
  theme = record->theme;

  cpputils_fill_rect(BORDER_COORD(window, left) + BORDER_SIZE(theme->left.width),
                    BORDER_COORD(window, top) + BORDER_SIZE(theme->top.height),
                    BORDER_COORD(window, right) - BORDER_SIZE(theme->right.width),
                    BORDER_COORD(window, bottom) - BORDER_SIZE(theme->bottom.height), 0x80);
  awayteam_set_dat_1041b0(0xd);

  end = BORDER_COORD(window, right) - BORDER_SIZE(theme->right.width) -
              BORDER_SIZE(theme->top.width) / 2 + 1;
  for (position = BORDER_COORD(window, left) + BORDER_SIZE(theme->left.width) +
                        BORDER_SIZE(theme->top.width) / 2;
       position <= end; position += BORDER_SIZE(theme->top.width)) {
    awayteam_329bc(position, BORDER_SIZE(theme->top.height) / 2 + BORDER_COORD(window, top),
                   resmgr_entry_ptr(DAT_0018aa7c, (short)theme->top.sprite));
    awayteam_329bc(position, BORDER_COORD(window, bottom) - BORDER_SIZE(theme->bottom.height) / 2 + 1,
                   resmgr_entry_ptr(DAT_0018aa7c, (short)theme->bottom.sprite));
  }

  end = BORDER_COORD(window, bottom) - BORDER_SIZE(theme->bottom.height) -
              BORDER_SIZE(theme->left.height) / 2 + 1;
  for (position = BORDER_COORD(window, top) + BORDER_SIZE(theme->top.height) +
                        BORDER_SIZE(theme->left.height) / 2;
       position <= end; position += BORDER_SIZE(theme->left.height)) {
    awayteam_329bc(BORDER_SIZE(theme->left.width) / 2 + BORDER_COORD(window, left), position,
                   resmgr_entry_ptr(DAT_0018aa7c, (short)theme->left.sprite));
    awayteam_329bc(BORDER_COORD(window, right) - BORDER_SIZE(theme->right.width) / 2 + 1, position,
                   resmgr_entry_ptr(DAT_0018aa7c, (short)theme->right.sprite));
  }

  awayteam_329bc(BORDER_COORD(window, left) + (int)theme->upper_left.width / 2,
                 (int)theme->upper_left.height / 2 + BORDER_COORD(window, top),
                 resmgr_entry_ptr(DAT_0018aa7c, (short)theme->upper_left.sprite));
  awayteam_329bc(BORDER_COORD(window, right) - BORDER_SIZE(theme->upper_right.width) / 2 + 1,
                 BORDER_SIZE(theme->upper_right.height) / 2 + BORDER_COORD(window, top),
                 resmgr_entry_ptr(DAT_0018aa7c, (short)theme->upper_right.sprite));
  awayteam_329bc(BORDER_SIZE(theme->lower_left.width) / 2 + BORDER_COORD(window, left),
                 BORDER_COORD(window, bottom) - BORDER_SIZE(theme->lower_left.height) / 2,
                 resmgr_entry_ptr(DAT_0018aa7c, (short)theme->lower_left.sprite));
  awayteam_329bc(BORDER_COORD(window, right) - BORDER_SIZE(theme->lower_right.width) / 2 + 1,
                 BORDER_COORD(window, bottom) - BORDER_SIZE(theme->lower_right.height) / 2,
                 resmgr_entry_ptr(DAT_0018aa7c, (short)theme->lower_right.sprite));

  awayteam_update_span_bounds(BORDER_COORD(window, left), BORDER_COORD(window, top),
                             BORDER_COORD(window, right), BORDER_COORD(window, bottom));
  return 0xffffffff;
}

#undef BORDER_COORD
#undef BORDER_SIZE

/** @brief (not yet identified)
 *  @note DOS VA 0x1d15b, 478 bytes. */
undefined4 newwins_1d15b(undefined4 param_1,int param_2,int param_3)

{
  int local_24;
  int local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  local_20 = *(int *)(param_2 + 0xc);
  local_18 = *(int *)(param_3 + 0xc) - *(int *)(local_20 + 0x40);
  local_14 = *(int *)(param_3 + 0x10) - *(int *)(local_20 + 0x44);
  if ((*(int *)(local_20 + 0x7a) >> 0x10) + local_18 + (*(int *)(local_20 + 0x22) >> 0x10) >= DAT_00105340) {
    local_18 = ((DAT_00105340 - (*(int *)(local_20 + 0x22) >> 0x10)) - (*(int *)(local_20 + 0x7a) >> 0x10) ) + -1;
  }
  else {
    if ((*(int *)(local_20 + 0x76) >> 0x10) + local_18 + (*(int *)(local_20 + 0x1e) >> 0x10) < 0) {
      local_18 = -((*(int *)(local_20 + 0x76) >> 0x10) + (*(int *)(local_20 + 0x1e) >> 0x10));
    }
  }
  if ((*(int *)(local_20 + 0x7c) >> 0x10) + local_14 + (*(int *)(local_20 + 0x24) >> 0x10) >= DAT_00105344) {
    local_14 = ((DAT_00105344 - (*(int *)(local_20 + 0x24) >> 0x10)) - (*(int *)(local_20 + 0x7c) >> 0x10) ) + -1;
  }
  else {
    if ((*(int *)(local_20 + 0x78) >> 0x10) + local_14 + (*(int *)(local_20 + 0x20) >> 0x10) < 0) {
      local_14 = -((*(int *)(local_20 + 0x78) >> 0x10) + (*(int *)(local_20 + 0x20) >> 0x10));
    }
  }
  awayteam_34050((*(int *)(local_20 + 0x1e) >> 0x10) + *(int *)(local_20 + 0x48), (*(int *)(local_20 + 0x20) >> 0x10) + *(int *)(local_20 + 0x4c), (*(int *)(local_20 + 0x22) >> 0x10) + *(int *)(local_20 + 0x48), (*(int *)(local_20 + 0x24) >> 0x10) + *(int *)(local_20 + 0x4c));
  *(int *)(local_20 + 0x48) = local_18;
  *(int *)(local_20 + 0x4c) = local_14;
  awayteam_34050((*(int *)(local_20 + 0x1e) >> 0x10) + *(int *)(local_20 + 0x48), (*(int *)(local_20 + 0x20) >> 0x10) + *(int *)(local_20 + 0x4c), (*(int *)(local_20 + 0x22) >> 0x10) + *(int *)(local_20 + 0x48), (*(int *)(local_20 + 0x24) >> 0x10) + *(int *)(local_20 + 0x4c));
  return 0xfffffffe;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x1d339, 328 bytes. */
undefined4 newwins_1d339(undefined4 param_1,int param_2,undefined4 param_3)

{
  int iVar1;
  undefined4 uVar2;
  int local_14;
  
  iVar1 = *(int *)(param_2 + 0xc);
  newwins_1c6fc(&DAT_0018aa44,*(undefined4 *)(iVar1 + 0x38));
  newwins_1c6fc(&DAT_0018aa44,*(undefined4 *)(iVar1 + 0x3c));
  *(byte *)(iVar1 + 0x14) |= 0x1c;
  uVar2 = *(undefined4 *)(iVar1 + 0x14);
  *(byte *)(iVar1 + 0x15) &= 0xdf;
  newwins_1b2e2(iVar1,4,iVar1 + 0x20,1);
  *(undefined4 *)(iVar1 + 0x14) = uVar2;
  for (local_14 = newwins_20d98(iVar1); local_14 != 0; local_14 = newwins_20db8(local_14)) {
    *(byte *)(local_14 + 0x14) |= 0x1c;
  }
  awayteam_34050((*(int *)(iVar1 + 0x1e) >> 0x10) + *(int *)(iVar1 + 0x48), (*(int *)(iVar1 + 0x20) >> 0x10) + *(int *)(iVar1 + 0x4c), (*(int *)(iVar1 + 0x22) >> 0x10) + *(int *)(iVar1 + 0x48), (*(int *)(iVar1 + 0x24) >> 0x10) + *(int *)(iVar1 + 0x4c));
  *(short *)(iVar1 + 0x18) = *(short *)(iVar1 + 0x18) + *(short *)(iVar1 + 0x48);
  *(short *)(iVar1 + 0x1a) = *(short *)(iVar1 + 0x1a) + *(short *)(iVar1 + 0x4c);
  *(short *)(iVar1 + 0x1c) = *(short *)(iVar1 + 0x1c) + *(short *)(iVar1 + 0x48);
  *(short *)(iVar1 + 0x1e) = *(short *)(iVar1 + 0x1e) + *(short *)(iVar1 + 0x4c);
  DAT_0018aa88 = 0;
  util_27e66(param_3);
  return 0xfffffffe;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x1d481, 244 bytes. */
undefined4 newwins_1d481(undefined4 param_1,int param_2,int param_3)

{
  undefined1 local_2c [12];
  int local_20;
  code *local_1c;
  int local_18;
  int local_14;
  
  local_18 = param_3;
  local_20 = *(int *)(param_2 + 0xc);
  local_2c[0] = 1;
  local_1c = (code *)(newwins_1d15b);
  local_14 = local_20;
  *(undefined4 *)(local_14 + 0x38) = newwins_1c63a(&DAT_0018aa44,local_2c);
  local_2c[0] = 4;
  local_20 = local_14;
  local_1c = (code *)(newwins_1d339);
  *(undefined4 *)(local_14 + 0x3c) = newwins_1c63a(&DAT_0018aa44,local_2c);
  *(undefined4 *)(local_14 + 0x40) = *(undefined4 *)(local_18 + 0xc);
  *(undefined4 *)(local_14 + 0x44) = *(undefined4 *)(local_18 + 0x10);
  util_27e82(local_18);
  awayteam_34050(*(int *)(local_14 + 0x1e) >> 0x10,*(int *)(local_14 + 0x20) >> 0x10, *(int *)(local_14 + 0x22) >> 0x10,*(int *)(local_14 + 0x24) >> 0x10);
  *(undefined4 *)(local_14 + 0x48) = 0;
  *(undefined4 *)(local_14 + 0x4c) = 0;
  DAT_0018aa88 = 1;
  return 0xfffffffe;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x1d575, 86 bytes. */
undefined4 newwins_1d575(undefined4 param_1,int param_2,int param_3)

{
  if (*(int *)(param_3 + 0x1c) != 0) {
    while (DAT_0018aae4 == 0) {
      mouse_poll(&DAT_0018aac0);
      sounds_sound_confused();
    }
    DAT_0018aae4 = 0;
  }
  return *(undefined4 *)(param_2 + 0xc);
}

#ifndef HAVE_NEW_newwins_1ae45_38
#define HAVE_NEW_newwins_1ae45_38 1
struct NEW_newwins_1ae45_38 { char pad[56]; NEW_newwins_1ae45_38(...); };
#endif
void newwins_1d5cb(int param_1,int *param_2,int *param_3,int param_4)

{
  undefined1 local_5c [12];
  int local_50;
  code *local_4c;
  int local_48;
  int *local_44;
  
  local_48 = param_1;
  *param_2 = (((*(int *)(param_4 + 10) >> 0x18) + -1 +
              *(int *)(param_1 + 0x70) + *param_2 + *(int *)(param_1 + 0x6c)) /
             (*(int *)(param_4 + 10) >> 0x18)) * (*(int *)(param_4 + 10) >> 0x18);
  *param_3 = ((*param_3 + *(int *)(param_1 + 100) + *(int *)(param_1 + 0x68) +
              (*(int *)(param_4 + 0x11) >> 0x18) + -1) / (*(int *)(param_4 + 0x11) >> 0x18)) * (*(int *)(param_4 + 0x11) >> 0x18);
  local_5c[0] = 8;
  local_50 = 0;
  local_4c = (code *)(newwins_draw_themed_frame);
  newwins_1c63a(param_1,local_5c);
  local_5c[0] = 3;
  local_4c = (code *)(newwins_1d481);
  local_50 = param_1;
  local_44 = (int *)new("..\\lib\\newwins.cpp",0x632) NEW_newwins_1ae45_38(local_48,0,0,(*(int *)(param_4 + 0x10) >> 0x18) + -1, (*(int *)(param_4 + 0xe) >> 0x18) + (*(int *)(param_4 + 0xb) >> 0x18) + *param_3 + -1,0);
  newwins_1c63a(local_44,local_5c);
  local_44 = (int *)new("..\\lib\\newwins.cpp",0x63b) NEW_newwins_1ae45_38(local_48,0,0, (*(int *)(param_4 + 0x13) >> 0x18) + (*(int *)(param_4 + 0x10) >> 0x18) + *param_2 + -1, (*(int *)(param_4 + 0xb) >> 0x18) + -1,0);
  newwins_1c63a(local_44,local_5c);
  local_44 = (int *)new("..\\lib\\newwins.cpp",0x643) NEW_newwins_1ae45_38(local_48,0,(*(int *)(param_4 + 0xb) >> 0x18) + *param_3 + -1, (*(int *)(param_4 + 0x13) >> 0x18) + (*(int *)(param_4 + 0x10) >> 0x18) + *param_2 + -1, (*(int *)(param_4 + 0xe) >> 0x18) + (*(int *)(param_4 + 0xb) >> 0x18) + *param_3 + -1,0);
  newwins_1c63a(local_44,local_5c);
  local_44 = (int *)new("..\\lib\\newwins.cpp",0x64b) NEW_newwins_1ae45_38(local_48,(*(int *)(param_4 + 0x10) >> 0x18) + *param_2 + -1,0, (*(int *)(param_4 + 0x13) >> 0x18) + (*(int *)(param_4 + 0x10) >> 0x18) + *param_2 + -1, (*(int *)(param_4 + 0xe) >> 0x18) + (*(int *)(param_4 + 0xb) >> 0x18) + *param_3 + -1,0);
  newwins_1c63a(local_44,local_5c);
  *(undefined2 *)(param_1 + 0x78) = 0;
  *(undefined2 *)(param_1 + 0x7a) = 0;
  *(undefined2 *)(param_1 + 0x7c) = 0;
  *(undefined2 *)(param_1 + 0x7e) = 0;
  if (*(int *)(param_1 + 0x18) >> 0x10 < 0) {
    *(undefined2 *)(param_1 + 0x18) = 0;
    *(undefined2 *)(param_1 + 0x1a) = 0;
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x1d91a, 220 bytes. */
undefined4 newwins_1d91a(int param_1,char *param_2)

{
  int iVar1;
  int local_14;
  
  iVar1 = newwins_20dd8(param_1);
  awayteam_save_draw_state();
  if ((*param_2 == '\x06') || ((*param_2 != '\a' && ((*(unsigned *)(param_1 + 0x14) & 1) != 0)))) {
    local_14 = 1;
  }
  else {
    local_14 = 0;
  }
  awayteam_select_font(*(int *)(iVar1 + 0x58) + local_14);
  awayteam_33e06((*(int *)(param_1 + 0x1e) >> 0x10) + (*(int *)(iVar1 + 0x5c) - (*(int *)(iVar1 + 0x5c) >> 0x1f) >> 1), *(int *)(param_1 + 0x20) >> 0x10,*(Menu **)(param_2 + 0xc));
  awayteam_update_span_bounds (*(int *)(param_1 + 0x1e) >> 0x10,*(int *)(param_1 + 0x20) >> 0x10, *(int *)(param_1 + 0x22) >> 0x10,*(int *)(param_1 + 0x24) >> 0x10);
  awayteam_restore_draw_state();
  return 0xffffffff;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x1d9f6, 66 bytes. */
undefined4 newwins_1d9f6(undefined4 param_1,char *param_2,int *param_3)

{
  undefined4 local_18;
  
  if (((*param_2 != '\x05') || (*param_3 == 0x1b))) {
    local_18 = 0xfffffffd;
  }
  else {
    local_18 = 0xfffffffe;
  }
  return local_18;
}

#ifndef HAVE_NEW_newwins_1ae45_38
#define HAVE_NEW_newwins_1ae45_38 1
struct NEW_newwins_1ae45_38 { char pad[56]; NEW_newwins_1ae45_38(...); };
#endif
/** A popup row and the command returned when it is activated. */
struct PopupMenuRow {
  char *label;
  unsigned int command;
};

/** Window data and font metrics used to size a popup menu. */
struct PopupMenu {
  WindowDispatchEntry window;
  char reserved_38[0x20];
  int font;
  int glyph_width;
  int glyph_height;
  int vertical_padding;
  int bottom_padding;
  int horizontal_padding;
  int right_padding;
  int row_gap;
  char reserved_78[0xc];
  int row_count;
  PopupMenuRow *rows;
  int *backdrop;
};

/** Callback registration message passed to the window manager. */
struct PopupMenuEvent {
  unsigned char kind;
  unsigned char reserved[11];
  unsigned int argument;
  code *callback;
};

/** Window allocation, callback registration and popup positioning state. */
struct PopupMenuFrame {
  int *row_constructed;
  int *row_checked;
  int *row_storage;
  PopupMenuEvent event;
  int *backdrop;
  PopupMenu **constructed_slot;  /**< Saved constructor argument address in the DOS frame. */
  PopupMenu *parent;
  PopupMenu *metrics;
  int *row_window;
  int index;
  char *theme;
  int row_width;
  int height;
  int width;
  int *backdrop_checked;
  int *backdrop_storage;
  int row_x;
  int row_y;
};

/** Create the popup, register its row and backdrop events, and fit it on screen.
 *  @note DOS VA 0x1da38, 1174 bytes. */
int *newwins_build_popup_menu(PopupMenu *menu, int left, int top, PopupMenuRow *rows, int row_count)
{
  PopupMenuFrame frame;

  menu = (PopupMenu *)newwins_1cb84(menu, &DAT_0018aa44, left, top, &DAT_00102f34);
  frame.constructed_slot = &menu;
  frame.parent = menu;
  frame.metrics = menu;
  awayteam_save_draw_state();
  awayteam_select_font(menu->font);
  frame.metrics->horizontal_padding = frame.metrics->glyph_width / 4;
  frame.metrics->right_padding = frame.metrics->horizontal_padding;
  frame.metrics->vertical_padding = frame.metrics->glyph_height / 4;
  frame.metrics->bottom_padding = frame.metrics->glyph_height / 4;
  menu->rows = (PopupMenuRow *)util_alloc_zeroed_b(row_count * sizeof(PopupMenuRow), "..\\lib\\newwins.cpp", 0x6a3);
  memcpy(menu->rows, rows, row_count * sizeof(PopupMenuRow));
  menu->row_count = row_count;
  frame.theme = (char *)&DAT_00102f34;
  frame.height = 0;
  frame.width = 0;
  for (frame.index = 0; frame.index < row_count; ++frame.index) {
    frame.row_width = awayteam_33d30((Menu *)rows[frame.index].label, strlen(rows[frame.index].label));
    if (frame.width < frame.row_width) {
      frame.width = frame.row_width;
    }
    frame.height += frame.metrics->glyph_height + frame.metrics->row_gap;
  }
  frame.height -= frame.metrics->row_gap;
  newwins_1d5cb((int)frame.metrics, &frame.width, &frame.height, (int)frame.theme);

  /* A full-screen child receives clicks outside the popup. */
  frame.backdrop_storage = (int *)util_alloc_zeroed(0x38, "..\\lib\\newwins.cpp", 0x6b9);
  frame.backdrop_checked = frame.backdrop_storage;
  if (frame.backdrop_checked != 0) {
    frame.backdrop = newwins_1ae45(frame.backdrop_storage, (int)frame.parent, -DAT_00105340, -DAT_00105344, DAT_00105340, DAT_00105344, 0);
  }
  else {
    frame.backdrop = frame.backdrop_checked;
  }
  menu->backdrop = frame.backdrop;
  adminmnu_124b8(menu->backdrop, 10);
  frame.event.kind = 3;
  frame.event.argument = 0;
  frame.event.callback = (code *)newwins_1d9f6;
  newwins_1c63a(menu->backdrop, &frame.event);

  frame.row_x = *(int *)(frame.theme + 0x10) >> 24;
  frame.row_y = frame.metrics->horizontal_padding + (*(int *)(frame.theme + 0xb) >> 24);
  for (frame.index = 0; frame.index < row_count; ++frame.index) {
    frame.row_storage = (int *)util_alloc_zeroed(0x38, "..\\lib\\newwins.cpp", 0x6c1);
    frame.row_checked = frame.row_storage;
    if (frame.row_checked != 0) {
      frame.row_constructed = newwins_1ae45(frame.row_storage, (int)frame.parent, frame.row_x, frame.row_y, frame.row_x + frame.width,
                                      frame.row_y + frame.metrics->glyph_height + frame.metrics->row_gap - 1, 0);
    }
    else {
      frame.row_constructed = frame.row_checked;
    }
    frame.row_window = frame.row_constructed;
    frame.event.kind = 6;
    frame.event.argument = (unsigned int)menu->rows[frame.index].label;
    frame.event.callback = (code *)newwins_1d91a;
    newwins_1c63a(frame.row_window, &frame.event);
    frame.event.kind = 7;
    frame.event.argument = (unsigned int)menu->rows[frame.index].label;
    frame.event.callback = (code *)newwins_1d91a;
    newwins_1c63a(frame.row_window, &frame.event);
    frame.event.kind = 3;
    frame.event.argument = menu->rows[frame.index].command;
    frame.event.callback = (code *)newwins_1d575;
    newwins_1c63a(frame.row_window, &frame.event);
    frame.event.kind = 8;
    frame.event.argument = (unsigned int)menu->rows[frame.index].label;
    frame.event.callback = (code *)newwins_1d91a;
    newwins_1c63a(frame.row_window, &frame.event);
    frame.row_y += frame.metrics->glyph_height + frame.metrics->row_gap;
  }
  frame.width += (*(int *)(frame.theme + 0x13) >> 24) + (*(int *)(frame.theme + 0x10) >> 24);
  frame.height += (*(int *)(frame.theme + 0xe) >> 24) + (*(int *)(frame.theme + 0xb) >> 24);
  if (left + frame.width >= (int)DAT_00105340) {
    left = DAT_00105340 - frame.width;
  }
  if (top + frame.height >= (int)DAT_00105344) {
    top = DAT_00105344 - frame.height;
  }
  frame.parent->window.local_left = (short)left;
  frame.parent->window.local_top = (short)top;
  frame.parent->window.local_right = (short)(left + frame.width - 1);
  frame.parent->window.local_bottom = (short)(top + frame.height - 1);
  frame.parent->window.status.bytes[0] |= 0x1c;
  frame.event.kind = 5;
  frame.event.argument = 0;
  frame.event.callback = (code *)newwins_1d9f6;
  newwins_1c63a(frame.parent, &frame.event);
  DAT_0018aacc = 0xffffffff;
  DAT_0018aad0 = 0xffffffff;
  awaycurs_3d791(1);
  awayteam_restore_draw_state();
  return (int *)menu;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x1dece, 124 bytes. */
int * newwins_1dece(int param_1,undefined4 param_2)

{
  Menu *self;
  int *piVar1;
  
  awaycurs_3d791(0);
  if (*(int *)(param_1 + 0x8c) != 0) {
    self = (Menu *)newwins_1af91(*(int *)(param_1 + 0x8c),0);
    util_free(self);
  }
  util_free(*(Menu **)(param_1 + 0x88));
  piVar1 = newwins_1cc98(param_1,1);
  return piVar1;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x1df4a, 43 bytes. */
void newwins_1df4a(undefined4 param_1,undefined4 param_2,undefined4 param_3)

{
  (*(undefined2 *)((char *)&DAT_0018aaf4 + 0)) = (undefined2)param_1;
  (*(undefined2 *)((char *)&DAT_0018aaf4 + 2)) = (undefined2)param_2;
  DAT_0018aaf8 = param_3;
  return;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x18dcf8.
 *  @note DOS VA 0x1df75, 33 bytes. */
void newwins_1df75(undefined4 param_1,undefined4 param_2)

{
  DAT_00102f64 = param_1;
  DAT_00102f68 = param_2;
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x1df96, 218 bytes. */
undefined4 newwins_1df96(int param_1,int param_2)

{
  int local_24;
  int local_20;
  int *local_1c;
  int local_18;
  int local_14;
  
  local_20 = newwins_20dd8(param_1);
  local_1c = *(int **)(param_2 + 0xc);
  awayteam_save_draw_state();
  awayteam_select_font(*(undefined4 *)(local_20 + 0x58));
  local_18 = *(int *)(local_20 + 100) + (*(int *)(param_1 + 0x20) >> 0x10);
  local_14 = *(int *)(param_1 + 0x1e);
  local_24 = *(int *)(local_20 + 0x6c);
  for (; *local_1c != 0; local_1c = local_1c + 1) {
    awayteam_33e06(local_24 + (local_14 >> 0x10),local_18,(Menu *)*local_1c);
    local_18 = local_18 + *(int *)(local_20 + 0x60) + *(int *)(local_20 + 0x74);
  }
  awayteam_update_span_bounds (*(int *)(param_1 + 0x1e) >> 0x10,*(int *)(param_1 + 0x20) >> 0x10, *(int *)(param_1 + 0x22) >> 0x10,*(int *)(param_1 + 0x24) >> 0x10);
  awayteam_restore_draw_state();
  return 0xffffffff;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x1e070, 134 bytes. */
undefined4 newwins_1e070(int param_1,int param_2)

{
  undefined4 uVar1;
  int iVar2;
  int iVar3;
  
  uVar1 = *(undefined4 *)(param_2 + 0xc);
  iVar2 = *(int *)(param_1 + 0x20) >> 0x10;
  iVar3 = *(int *)(param_1 + 0x1e) >> 0x10;
  awayteam_329bc(iVar3 + 0x1d,iVar2 + 0x1d,resmgr_entry_ptr(DAT_0018aa7c,8));
  sprite_2421e(uVar1,iVar3 + 0x1e,iVar2 + 0x36,0);
  return 0xffffffff;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x1e0f6, 375 bytes. */
void newwins_1e0f6(int param_1)

{
  int *piVar1;
  int local_18;
  int *local_14;
  
  local_18 = 0;
  local_14 = (int *)0x0;
  if (*(int *)(param_1 + 0x144) != 0) {
    sound_free_sample(*(Menu **)(param_1 + 0x144));
    *(undefined4 *)(param_1 + 0x144) = 0;
  }
  if (((*(int *)(param_1 + 0x84) != -1) && (*(int *)(param_1 + 0x84) == DAT_00102f68))) {
    sprite_24492(DAT_00102f64,1);
  }
  else {
    sprite_24492(param_1 + 0x8c,1);
    if ((*(int *)(param_1 + 0x84) < 0x10) && (DAT_002114dc != 0)) {
      local_14 = (int *)newwins_20cec(DAT_002114dc);
      if (((local_14 != (int *)0x0) && (*local_14 == *(int *)(param_1 + 0x84)))) {
        local_18 = DAT_002114dc;
      }
      else {
        local_14 = (int *)0x0;
      }
    }
    if ((((local_14 == (int *)0x0) && (piVar1 = object_find(*(undefined4 *)(param_1 + 0x84)), piVar1 != (int *)0x0)) && (piVar1[0x3a] != 0)) && ((piVar1[0x3b] == 1 && ((newwins_20d10(piVar1[0x3a]) & 1) != 0)))) {
      local_18 = piVar1[0x3a];
    }
    if (((local_18 != 0) && ((sttng_142c8(local_18) & 1) != 0)) && (-1 < *(int *)(param_1 + 0x154))) {
      sprite_24492(local_18,*(undefined4 *)(param_1 + 0x154));
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x1e26d, 163 bytes. */
undefined4 newwins_1e26d(undefined4 param_1,char *param_2,int *param_3)

{
  int iVar1;
  
  if (*param_2 == '\x05') {
    if ((*param_3 == 8)) {
      iVar1 = newwins_20dd8(param_1);
      if ((*(int *)(iVar1 + 0x144) == 0)) {
        converse_replay_last_voices();
        return 0xffffffff;
          }
    }
  }
  else if (param_3[7] != 0) {
    newwins_1e0f6(*(undefined4 *)(param_2 + 0xc));
    while (DAT_0018aae4 == 0) {
      mouse_poll(&DAT_0018aac0);
      sounds_sound_confused();
    }
    DAT_0018aae4 = 0;
  }
  return 0;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x1e310, 192 bytes. */
undefined4 newwins_1e310(int param_1)

{
  int local_28;
  uint local_24;
  int local_20;
  int local_1c;
  int local_18;
  undefined4 local_14;
  
  local_1c = param_1;
  if (*(int *)(local_1c + 0x144) != 0) {
    local_24 = sound_is_playing(*(undefined4 *)(local_1c + 0x144));
  }
  else {
    local_24 = g_game_clock <= *(int *)(local_1c + 0x88);
  }
  if (local_24) {
    local_14 = 0xffffffff;
  }
  else {
    if (!!(DAT_00102abc)) {
      local_14 = 0xffffffff;
    }
    else {
      local_14 = 0;
    }
    newwins_1e0f6(local_1c);
    DAT_0018aa8c = 0;
  }
  return local_14;
}

#ifndef HAVE_NEW_newwins_1ae45_38
#define HAVE_NEW_newwins_1ae45_38 1
struct NEW_newwins_1ae45_38 { char pad[56]; NEW_newwins_1ae45_38(...); };
#endif
int * newwins_1e3d0(int *param_1,int param_2,int param_3,char *param_4,int param_5,int param_6,
                  int param_7,int param_8)

{
  int *piVar3;
  uint uVar5;
  int iVar6;
  void *pvVar7;
  int local_84;
  int *local_74;
  int *local_5c;
  uint local_58;
  int local_54;
  undefined *local_50;
  WinHandler handler = {0};
  int *local_38;
  undefined4 *local_34;
  int *local_30;
  int *local_2c;
  int *local_28;
  undefined4 *local_24;
  int local_20;
  int *local_1c;
  void *local_18;
  void *local_14;
  
  param_1 = newwins_1cb84(param_1,&DAT_0018aa44,param_2,param_3,&DAT_00102f1c);
  local_34 = (undefined4 *)(&param_1);
  piVar3 = sprite_23ce6(param_1 + 0x23,newwins_1cb23(param_5),0);
  param_1 = piVar3 + -0x23;
  local_24 = (undefined4 *)(&param_1);
  local_20 = 0;
  local_1c = (int *)0x0;
  DAT_0018aa8c = (undefined4)(newwins_1e310);
  piVar3[-2] = param_5;
  local_30 = param_1;
  local_2c = param_1;
  param_1[0x22] = g_game_clock + (strlen(param_4) / 0xc) * 0x96;
  param_1[0x54] = -1;
  param_1[0x55] = -1;
  if (((param_5 != -1) && (param_5 == DAT_00102f68))) {
    sprite_24492(DAT_00102f64,2);
  }
  else {
    *(byte *)((char *)param_1 + 0xa1) |= 0x24;
    sprite_24492(param_1 + 0x23,2);
    if ((param_1[0x21] < 0x10) && (DAT_002114dc != 0)) {
      local_1c = (int *)newwins_20cec(DAT_002114dc);
      if (((local_1c != (int *)0x0) && (*local_1c == param_1[0x21]))) {
        param_1[0x54] = param_7;
        param_1[0x55] = param_8;
        local_20 = DAT_002114dc;
      }
      else {
        local_1c = (int *)0x0;
      }
    }
    if ((((local_1c == (int *)0x0) && (local_1c = object_find(param_1[0x21]), local_1c != (int *)0x0)) && (local_1c[0x3a] != 0)) && ((local_1c[0x3b] == 1 && ((newwins_20d10(local_1c[0x3a]) & 1) != 0)))) {
      local_20 = local_1c[0x3a];
      param_1[0x54] = param_7;
      param_1[0x55] = param_8;
    }
    if (((local_20 != 0) && ((sttng_142c8(local_20) & 1) != 0)) && (-1 < param_1[0x54])) {
      sprite_24492(local_20,param_1[0x54]);
    }
  }
  param_1[0x51] = 0;
  newwins_20d30(param_1 + 0x23);
  adminmnu_124b8(param_1 + 0x23,newwins_20d78(param_1) + -10);
  param_1[0x52] = 0;
  local_18 = util_alloc_zeroed(0x38,"..\\lib\\newwins.cpp",0x7d5);
  local_14 = local_18;
  if (local_18 != (void *)0x0) {
    local_38 = newwins_1ae45(local_18,param_1,-DAT_00105340,-DAT_00105344,DAT_00105340,DAT_00105344,0 );
  }
  else {
    local_38 = (int *)0x0;
  }
  param_1[0x53] = (int)local_38;
  adminmnu_124b8(param_1[0x53],newwins_20d78(param_1) + 10);
  handler.event = 3;
  handler.arg = (long)param_1;
  handler.callback = (void *)newwins_1e26d;
  newwins_1c63a(param_1[0x53], &handler);
  if (((((!!(DAT_00102abc)) || ((short)DAT_0018aaf4 == -1))) || (param_6 == 0))) {
    if ((short)(DAT_00102f16 >> 0x10) != -1) {
      param_2 = (int)(short)(DAT_00102f16 >> 0x10);
      param_3 = (int)DAT_00102f1a;
    }
    awayteam_save_draw_state();
    awayteam_select_font(param_1[0x16]);
    local_2c[0x1b] = 0x1d;
    local_2c[0x1c] = param_1[0x17];
    local_2c[0x19] = param_1[0x18];
    iVar6 = param_1[0x18] * 3 >> 0x1f;
    local_2c[0x1a] = (int)((param_1[0x18] * 3 + iVar6 * -4) - (uint)(iVar6 << 1 < 0)) >> 2;
    local_2c[0x1d] = param_1[0x18] / 2;
    param_1[0x52] = univrtns_cvt_string(param_4,*(int *)((char *)param_1 + 0x5a) >> 0x10,0x140);
    local_50 = &DAT_00102f1c;
    local_54 = 0;
    local_58 = 0;
    for (local_5c = (int *)param_1[0x52]; *local_5c != 0; local_5c = local_5c + 1) {
      uVar5 = awayteam_33d30((Menu *)*local_5c,strlen((char *)*local_5c));
      if ((int)local_58 < (int)uVar5) {
        local_58 = uVar5;
      }
      local_54 = local_54 + local_2c[0x18] + local_2c[0x1d];
    }
    local_54 = local_54 - local_2c[0x1d];
    iVar6 = local_2c[0x1a] + local_54 + local_2c[0x19];
    if (iVar6 < 0x4e) {
      local_2c[0x19] = local_2c[0x19] + (0x4e - iVar6) / 3;
      local_54 = local_2c[0x1a] + (iVar6 - local_2c[0x19]);
    }
    newwins_1d5cb(local_2c,&local_58,&local_54,local_50);
    pvVar7 = util_alloc_zeroed(0x38,"..\\lib\\newwins.cpp",0x805);
    if (pvVar7 != (void *)0x0) {
      local_74 = newwins_1ae45(pvVar7,local_2c,0xffffffe7,local_54 / 2 + -0x13,0,0,1);
    }
    else {
      local_74 = (int *)0x0;
    }
    local_28 = local_74;
    *(short *)(local_74 + 7) = (short)local_74[6] + 0x1e;
    *(short *)((char *)local_74 + 0x1e) = *(short *)((char *)local_74 + 0x1a) + 0x39;
    *(undefined2 *)(local_2c + 0x1e) = 0xffe8;
    handler.event = 8;
    handler.arg = (long)(param_1 + 0x23);
    handler.callback = (void *)newwins_1e070;
    newwins_1c63a(local_74, &handler);
    local_28 = (int *)new("..\\lib\\newwins.cpp",0x80d) NEW_newwins_1ae45_38(local_30,*(int *)(local_50 + 0x10) >> 0x18, *(int *)(local_50 + 0xb) >> 0x18, (*(int *)(local_50 + 0x10) >> 0x18) + local_58, (*(int *)(local_50 + 0xb) >> 0x18) + local_54,0);
    handler.arg = param_1[0x52];
    handler.callback = (void *)newwins_1df96;
    newwins_1c63a(local_28, &handler);
    handler.event = 3;
    handler.arg = (long)param_1;
    handler.callback = (void *)newwins_1e26d;
    newwins_1c63a(local_28, &handler);
    handler.event = 5;
    newwins_1c63a(local_28, &handler);
    local_58 = local_58 + (*(int *)(local_50 + 0x13) >> 0x18) + (*(int *)(local_50 + 0x10) >> 0x18);
    local_54 = local_54 + (*(int *)(local_50 + 0xe) >> 0x18) + (*(int *)(local_50 + 0xb) >> 0x18);
    if (DAT_00105340 <= (int)(param_2 + local_58)) {
      param_2 = DAT_00105340 - local_58;
    }
    if (DAT_00105344 <= param_3 + local_54) {
      param_3 = DAT_00105344 - local_54;
    }
    *(short *)(local_30 + 6) = (short)param_2;
    *(short *)((char *)local_30 + 0x1a) = (short)param_3;
    *(short *)(local_30 + 7) = (short)param_2 + (short)local_58 + -1;
    *(short *)((char *)local_30 + 0x1e) = (short)param_3 + (short)local_54 + -1;
    *(byte *)(local_30 + 5) |= 0x1c;
    awayteam_restore_draw_state();
    awaycurs_3d791(1);
  }
  else {
    if ((short)DAT_0018aaf4 != -1) {
      if (DAT_0018aaf8 != 0) {
        sprite_24090(DAT_0018aaf8);
      }
      sprite_2421e(param_1 + 0x23,(int)(short)DAT_0018aaf4,(int)(short)(DAT_0018aaf4 >> 0x10),0);
    }
    if (DAT_0020feac == 0) {
      awaycurs_3d791(1);
    }
  }
  if (((!!(DAT_0018955a)) && (param_6 != 0)) && (resmgr_215b4(param_6))) {
    param_1[0x51] = (int)sound_load_sample((char *)(param_6),0,0);
    sounds_play_sample(param_1[0x51],DAT_00102ac4);
    for (local_84 = 0; local_84 < 100; local_84 = local_84 + 1) {
      sounds_sound_confused();
      if (sound_is_playing(param_1[0x51])) {
        return param_1;
      }
    }
  }
  return param_1;
}

int * newwins_1ebda(int param_1,undefined4 param_2)

{
  Menu *self;
  int local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  local_18 = 0;
  DAT_0018aa8c = 0;
  if ((((!!(DAT_00102abc)) || ((*(undefined4 *)((char *)&DAT_0018aaf0 + 2)) >> 0x10 == -1)) || (*(int *)(param_1 + 0x144) == 0) ) || (DAT_0020feac == 0)) {
    awaycurs_3d791(0);
  }
  if ((DAT_0018aaf8 != 0) && (!(DAT_00102abc))) {
    newwins_20d30(DAT_0018aaf8);
  }
  newwins_1e0f6(param_1);
  if (*(int *)(param_1 + 0x148) != 0) {
    univrtns_5f262(*(Doab **)(param_1 + 0x148));
  }
  if (*(int *)(param_1 + 0x14c) != 0) {
    self = (Menu *)newwins_1af91(*(int *)(param_1 + 0x14c),0);
    util_free(self);
  }
  if (!(DAT_00102abc)) {
    cpputils_fill_rect(*(int *)(param_1 + 0xaa) >> 0x10,*(int *)(param_1 + 0xac) >> 0x10, *(int *)(param_1 + 0xae) >> 0x10,*(int *)(param_1 + 0xb0) >> 0x10,0x80);
    awayteam_update_span_bounds (*(int *)(param_1 + 0xaa) >> 0x10,*(int *)(param_1 + 0xac) >> 0x10, *(int *)(param_1 + 0xae) >> 0x10,*(int *)(param_1 + 0xb0) >> 0x10);
    *(byte *)(param_1 + 0xa1) &= 0xdb;
    newwins_1b2e2(param_1 + 0x8c,4,param_1 + 0xac,1);
  }
  if (newwins_20d58(param_1) != -1) {
    (*(undefined2 *)((char *)&DAT_00102f16 + 2)) = *(undefined2 *)(param_1 + 0x20);
    DAT_00102f1a = *(undefined2 *)(param_1 + 0x22);
  }
  return newwins_1cc98(sprite_destroy(param_1 + 0x8c,0) + -0x23,1);
}

/** @brief (not yet identified)
 *  @note DOS VA 0x1edc8, 57 bytes. */
undefined4 newwins_1edc8(undefined4 param_1,int param_2)

{
  
  return newwins_1f09b(newwins_20dd8(param_1),param_2,(undefined4 *)(param_2 + 0xc));
}

/** @brief (not yet identified)
 *  @note DOS VA 0x1ee01, 61 bytes. */
undefined4 newwins_1ee01(undefined4 param_1,undefined4 param_2)

{
  undefined4 local_14;
  
  local_14 = 0xffffffff;
  return newwins_1f09b(newwins_20dd8(param_1),param_2,(&local_14));
}

/** @brief (not yet identified)
 *  @note DOS VA 0x1ee3e, 71 bytes. */
void newwins_1ee3e(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4,
                 undefined4 param_5,undefined4 param_6)

{
  (*(undefined2 *)((char *)&DAT_00102f6c + 0)) = (undefined2)param_1;
  (*(undefined2 *)((char *)&DAT_00102f6c + 2)) = (undefined2)param_2;
  (*(undefined2 *)((char *)&DAT_00102f70 + 0)) = (undefined2)param_3;
  (*(undefined2 *)((char *)&DAT_00102f70 + 2)) = (undefined2)param_4;
  (*(undefined2 *)((char *)&DAT_00102f74 + 0)) = (undefined2)param_5;
  (*(undefined2 *)((char *)&DAT_00102f74 + 2)) = (undefined2)param_6;
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x1ee85, 241 bytes. */
undefined4 newwins_1ee85(undefined4 param_1)

{
  int iVar1;
  int iVar2;
  
  iVar2 = newwins_20dd8(param_1);
  iVar1 = *(int *)(iVar2 + 0x90);
  *(int *)(iVar2 + 0x90) = *(int *)(iVar2 + 0x90) + -1;
  if (iVar1 == 0) {
    if (*(int *)(iVar2 + 0x8c) != 0) {
      *(int *)(iVar2 + 0x8c) = *(int *)(iVar2 + 0x8c) + -1;
      iVar1 = *(int *)(*(int *)(iVar2 + 0x88) + *(int *)(iVar2 + 0x8c) * 4);
      *(undefined4 *)(iVar2 + 0x90) = 0xffffffff;
      do {
        *(int *)(iVar2 + 0x90) = *(int *)(iVar2 + 0x90) + 1;
      } while (*(int *)(*(int *)(iVar2 + 0x90) * 4 + iVar1) != 0);
      *(int *)(iVar2 + 0x90) = *(int *)(iVar2 + 0x90) + -1;
    }
    else {
      *(undefined4 *)(iVar2 + 0x90) = 0;
    }
  }
  sounds_play_sample(DAT_0021092c,adminmnu_get_dat_102ac4());
  *(byte *)(iVar2 + 0x14) |= 4;
  newwins_1b2e2(iVar2,4,iVar2 + 0x20,0);
  return 0xfffffffc;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x1ef76, 211 bytes. */
undefined4 newwins_1ef76(undefined4 param_1)

{
  int iVar1;
  
  iVar1 = newwins_20dd8(param_1);
  if (*(int *)(*(int *)(iVar1 + 0x90) * 4 + *(int *)(*(int *)(iVar1 + 0x88) + *(int *)(iVar1 + 0x8c) * 4) + 4) == 0) {
    if (*(int *)(*(int *)(iVar1 + 0x88) + *(int *)(iVar1 + 0x8c) * 4 + 4) != 0) {
      *(int *)(iVar1 + 0x8c) = *(int *)(iVar1 + 0x8c) + 1;
      *(undefined4 *)(iVar1 + 0x90) = 0;
    }
  }
  else {
    *(int *)(iVar1 + 0x90) = *(int *)(iVar1 + 0x90) + 1;
  }
  sounds_play_sample(DAT_0021092c,adminmnu_get_dat_102ac4());
  *(byte *)(iVar1 + 0x14) |= 4;
  newwins_1b2e2(iVar1,4,iVar1 + 0x20,0);
  return 0xfffffffc;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x1f049, 82 bytes. */
undefined4 newwins_1f049(int param_1)

{
  cpputils_fill_rect(*(int *)(param_1 + 0x1e) >> 0x10,*(int *)(param_1 + 0x20) >> 0x10, *(int *)(param_1 + 0x22) >> 0x10,*(int *)(param_1 + 0x24) >> 0x10,0x80);
  return 0xffffffff;
}

undefined4 newwins_1f09b(int param_1,undefined4 param_2,undefined4 *param_3)

{
  byte *pbVar1;
  Menu *self;
  undefined1 local_74 [12];
  int local_68;
  code *local_64;
  int *local_60;
  void *local_5c;
  void *local_58;
  int *local_54;
  uint local_50;
  int local_4c;
  undefined4 local_48;
  int local_44;
  int local_40;
  int local_3c;
  int local_38;
  int local_34;
  int local_30;
  int local_2c;
  int local_28;
  int local_24;
  int local_20;
  Menu *local_1c;
  int *local_18;
  uint local_14;
  
  local_44 = newwins_20dd8(param_1);
  if (param_3 != (undefined4 *)0x0) {
    *(undefined4 *)(local_44 + 0x94) = *param_3;
  }
  local_40 = local_44;
  awayteam_save_draw_state();
  awayteam_select_font(*(undefined4 *)(local_40 + 0x58));
  while (newwins_20d98(*(undefined4 *)(local_44 + 0x98)) != 0) {
    local_4c = newwins_20d98(*(undefined4 *)(local_44 + 0x98));
    if (local_4c != 0) {
      self = (Menu *)newwins_1af91(local_4c,0);
      local_48 = util_free(self);
    }
    else {
      local_48 = 0;
    }
  }
  local_3c = *(int *)(local_40 + 100);
  local_38 = *(int *)(local_40 + 0x6c);
  local_24 = *(int *)(local_44 + 0x8c);
  local_20 = *(int *)(local_44 + 0x90);
  local_34 = local_38;
  local_30 = local_3c;
  do {
    local_50 = (uint)(local_3c < (*(int *)(param_1 + 0x1c) >> 0x10) - (*(int *)(local_40 + 0x60) + *(int *)(local_40 + 0x68) + ((*(undefined4 *)((char *)&DAT_00102f1c + 14)) >> 0x18)));
    local_14 = local_50;
    local_18 = *(int **)(*(int *)(local_44 + 0x88) + local_24 * 4);
    local_1c = (Menu *)local_18[local_20];
    if ((local_50 == 0) || (local_1c == (Menu *)0x0)) {
      local_2c = (*(int *)(param_1 + 0x1a) >> 0x10) - *(int *)(local_40 + 0x70);
      local_28 = local_3c;
      local_5c = util_alloc_zeroed(0x38,"..\\lib\\newwins.cpp",0x8e3);
      local_58 = local_5c;
      if (local_5c != (void *)0x0) {
        local_54 = newwins_1ae45(local_5c,*(undefined4 *)(local_44 + 0x98),local_34,local_30,local_2c ,local_28 + -1,0);
      }
      else {
        local_54 = (int *)0x0;
      }
      local_60 = local_54;
      *(byte *)((char *)local_54 + 0x15) |= 0x20;
      local_74[0] = 7;
      local_68 = local_24;
      local_64 = (code *)(newwins_1ee01);
      newwins_1c63a(local_54,local_74);
      local_74[0] = 6;
      local_68 = local_24;
      local_64 = (code *)(newwins_1edc8);
      newwins_1c63a(local_60,local_74);
      local_74[0] = 3;
      local_68 = local_24;
      local_64 = (code *)(newwins_1d575);
      newwins_1c63a(local_60,local_74);
      local_30 = local_3c;
      local_3c = local_3c + *(int *)(local_40 + 0x60);
      local_20 = 0;
      local_24++;
      local_18 = *(int **)(*(int *)(local_44 + 0x88) + local_24 * 4);
      if ((local_18 == (int *)0x0) || (local_1c = (Menu *)*local_18, local_14 == 0)) {
        awayteam_update_span_bounds (*(int *)(param_1 + 0x1e) >> 0x10,*(int *)(param_1 + 0x20) >> 0x10, *(int *)(param_1 + 0x22) >> 0x10,*(int *)(param_1 + 0x24) >> 0x10);
        if (((*(int *)(local_44 + 0x8c) != 0) || (*(int *)(local_44 + 0x90) != 0))) {
          pbVar1 = (byte *)(*(int *)(local_44 + 0x9c) + 0x15);
          *pbVar1 = *pbVar1 & 0xef;
        }
        else {
          pbVar1 = (byte *)(*(int *)(local_44 + 0x9c) + 0x15);
          *pbVar1 = *pbVar1 | 0x10;
        }
        if (local_1c != (Menu *)0x0) {
          pbVar1 = (byte *)(*(int *)(local_44 + 0xa0) + 0x15);
          *pbVar1 = *pbVar1 & 0xef;
        }
        else {
          pbVar1 = (byte *)(*(int *)(local_44 + 0xa0) + 0x15);
          *pbVar1 = *pbVar1 | 0x10;
        }
        pbVar1 = (byte *)(*(int *)(local_44 + 0xa0) + 0x14);
        *pbVar1 = *pbVar1 | 4;
        pbVar1 = (byte *)(*(int *)(local_44 + 0x9c) + 0x14);
        *pbVar1 = *pbVar1 | 4;
        awayteam_restore_draw_state();
        return 0xfffffffe;
      }
    }
    if ((*(int *)(local_44 + 0x94) == local_24) && (*(int *)(local_44 + 0x84) != 1)) {
      awayteam_select_font(*(int *)(local_40 + 0x58) + 1);
    }
    awayteam_33e06((*(int *)(param_1 + 0x1e) >> 0x10) + local_38, (*(int *)(param_1 + 0x20) >> 0x10) + local_3c,local_1c);
    awayteam_select_font(*(undefined4 *)(local_40 + 0x58));
    local_3c = local_3c + *(int *)(local_40 + 0x60) + *(int *)(local_40 + 0x74);
    local_20++;
  } while( true );
}

/** @brief (not yet identified)
 *  @note DOS VA 0x1f442, 48 bytes. */
undefined4 newwins_1f442(undefined4 param_1,undefined4 param_2,int *param_3)

{
  if (*param_3 == 8) {
    converse_replay_last_voices();
  }
  return 0xfffffffe;
}

/** Raw storage, null check, and constructed arrow control. */
struct ScrollButtonStorage {
  int *window;
  int *checked;
  int *allocated;
};

/** Child window allocation, text metrics, and events for the scrolling viewer. */
struct ScrollTextFrame {
  int *content_constructed;
  ScrollButtonStorage default_down;
  ScrollButtonStorage default_up;
  ScrollButtonStorage fixed_down;
  ScrollButtonStorage fixed_up;
  int line_width;
  int *line;
  PopupMenuEvent event;
  int **constructed_slot;
  int *parent;
  int *layout;
  int *content;
  int *reserved_return;  /**< Space for the return value in the DOS frame. */
  int scroll_x;
  int scroll_y;
  char *theme;
  int height;
  int width;
  int index;
  undefined4 *paragraph;
  int *content_checked;
  int *content_storage;
};

/** Create a scrolling text window with wrapped paragraphs and a pair of arrows.
 *  @note DOS VA 0x1f472, 2292 bytes. */
int *newwins_create_scrolling_text(int *window, int left, int top, undefined4 *paragraphs, int count)
{
  ScrollTextFrame frame;

  window = newwins_1cb84(window,&DAT_0018aa44,left,top,&DAT_00102f1c);
  frame.constructed_slot = &window;
  frame.parent = window;
  frame.layout = window;
  frame.height = 0;
  frame.width = 0;
  if (((int)DAT_00102f12 >> 16) != -1) {
    left = (int)((int)DAT_00102f12 >> 16);
    top = (*(int *)((char *)&DAT_00102f16 - 2) >> 16);
  }
  awayteam_save_draw_state();
  awayteam_select_font(window[0x16]);
  frame.layout[0x1b] = window[0x17];
  frame.layout[0x1c] = window[0x17] + 0x1d;
  frame.layout[0x19] = window[0x18];
  frame.layout[0x1a] = (window[0x18] * 3) / 4;
  frame.layout[0x1d] = window[0x18] / 3;
  window[0x25] = -1;
  window[0x22] = (int)util_alloc_zeroed_b(count * 4 + 4,"..\\lib\\newwins.cpp",0x93b);

  *(undefined4 *)(window[0x22] + count * 4) = 0;
  frame.paragraph = paragraphs;
  window[0x24] = 0;
  window[0x23] = 0;
  window[0x21] = count;
  frame.event.kind = 5;
  frame.event.argument = 0;
  frame.event.callback = (code *)(newwins_1f442);
  newwins_1c63a(window,&frame.event);
  /* Use the configured text rectangle when one was supplied. */
  if ((*(int *)((char *)&DAT_00102f6c - 2) >> 16) != -1) {
    left = (*(int *)((char *)&DAT_00102f6c - 2) >> 16);
    top = ((int)DAT_00102f6c >> 16);
    frame.width = ((*(int *)((char *)&DAT_00102f70 - 2) >> 16) - (*(int *)((char *)&DAT_00102f6c - 2) >> 16)) + 1;
    frame.height = (((int)DAT_00102f70 >> 16) - ((int)DAT_00102f6c >> 16)) + 1;
    for (frame.index = 0; frame.index < count; ++frame.index) {
      *(int *)(window[0x22] + frame.index * 4) = univrtns_cvt_string((char *)*frame.paragraph,*(int *)((char *)window + 0x5a) >> 0x10,(int)(short)frame.width);
      frame.paragraph++;
    }
    frame.theme = (char *)&DAT_00102f1c;
    frame.layout[0x19] = 5;
    frame.layout[0x1a] = 5;
    frame.height = frame.height - frame.layout[0x1a];
    frame.layout[0x1c] = window[0x17];
    frame.event.kind = 8;
    frame.event.argument = 0;
    frame.event.callback = (code *)(newwins_1f049);
    newwins_1c63a(frame.parent,&frame.event);
    *(undefined2 *)(frame.layout + 0x1e) = 0;
    *(undefined2 *)((char *)frame.layout + 0x7a) = 0;
    *(undefined2 *)(frame.layout + 0x1f) = 0;
    *(undefined2 *)((char *)frame.layout + 0x7e) = 0;
    frame.scroll_x = (*(int *)((char *)&DAT_00102f74 - 2) >> 16) - left;
    frame.scroll_y = ((int)DAT_00102f74 >> 16) - top;
    frame.theme = (char *)&DAT_00102f4c;
  }
  else {
    for (frame.index = 0; frame.index < count; ++frame.index) {
      *(int *)(window[0x22] + frame.index * 4) = univrtns_cvt_string((char *)*frame.paragraph,*(int *)((char *)window + 0x5a) >> 0x10,0x140);
      frame.paragraph++;
    }
    frame.theme = (char *)&DAT_00102f1c;
    for (frame.index = 0; frame.index < count; ++frame.index) {
      frame.line = *(int **)(window[0x22] + frame.index * 4);
      while (*frame.line != 0) {
        frame.line_width = awayteam_33d30((Menu *)*frame.line,strlen((char *)*frame.line));
        if ((int)frame.width < (int)frame.line_width) {
          frame.width = frame.line_width;
        }
        frame.height += frame.layout[0x18] + frame.layout[0x1d];
        frame.line++;
      }
      if (*(int *)(window[0x22] + frame.index * 4 + 4) != 0) {
        frame.height = frame.height + ((frame.layout[0x18] * 3) / 2 - frame.layout[0x1d]);
      }
    }
    frame.height = frame.height - frame.layout[0x1d];
    if (0xfa < frame.height) {
      frame.height = (int)(0xfa / (frame.layout[0x18] + frame.layout[0x1d])) * (frame.layout[0x18] + frame.layout[0x1d]);
    }
    newwins_1d5cb(frame.layout,&frame.width,&frame.height,frame.theme);
    *(undefined2 *)(frame.layout + 0x1f) = 0x1d;
    frame.scroll_x = frame.width + (*(int *)(frame.theme + 0x10) >> 0x18) + ((*(int *)(frame.theme + 0x13) >> 24) / 2);
    frame.scroll_y = (frame.height + (*(int *)(frame.theme + 0xb) >> 24) + (*(int *)(frame.theme + 0xe) >> 24)) / 2;
  }
  if ((*(int *)((char *)&DAT_00102f6c - 2) >> 16) != -1) {
    frame.fixed_up.allocated = (int *)util_alloc_zeroed(0x4c,"..\\lib\\newwins.cpp",0x98b);
    frame.fixed_up.checked = frame.fixed_up.allocated;
    if (frame.fixed_up.checked != 0) {
      frame.fixed_up.window = newwins_1c959(frame.fixed_up.allocated,frame.layout,frame.scroll_x + -0x1d,frame.scroll_y + -0x1d,frame.scroll_x + 0x1d, frame.scroll_y,resmgr_entry_ptr(DAT_0018aa7c,0x19),resmgr_entry_ptr(DAT_0018aa7c,0x1a),resmgr_entry_ptr(DAT_0018aa7c,0x1b),newwins_1ee85);
    }
    else {
      frame.fixed_up.window = frame.fixed_up.checked;
    }
    window[0x27] = (int)frame.fixed_up.window;
    frame.fixed_down.allocated = (int *)util_alloc_zeroed(0x4c,"..\\lib\\newwins.cpp",0x995);
    frame.fixed_down.checked = frame.fixed_down.allocated;
    if (frame.fixed_down.checked != 0) {
      frame.fixed_down.window = newwins_1c959(frame.fixed_down.allocated,frame.layout,frame.scroll_x + -0x1d,frame.scroll_y + 1,frame.scroll_x + 0x1d, frame.scroll_y + 0x1e,resmgr_entry_ptr(DAT_0018aa7c,0x1c),resmgr_entry_ptr(DAT_0018aa7c,0x1d),resmgr_entry_ptr(DAT_0018aa7c,0x1e),newwins_1ef76);
    }
    else {
      frame.fixed_down.window = frame.fixed_down.checked;
    }
    window[0x28] = (int)frame.fixed_down.window;
  }
  else {
    frame.default_up.allocated = (int *)util_alloc_zeroed(0x4c,"..\\lib\\newwins.cpp",0x9a0);
    frame.default_up.checked = frame.default_up.allocated;
    if (frame.default_up.checked != 0) {
      frame.default_up.window = newwins_1c959(frame.default_up.allocated,frame.layout,frame.scroll_x + -0x1d,frame.scroll_y + -0x1d,frame.scroll_x + 0x1d, frame.scroll_y,resmgr_entry_ptr(DAT_0018aa7c,0xb),resmgr_entry_ptr(DAT_0018aa7c,0xc),resmgr_entry_ptr(DAT_0018aa7c,0xd),newwins_1ee85);
    }
    else {
      frame.default_up.window = frame.default_up.checked;
    }
    window[0x27] = (int)frame.default_up.window;
    frame.default_down.allocated = (int *)util_alloc_zeroed(0x4c,"..\\lib\\newwins.cpp",0x9aa);
    frame.default_down.checked = frame.default_down.allocated;
    if (frame.default_down.checked != 0) {
      frame.default_down.window = newwins_1c959(frame.default_down.allocated,frame.layout,frame.scroll_x + -0x1d,frame.scroll_y + 1,frame.scroll_x + 0x1d, frame.scroll_y + 0x1e,resmgr_entry_ptr(DAT_0018aa7c,0xe),resmgr_entry_ptr(DAT_0018aa7c,0xf),resmgr_entry_ptr(DAT_0018aa7c,0x10),newwins_1ef76);
    }
    else {
      frame.default_down.window = frame.default_down.checked;
    }
    window[0x28] = (int)frame.default_down.window;
  }
  *(ushort *)(window[0x27] + 0x14) |= 0x2110;
  *(ushort *)(window[0x28] + 0x14) |= 0x2110;
  frame.content_storage = (int *)util_alloc_zeroed(0x38,"..\\lib\\newwins.cpp",0x9b9);
  frame.content_checked = frame.content_storage;
  if (frame.content_checked != 0) {
    frame.content_constructed = newwins_1ae45(frame.content_storage,frame.parent,*(int *)(frame.theme + 0x10) >> 0x18, *(int *)(frame.theme + 0xb) >> 0x18, (*(int *)(frame.theme + 0x10) >> 0x18) + frame.width, (*(int *)(frame.theme + 0xb) >> 0x18) + frame.height,0);
  }
  else {
    frame.content_constructed = frame.content_checked;
  }
  frame.content = frame.content_constructed;
  window[0x26] = (int)frame.content;
  if ((*(int *)((char *)&DAT_00102f6c - 2) >> 16) != -1) {
    *(byte *)(window[0x26] + 0x15) |= 4;
  }
  else {
    *(byte *)(window[0x26] + 0x15) |= 0x24;
  }
  frame.event.kind = 8;
  frame.event.argument = (unsigned int)window;
  frame.event.callback = (code *)(newwins_1f09b);
  newwins_1c63a(frame.content,&frame.event);
  frame.width += (*(int *)(frame.theme + 0x10) >> 0x18) + (*(int *)(frame.theme + 0x13) >> 0x18);
  frame.height += (*(int *)(frame.theme + 0xb) >> 0x18) + (*(int *)(frame.theme + 0xe) >> 0x18);
  if ((int)DAT_00105340 <= left + frame.width + 0x1e) {
    left = (DAT_00105340 - frame.width) + -0x1e;
  }
  if ((int)DAT_00105344 <= top + frame.height) {
    top = DAT_00105344 - frame.height;
  }
  *(short *)(frame.parent + 6) = (short)left;
  *(short *)((char *)frame.parent + 0x1a) = (short)top;
  *(short *)(frame.parent + 7) = (short)left + (int)(short)frame.width + -1;
  *(short *)((char *)frame.parent + 0x1e) = (short)(top + frame.height - 1);
  *(byte *)(frame.parent + 5) |= 0x1c;
  awayteam_restore_draw_state();
  awaycurs_3d791(1);
  DAT_0018aacc = 0xffffffff;
  DAT_0018aad0 = 0xffffffff;
  return window;
}

int * newwins_1fd66(int param_1,undefined4 param_2)

{
  int local_14;
  
  for (local_14 = 0; local_14 < *(int *)(param_1 + 0x84); local_14 = local_14 + 1) {
    univrtns_5f262(*(Doab **)(*(int *)(param_1 + 0x88) + local_14 * 4));
  }
  util_free(*(Menu **)(param_1 + 0x88));
  if (newwins_20d58(param_1) != -1) {
    (*(undefined2 *)((char *)&DAT_00102f12 + 2)) = *(undefined2 *)(param_1 + 0x20);
    (*(undefined2 *)((char *)&DAT_00102f16 + 0)) = *(undefined2 *)(param_1 + 0x22);
  }
  awaycurs_3d791(0);
  return newwins_1cc98(param_1,1);
}

/** @brief (not yet identified)
 *  @note DOS VA 0x1fe10, 418 bytes. */
undefined4 newwins_1fe10(int param_1,char *param_2)

{
  Menu *self;
  int local_2e;
  int local_2c;
  int local_28;
  int local_24;
  int local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  local_24 = newwins_20dd8(newwins_20dd8(param_1));
  awayteam_save_draw_state();
  if ((*param_2 == '\x06') || ((*param_2 != '\a' && ((*(unsigned *)(param_1 + 0x14) & 1) != 0)))) {
    local_20 = 1;
  }
  else {
    local_20 = 0;
  }
  awayteam_select_font(*(int *)(local_24 + 0x58) + local_20);
  self = *(Menu **)(param_2 + 0xc);
  local_14 = (int)(((*(int *)(param_1 + 0x22) >> 0x10) - (*(int *)(param_1 + 0x1e) >> 0x10)) - (awayteam_33d30(self,strlen(&self->field0_0x0)) + 0x21 + ((*(int *)(local_24 + 0x5c)) - ((*(int *)(local_24 + 0x5c)) >> 0x1f) >> 1))) / 2;
  if (local_14 < 0) {
    local_14 = 0;
  }
  local_14 = local_14 + (*(int *)(param_1 + 0x1e) >> 0x10);
  if (local_20 != 0) {
    local_2c = 9;
  }
  else {
    local_2c = 10;
  }
  awayteam_329bc(local_14 + 0xb,(*(int *)(param_1 + 0x20) >> 0x10) + 5,resmgr_entry_ptr(DAT_0018aa7c,(int)local_2c));
  awayteam_33e06((*(int *)(local_24 + 0x5c) - (*(int *)(local_24 + 0x5c) >> 0x1f) >> 1) + local_14 + 0x16, *(int *)(param_1 + 0x20) >> 0x10,self);
  awayteam_update_span_bounds (*(int *)(param_1 + 0x1e) >> 0x10,(*(int *)(param_1 + 0x20) >> 0x10) + -4, *(int *)(param_1 + 0x22) >> 0x10, (int)(short)((uint)*(undefined4 *)(param_1 + 0x24) >> 0x10));
  awayteam_restore_draw_state();
  return 0xffffffff;
}

int * newwins_1ffb2(int *param_1,int param_2,int param_3,char *param_4,int param_5,int param_6,
                  int param_7)

{
  void *pvVar6;
  int *piVar3;
  int local_98;
  int local_94;
  int *local_90;
  int local_8c;
  int local_88;
  WinHandler handler = {0};
  int *local_70;
  int *local_6c;
  int local_68;
  undefined4 *local_64;
  int *local_60;
  int *local_5c;
  int *local_58;
  undefined4 *local_54;
  undefined *local_50;
  uint local_4c;
  int local_48;
  uint local_44;
  int *local_40;
  int local_3c;
  int local_38;
  uint local_34;
  int local_30;
  void *local_2c;
  void *local_28;
  int *local_24;
  void *local_20;
  void *local_1c;
  int local_18;
  int local_14;
  
  param_1 = newwins_1cb84(param_1,&DAT_0018aa44,param_2,param_3,&DAT_00102f1c);
  local_54 = (undefined4 *)(&param_1);
  piVar3 = sprite_23ce6(param_1 + 0x23,newwins_1cb23(param_6),0);
  param_1 = piVar3 + -0x23;
  local_64 = (undefined4 *)(&param_1);
  piVar3[-2] = param_6;
  piVar3[-1] = g_game_clock + 0x898;
  piVar3[0x2e] = 0;
  local_60 = param_1;
  local_5c = param_1;
  sprite_24492(piVar3,0);
  newwins_20d30(param_1 + 0x23);
  adminmnu_124b8(param_1 + 0x23,newwins_20d78(param_1) + -10);
  awayteam_save_draw_state();
  awayteam_select_font(param_1[0x16]);
  local_5c[0x1b] = 0x1d;
  local_5c[0x1c] = param_1[0x17];
  local_5c[0x19] = param_1[0x18];
  local_5c[0x1a] = param_1[0x18];
  local_5c[0x1d] = param_1[0x18] / 2;
  param_1[0x52] = univrtns_cvt_string(param_4,*(int *)((char *)param_1 + 0x5a) >> 0x10,0x140);
  local_50 = &DAT_00102f1c;
  local_48 = 0;
  local_44 = 0;
  for (local_40 = (int *)param_1[0x52]; *local_40 != 0; local_40 = local_40 + 1) {
    local_4c = awayteam_33d30((Menu *)*local_40,strlen((char *)*local_40));
    if ((int)local_44 < (int)local_4c) {
      local_44 = local_4c;
    }
    local_48 = local_48 + local_5c[0x18] + local_5c[0x1d];
  }
  local_48 = local_48 - local_5c[0x1d];
  local_3c = local_5c[0x1a] + local_48 + local_5c[0x19];
  if (local_3c < 0x4e) {
    local_68 = 0x4e - local_3c;
    local_5c[0x19] = local_5c[0x19] + local_68 / 3;
    local_48 = local_5c[0x1a] + (local_3c - local_5c[0x19]);
  }
  local_48 = local_48 + 0x14;
  local_34 = 0;
  for (local_38 = 0; *(int *)(local_38 * 4 + param_5) != 0; local_38 = local_38 + 1) {
    local_4c = awayteam_33d30(*(Menu **)(local_38 * 4 + param_5),strlen(*(char **)(local_38 * 4 + param_5)));
    if ((int)local_34 < (int)local_4c) {
      local_34 = local_4c;
    }
  }
  local_30 = local_34 + 0x21 + (local_5c[0x17] - (local_5c[0x17] >> 0x1f) >> 1);
  if ((int)local_44 < local_30 * local_38) {
    local_44 = local_30 * local_38;
  }
  else {
    local_30 = (int)local_44 / local_38;
  }
  newwins_1d5cb(local_5c,&local_44,&local_48,local_50);
  local_2c = util_alloc_zeroed(0x38,"..\\lib\\newwins.cpp",0xa60);
  local_28 = local_2c;
  if (local_2c != (void *)0x0) {
    local_70 = newwins_1ae45(local_2c,local_5c,0xffffffe7,local_48 / 2 + -0x13,0,0,1);
  }
  else {
    local_70 = (int *)0x0;
  }
  local_58 = local_70;
  *(short *)(local_70 + 7) = (short)local_70[6] + 0x1e;
  *(short *)((char *)local_70 + 0x1e) = *(short *)((char *)local_70 + 0x1a) + 0x39;
  *(undefined2 *)(local_5c + 0x1e) = 0xffe8;
  handler.event = 8;
  handler.arg = (long)(param_1 + 0x23);
  handler.callback = (void *)newwins_1e070;
  newwins_1c63a(local_70, &handler);
  local_20 = util_alloc_zeroed(0x38,"..\\lib\\newwins.cpp",0xa69);
  local_1c = local_20;
  if (local_20 != (void *)0x0) {
    local_6c = newwins_1ae45(local_20,local_60,*(int *)(local_50 + 0x10) >> 0x18, *(int *)(local_50 + 0xb) >> 0x18, (*(int *)(local_50 + 0x10) >> 0x18) + local_44, (*(int *)(local_50 + 0xb) >> 0x18) + local_48,0);
  }
  else {
    local_6c = (int *)0x0;
  }
  local_24 = local_6c;
  handler.event = 8;
  handler.arg = param_1[0x52];
  handler.callback = (void *)newwins_1df96;
  newwins_1c63a(local_6c, &handler);
  local_18 = 0;
  for (local_14 = 0; local_14 < local_38; local_14 = local_14 + 1) {
    pvVar6 = util_alloc_zeroed(0x38,"..\\lib\\newwins.cpp",0xa74);
    if (pvVar6 != (void *)0x0) {
      local_90 = newwins_1ae45(pvVar6,local_24,local_5c[0x1b] + local_18,local_48 + -0x15, local_5c[0x1b] + local_18 + local_30,local_48,0);
    }
    else {
      local_90 = (int *)0x0;
    }
    local_58 = local_90;
    handler.event = 6;
    handler.arg = *(int *)(local_14 * 4 + param_5);
    handler.callback = (void *)newwins_1fe10;
    newwins_1c63a(local_90, &handler);
    handler.event = 7;
    handler.arg = *(int *)(local_14 * 4 + param_5);
    handler.callback = (void *)newwins_1fe10;
    newwins_1c63a(local_58, &handler);
    handler.event = 3;
    handler.arg = local_14;
    handler.callback = (void *)newwins_1d575;
    newwins_1c63a(local_58, &handler);
    handler.event = 8;
    handler.arg = *(int *)(local_14 * 4 + param_5);
    handler.callback = (void *)newwins_1fe10;
    newwins_1c63a(local_58, &handler);
    local_18 = local_18 + local_30;
  }
  local_44 = local_44 + (*(int *)(local_50 + 0x13) >> 0x18) + (*(int *)(local_50 + 0x10) >> 0x18);
  local_48 = local_48 + (*(int *)(local_50 + 0xe) >> 0x18) + (*(int *)(local_50 + 0xb) >> 0x18);
  if (DAT_00105340 <= (int)(param_2 + local_44)) {
    param_2 = DAT_00105340 - local_44;
  }
  if (DAT_00105344 <= param_3 + local_48) {
    param_3 = DAT_00105344 - local_48;
  }
  *(short *)(local_60 + 6) = (short)param_2;
  *(short *)((char *)local_60 + 0x1a) = (short)param_3;
  *(short *)(local_60 + 7) = (short)param_2 + (short)local_44 + -1;
  *(short *)((char *)local_60 + 0x1e) = (short)param_3 + (short)local_48 + -1;
  *(byte *)(local_60 + 5) |= 0x1c;
  if (((!!(DAT_0018955a)) && (param_7 != 0)) && (resmgr_215b4(param_7))) {
    param_1[0x51] = (int)sound_load_sample((char *)(param_7),0,0);
    sounds_play_sample(param_1[0x51],DAT_00102ac4);
    for (local_94 = 0; local_94 < 100; local_94 = local_94 + 1) {
      sounds_sound_confused();
      if (sound_is_playing(param_1[0x51])) break;
    }
  }
  awayteam_restore_draw_state();
  awaycurs_3d791(1);
  return param_1;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x20655, 138 bytes. */
int * newwins_20655(int param_1,undefined4 param_2)

{
  
  if (*(int *)(param_1 + 0x144) != 0) {
    sound_free_sample(*(Menu **)(param_1 + 0x144));
  }
  DAT_0018aa8c = 0;
  univrtns_5f262(*(Doab **)(param_1 + 0x148));
  awaycurs_3d791(0);
  return newwins_1cc98(sprite_destroy(param_1 + 0x8c,0) + -0x23,1);
}

/** @brief (not yet identified)
 *  @note DOS VA 0x206df, 1358 bytes. */
int * newwins_206df(int *param_1,int param_2,int param_3,char *param_4,int param_5)

{
  void *pvVar3;
  int *local_90;
  int local_8c;
  int local_88;
  WinHandler handler = {0};
  int *local_70;
  int *local_6c;
  int local_68;
  undefined4 *local_64;
  int *local_60;
  int *local_5c;
  int *local_58;
  int local_54;
  undefined *local_50;
  uint local_4c;
  int local_48;
  uint local_44;
  int *local_40;
  int local_3c;
  int local_38;
  uint local_34;
  int local_30;
  void *local_2c;
  void *local_28;
  int *local_24;
  void *local_20;
  void *local_1c;
  int local_18;
  int local_14;
  
  param_1 = newwins_1cb84(param_1,&DAT_0018aa44,param_2,param_3,&DAT_00102f1c);
  local_64 = (undefined4 *)(&param_1);
  local_60 = param_1;
  local_5c = param_1;
  awayteam_save_draw_state();
  awayteam_select_font(param_1[0x16]);
  local_5c[0x1b] = 0x1d;
  local_5c[0x1c] = param_1[0x17];
  local_5c[0x19] = param_1[0x18];
  local_5c[0x1a] = param_1[0x18];
  local_5c[0x1d] = param_1[0x18] / 2;
  param_1[0x21] = univrtns_cvt_string(param_4,*(int *)((char *)param_1 + 0x5a) >> 0x10,0x140);
  local_50 = &DAT_00102f1c;
  local_48 = 0;
  local_44 = 0;
  for (local_40 = (int *)param_1[0x21]; *local_40 != 0; local_40 = local_40 + 1) {
    local_4c = awayteam_33d30((Menu *)*local_40,strlen((char *)*local_40));
    if ((int)local_44 < (int)local_4c) {
      local_44 = local_4c;
    }
    local_48 = local_48 + local_5c[0x18] + local_5c[0x1d];
  }
  local_48 = local_48 - local_5c[0x1d];
  local_3c = local_5c[0x1a] + local_48 + local_5c[0x19];
  if (local_3c < 0x4e) {
    local_68 = 0x4e - local_3c;
    local_5c[0x19] = local_5c[0x19] + local_68 / 3;
    local_48 = local_5c[0x1a] + (local_3c - local_5c[0x19]);
  }
  local_48 = local_48 + 0x14;
  local_34 = 0;
  for (local_38 = 0; *(int *)(local_38 * 4 + param_5) != 0; local_38 = local_38 + 1) {
    local_4c = awayteam_33d30(*(Menu **)(local_38 * 4 + param_5),strlen(*(char **)(local_38 * 4 + param_5)));
    if ((int)local_34 < (int)local_4c) {
      local_34 = local_4c;
    }
  }
  local_30 = local_34 + 0x21 + (local_5c[0x17] - (local_5c[0x17] >> 0x1f) >> 1);
  if ((int)local_44 < local_30 * local_38) {
    local_44 = local_30 * local_38;
  }
  else {
    local_30 = (int)local_44 / local_38;
  }
  newwins_1d5cb(local_5c,&local_44,&local_48,local_50);
  local_2c = util_alloc_zeroed(0x38,"..\\lib\\newwins.cpp",0xaeb);
  local_28 = local_2c;
  if (local_2c != (void *)0x0) {
    local_70 = newwins_1ae45(local_2c,local_5c,0xffffffe7,local_48 / 2 + -0x13,0,0,1);
  }
  else {
    local_70 = (int *)0x0;
  }
  local_58 = local_70;
  *(short *)(local_70 + 7) = (short)local_70[6] + 0x1e;
  *(short *)((char *)local_70 + 0x1e) = *(short *)((char *)local_70 + 0x1a) + 0x39;
  *(undefined2 *)(local_5c + 0x1e) = 0xffe8;
  local_20 = util_alloc_zeroed(0x38,"..\\lib\\newwins.cpp",0xaf4);
  local_1c = local_20;
  if (local_20 != (void *)0x0) {
    local_6c = newwins_1ae45(local_20,local_60,*(int *)(local_50 + 0x10) >> 0x18, *(int *)(local_50 + 0xb) >> 0x18, (*(int *)(local_50 + 0x10) >> 0x18) + local_44, (*(int *)(local_50 + 0xb) >> 0x18) + local_48,0);
  }
  else {
    local_6c = (int *)0x0;
  }
  local_24 = local_6c;
  handler.event = 8;
  handler.arg = param_1[0x21];
  handler.callback = (void *)newwins_1df96;
  newwins_1c63a(local_6c, &handler);
  local_18 = 0;
  for (local_14 = 0; local_14 < local_38; local_14 = local_14 + 1) {
    pvVar3 = util_alloc_zeroed(0x38,"..\\lib\\newwins.cpp",0xaff);
    if (pvVar3 != (void *)0x0) {
      local_90 = newwins_1ae45(pvVar3,local_24,local_5c[0x1b] + local_18,local_48 + -0x15, local_5c[0x1b] + local_18 + local_30,local_48,0);
    }
    else {
      local_90 = (int *)0x0;
    }
    local_58 = local_90;
    handler.event = 6;
    handler.arg = *(undefined4 *)(local_14 * 4 + param_5);
    handler.callback = (void *)newwins_1fe10;
    newwins_1c63a(local_90, &handler);
    handler.event = 7;
    handler.arg = *(undefined4 *)(local_14 * 4 + param_5);
    handler.callback = (void *)newwins_1fe10;
    newwins_1c63a(local_58, &handler);
    handler.event = 3;
    handler.arg = local_14;
    handler.callback = (void *)newwins_1d575;
    newwins_1c63a(local_58, &handler);
    handler.event = 8;
    handler.arg = *(int *)(local_14 * 4 + param_5);
    handler.callback = (void *)newwins_1fe10;
    newwins_1c63a(local_58, &handler);
    local_18 = local_18 + local_30;
  }
  local_44 = local_44 + (*(int *)(local_50 + 0x13) >> 0x18) + (*(int *)(local_50 + 0x10) >> 0x18);
  local_48 = local_48 + (*(int *)(local_50 + 0xe) >> 0x18) + (*(int *)(local_50 + 0xb) >> 0x18);
  if (DAT_00105340 <= (int)(param_2 + local_44)) {
    param_2 = DAT_00105340 - local_44;
  }
  if (DAT_00105344 <= param_3 + local_48) {
    param_3 = DAT_00105344 - local_48;
  }
  *(short *)(local_60 + 6) = (short)param_2;
  *(short *)((char *)local_60 + 0x1a) = (short)param_3;
  *(short *)(local_60 + 7) = (short)param_2 + (short)local_44 + -1;
  *(short *)((char *)local_60 + 0x1e) = (short)param_3 + (short)local_48 + -1;
  *(byte *)(local_60 + 5) |= 0x1c;
  awayteam_restore_draw_state();
  awaycurs_3d791(1);
  return param_1;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x20c2d, 72 bytes. */
int * newwins_20c2d(int param_1,undefined4 param_2)

{
  
  univrtns_5f262(*(Doab **)(param_1 + 0x84));
  awaycurs_3d791(0);
  return newwins_1cc98(param_1,1);
}

/** @brief (not yet identified)
 *  @note DOS VA 0x20cec, 34 bytes. */
undefined4 newwins_20cec(int param_1)

{
  return *(undefined4 *)(param_1 + 0xa4);
}

/** @brief (not yet identified)
 *  @note DOS VA 0x20d10, 31 bytes. */
undefined4 newwins_20d10(int param_1)

{
  return *(undefined4 *)(param_1 + 0x3c);
}

/** @brief (not yet identified)
 *  @note DOS VA 0x20d30, 40 bytes. */
void newwins_20d30(int param_1)

{
  *(byte *)(param_1 + 0x38) |= 1;
  *(ushort *)(param_1 + 0x14) &= 0xfddf;
  *(byte *)(param_1 + 0x14) |= 0x1c;
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x20d58, 31 bytes. */
undefined4 newwins_20d58(int param_1)

{
  return *(undefined4 *)(param_1 + 0x40);
}

/** @brief (not yet identified)
 *  @note DOS VA 0x20d78, 31 bytes. */
undefined4 newwins_20d78(int param_1)

{
  return *(undefined4 *)(param_1 + 0x10);
}

/** @brief (not yet identified)
 *  @note DOS VA 0x20d98, 31 bytes. */
undefined4 newwins_20d98(int param_1)

{
  return *(undefined4 *)(param_1 + 0xc);
}

/** @brief (not yet identified)
 *  @note DOS VA 0x20db8, 31 bytes. */
undefined4 newwins_20db8(int param_1)

{
  return *(undefined4 *)(param_1 + 8);
}

/** @brief (not yet identified)
 *  @note DOS VA 0x20dd8, 30 bytes. */
undefined4 newwins_20dd8(undefined4 *param_1)

{
  return *param_1;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x20df8, 35 bytes. */
void newwins_20df8(undefined4 param_1)

{
  zip_set_path(&DAT_0018aafc,param_1);
  return;
}

struct LooseResourceName {
  char name[13];
  unsigned char directory;
};

/** @brief Register nonempty files in a resource directory.
 *  @note DOS VA 0x20e1b, 246 bytes. */
void newwins_20e1b(int directory_path, undefined4 directory_code)
{
  LooseResourceName resource;
  struct find_t found;
  char pattern[144];
  uint result;

  if (directory_path == 0) {
    sttng_fatal_error(1, "Internal Error\n", config_error_exit_code());
  }
  runtime_b0b03(pattern, "%s*.*", directory_path);
  result = _dos_findfirst(pattern, 0, &found);
  while (result == 0) {
    result = _dos_findnext(&found);
  }
  result = _dos_findfirst(pattern, 0, &found);
  while (result == 0) {
    if (found.size != 0) {
      strcpy(resource.name, found.name);
      resource.directory = (unsigned char)directory_code;
      zip_add_file(&DAT_0018aafc, &resource, found.size);
    }
    result = _dos_findnext(&found);
  }
}

/** @brief Register a loose CD resource or initialize the install directory index.
 *  @note DOS VA 0x20f11, 168 bytes. */
void newwins_20f11(char *name)
{
  LooseResourceName resource;
  struct stat info;
  char path[256];

  if (name != 0) {
    runtime_b0b03(path, "%s%s", &DAT_001895f0, name);
    if (stat(path, &info) == 0) {
      strcpy(resource.name, name);
      resource.directory = 0x20;
      zip_add_file(&DAT_0018aafc, &resource, info.st_size);
    }
  }
  else {
    zip_open(&DAT_0018aafc, 0, 0);
    newwins_20e1b(&g_install_path, 0x40);
  }
  return;
}
