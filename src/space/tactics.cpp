/** @file tactics.cpp */

#define NOPROTO_tactics_tactic_way_point
#define NOPROTO_tactics_mono_print_wrapper
#define NOPROTO_tactics_tactic_set_bearing
#define NOPROTO_tactics_tactic_set_story
#define NOPROTO_tactics_tactic_when_fired
#define NOPROTO_tactics_7fc81
#define NOPROTO_tactics_tactic_when_story

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
void tactics_tactic_way_point(void);
void tactics_mono_print_wrapper(void);
void tactics_tactic_set_bearing(void);
void tactics_tactic_set_story(void);

int runtime_b2e10(...);
int runtime_b81ec(...);
bool tactics_tactic_when_fired(void);
uint tactics_7fc81(void);
uint tactics_tactic_when_story(void);

/** @brief (not yet identified)
 *  @note DOS VA 0x7cf24, 187 bytes. */
void tactics_7cf24(int param_1)

{
  uint local_14;
  
  if (*(int *)(param_1 + 0x6c) != 0) {
    lists_for_each(*(Menu **)(param_1 + 0x6c),0);
  }
  *(undefined4 *)(param_1 + 0x6c) = 0;
  for (local_14 = 0; local_14 <= *(uint *)(param_1 + 0x54); local_14++) {
    lists_for_each(*(Menu **)(local_14 * 4 + param_1 + 0x2c),0);
    *(undefined4 *)(local_14 * 4 + param_1 + 0x2c) = 0;
  }
  if (*(signed char *)(param_1 + 0x18) == (signed char)'\0') {
    sprite_free(*(undefined4 *)(param_1 + 4),"..\\space\\tactics.cpp",0x1e6);
  }
  *(undefined4 *)(param_1 + 0x10) = 0;
  sprite_free(param_1,"..\\space\\tactics.cpp",0x1ea);
  return;
}

void tactics_cannot_attach_tactic(int param_1,char *param_2)

{
  SCRIPT *pSVar1;
  
  if (param_1 == 0) {
    mono_print("Cannot attach a tactic to a NULL entity.\n");
  }
  else {
    pSVar1 = tactics_7d0c1(param_2);
    *(SCRIPT **)(param_1 + 0x550) = pSVar1;
    if (*(int *)(param_1 + 0x550) == 0) {
      mono_print("Problem with ai tactic \"%s\"\n",param_2);
    }
    else {
      *(undefined4 *)(*(int *)(param_1 + 0x550) + 0x20) = *(undefined4 *)(param_1 + 0x1c);
      *(int *)(*(int *)(param_1 + 0x550) + 0x24) = param_1;
      *(undefined1 *)(param_1 + 0x554) = 1;
    }
  }
  return;
}

/** @brief (inferred [inf]) contains the string "Cannot dettach a tactic from a NULL entity.\\n"
 *  @note DOS VA 0x7d070, 81 bytes. */
void tactics_cannot_dettach_tactic(int param_1)

{
  if (param_1 == 0) {
    mono_print("Cannot dettach a tactic from a NULL entity.\n");
  }
  else {
    if (*(int *)(param_1 + 0x550) != 0) {
      tactics_7cf24(*(undefined4 *)(param_1 + 0x550));
    }
    *(undefined4 *)(param_1 + 0x550) = 0;
  }
  return;
}

extern undefined4 DAT_00000004;
extern undefined4 DAT_00000008;
SCRIPT * tactics_7d0c1(char *param_1)

{
  byte *pbVar1;
  int *piVar2;
  SCRIPT *pSVar3;
  undefined4 uVar4;
  uint local_20;
  
  pSVar3 = (SCRIPT *)(_ncalloc(0x70,0xf9cd7));
  if (pSVar3 == (SCRIPT *)0x0) {
    mono_print("%s\n","Couldn\'t create buffer for tactic script!");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\tactics.cpp",0x234);
    uVar4 = config_error_exit_code();
    sttng_fatal_error(0,"Couldn\'t create buffer for tactic script!",uVar4);
  }
  *(undefined4 *)&pSVar3->field_0x14 = 0;
  pSVar3->field_0x18 = 0;
  *(undefined4 *)&pSVar3->field_0x54 = 0;
  if (!!(pSVar3->field_0x18)) {
    *(int *)&pSVar3->field_0x4 = DAT_00000004;
    *(undefined4 *)&pSVar3->field_0x8 = DAT_00000008;
    pSVar3->field0_0x0 = (*(uint *)0x0);
    *(int *)&pSVar3->field_0xc = DAT_00000004 + 0x6b;
    for (local_20 = 0; local_20 < 10; local_20 = local_20 + 1) {
      *(undefined4 *)(&pSVar3->field_0x2c + local_20 * 4) = 0;
    }
    pSVar3->field_0x18 = 1;
    pSVar3->field_0x5c = 0;
  }
  else {
    uVar4 = resmgr_2160c(param_1,pSVar3);
    *(undefined4 *)&pSVar3->field_0x4 = uVar4;
    if (*(int *)&pSVar3->field_0x4 == 0) {
      sprite_free(pSVar3,"..\\space\\tactics.cpp",0x25e);
      mono_print("Couldn\'t load tactic file \"%s\".\n",param_1);
      return (SCRIPT *)0x0;
    }
    strcpy(&pSVar3->field_0x5c,param_1);
    *(undefined4 *)&pSVar3->field_0xc = *(undefined4 *)&pSVar3->field_0x4;
    *(int *)&pSVar3->field_0x8 = *(int *)&pSVar3->field_0x4 + pSVar3->field0_0x0;
    if ((((**(char **)&pSVar3->field_0xc != 'T') || (*(signed char *)(*(int *)&pSVar3->field_0xc + 1) != 'A')) || (*(signed char *)(*(int *)&pSVar3->field_0xc + 2) != 'C')) || (((*(signed char *)(*(int *)&pSVar3->field_0xc + 3) != 'T' || (*(signed char *)(*(int *)&pSVar3->field_0xc + 4) != 'I')) || ((*(signed char *)(*(int *)&pSVar3->field_0xc + 5) != 'C' || (*(signed char *)(*(int *)&pSVar3->field_0xc + 6) != 'S')))))) {
      mono_print("TACTIC> *ERROR* Invalid tactic file!\n");
      for (local_20 = 0; local_20 < 0x80; local_20 = local_20 + 1) {
        pbVar1 = *(byte **)&pSVar3->field_0xc;
        *(int *)&pSVar3->field_0xc = *(int *)&pSVar3->field_0xc + 1;
        mono_print("%X ",(uint)*pbVar1);
        if ((local_20 & 0x1f) == 0) {
          mono_print(&DAT_000f9dcf);
        }
      }
      return (SCRIPT *)0x0;
    }
    *(int *)&pSVar3->field_0xc = *(int *)&pSVar3->field_0xc + 0x6b;
    pSVar3->field_0x18 = 0;
    for (local_20 = 0; local_20 < 10; local_20 = local_20 + 1) {
      *(undefined4 *)(&pSVar3->field_0x2c + local_20 * 4) = 0;
    }
  }
  DAT_00210d98 = (undefined4)((Menu *)lists_push_front(DAT_00210d98,pSVar3));
  *(undefined4 *)&pSVar3->field_0x58 = 1;
  *(undefined4 *)&pSVar3->field_0x1c = 0;
  *(undefined4 *)&pSVar3->field_0x6c = 0;
  *(undefined4 *)&pSVar3->field_0x10 = 0;
  do {
    piVar2 = *(int **)&pSVar3->field_0xc;
    if (*piVar2 == 3) {
      mono_print("page: %s\n",piVar2 + 5);
      if (runtime_b2e10(piVar2 + 5,"kernel") == 0) {
        *(int *)&pSVar3->field_0x14 = *(int *)&pSVar3->field_0x4 + piVar2[3];
      }
    }
    *(int *)&pSVar3->field_0xc = (int)piVar2 + piVar2[2] + 0xc;
  } while (*(uint *)&pSVar3->field_0xc < *(uint *)&pSVar3->field_0x8);
  *(int *)&pSVar3->field_0xc = *(int *)&pSVar3->field_0x4 + 0x6b;
  return pSVar3;
}

/** @brief (inferred [inf]) contains the string "TACTIC> Source is buffer.\\n"
 *  @note DOS VA 0x7d458, 262 bytes. */
void tactics_tactic_source_buffer(int param_1)

{
  DAT_00210d90 = *(int *)(param_1 + 0x1c);
  DAT_00210d9c = *(int *)(param_1 + 0x24);
  DAT_00210da0 = *(undefined4 *)(DAT_00210d9c + 0x548);
  if ((*(int *)(DAT_00210d9c + 0x15) >> 0x18 == 2) && (!(DAT_00210d95))) {
    DAT_00210d94 = '\x01';
  }
  DAT_00210da4 = DAT_00210d9c;
  if ((*(int *)(param_1 + 0x58) == 0) && (*(int *)(*(int *)(param_1 + 0x54) * 4 + param_1 + 0x2c) != 0)) {
    if (DAT_00210d90 != 0) {
      mono_print("TACTIC> Source is queue.\n");
    }
    *(undefined4 *)(param_1 + 0x58) = 0;
    tactics_7d9b2(param_1);
  }
  else {
    if (DAT_00210d90 != 0) {
      mono_print("TACTIC> Source is buffer.\n");
    }
    *(undefined4 *)(param_1 + 0x58) = 1;
    do {
      tactics_tactic_queue_empty(param_1);
    } while (!!(DAT_00210d94));
  }
  *(int *)(param_1 + 0x1c) = DAT_00210d90;
  if (DAT_00210d90 != 0) {
    mono_print("TACTIC> ------------\n");
  }
  return;
}

void tactics_7d55e(int param_1)

{
  if (*(int *)(param_1 + 0x14) != 0) {
    *(undefined4 *)(param_1 + 0xc) = *(undefined4 *)(param_1 + 0x14);
    *(undefined4 *)(param_1 + 0x58) = 1;
  }
  else {
    mono_print("No kernel page for delegation\n");
  }
  return;
}

extern undefined * PTR_FUN_00166374;
/** @brief (inferred [inf]) contains the string "TACTIC> Queue empty. (%s)\\n"
 *  @note DOS VA 0x7d59e, 1028 bytes. */
void tactics_tactic_queue_empty(int param_1)

{
  int local_28;
  int local_24;
  uint local_20;
  undefined4 *local_1c;
  int local_18;
  Menu *local_14;
  
  local_1c = *(undefined4 **)(param_1 + 0xc);
  if (*(uint *)(param_1 + 8) <= *(uint *)(param_1 + 0xc)) {
    if (*(int *)(param_1 + 0x6c) == 0) {
      *(undefined4 *)(param_1 + 0x58) = 0;
      if (*(int *)(*(int *)(param_1 + 0x54) * 4 + param_1 + 0x2c) == 0) {
        mono_print("TACTIC> Queue empty. (%s)\n",DAT_00210da4);
        *(int *)(param_1 + 0xc) = *(int *)(param_1 + 4) + 0x6b;
        return;
      }
      return;
    }
    local_14 = (Menu *)**(undefined4 **)(param_1 + 0x6c);
    *(int **)(param_1 + 0x6c) = lists_find_prev(*(Menu **)(param_1 + 0x6c),local_14);
    *(Menu **)(param_1 + 0xc) = local_14;
    if (DAT_00210d90 == 0) {
      return;
    }
    mono_print("TACTIC> Returning to address (%p) (%s)\n",*(undefined4 *)(param_1 + 0xc), DAT_00210da4);
    return;
  }
  switch(*local_1c) {
  case 0:
    tactics_7dd74(param_1);
    break;
  case 1:
    local_20 = local_1c[1];
    if (local_20 >= 10) {
      if (local_20 <= 0xa) {
        tactics_tactic_queue_type(param_1);
        *(int *)(param_1 + 0xc) = (int)local_1c + local_1c[2] + 0xc;
        return;
      }
      if (0x23 < local_20) {
        if (local_20 <= 0x24) {
          tactics_tactic_way_point();
          *(undefined4 **)(param_1 + 0xc) = local_1c + 3;
          return;
        }
        if (local_20 == 0x2a) {
          tactics_tactic_returning_idle(param_1);
          return;
        }
      }
    }
    else {
      if (1 < local_20) {
        if (local_20 < 3) {
          tactics_tactic_queue_pushed(param_1);
          *(undefined4 **)(param_1 + 0xc) = local_1c + 3;
          return;
        }
        if (local_20 == 3) {
          tactics_tactic_queue_popped(param_1);
          *(undefined4 **)(param_1 + 0xc) = local_1c + 3;
          return;
        }
      }
    }
    (*(code *)(&PTR_FUN_00166374)[local_1c[1]])(local_1c + 3);
    *(int *)(param_1 + 0xc) = (int)local_1c + local_1c[2] + 0xc;
    break;
  case 2:
    local_20 = local_1c[1];
    if (local_20 >= 0x16) {
      if (local_20 <= 0x16) {
LAB_0007d716:
        tactics_bad_tactic_branch(param_1);
        return;
      }
      if (local_20 < 0x21) {
        if (local_20 == 0x1e) goto LAB_0007d716;
      }
      else {
        if (local_20 <= 0x22) {
          tactics_tactic_subroutine(param_1);
          return;
        }
        if (0x2a < local_20) {
          if (local_20 <= 0x2b) {
            tactics_tactic_set_idle(param_1);
            *(int *)(param_1 + 0xc) = (int)local_1c + local_1c[2] + 0xc;
            return;
          }
          if (local_20 == 0x2d) {
            tactics_tactic_oppose(local_1c + 3);
            *(int *)(param_1 + 0xc) = (int)local_1c + local_1c[2] + 0xc;
            return;
          }
        }
      }
    }
    else {
      if (local_20 < 4) {
        if (local_20 == 1) {
          tactics_tactic_button(param_1);
          return;
        }
      }
      else {
        if (local_20 < 6) {
          tactics_tactic_branch(param_1);
          return;
        }
        if (local_20 == 6) goto LAB_0007d716;
      }
    }
    mono_print("TACTIC> *ERROR* Unknown branch type! (%s)\n",DAT_00210da4);
    break;
  case 3:
    *(int *)(param_1 + 0xc) = (int)local_1c + local_1c[2] + 0xc;
    *(undefined4 *)(param_1 + 0x58) = 0;
    if (*(int *)(param_1 + 0x6c) != 0) {
      local_14 = (Menu *)**(undefined4 **)(param_1 + 0x6c);
      *(int **)(param_1 + 0x6c) = lists_find_prev(*(Menu **)(param_1 + 0x6c),local_14);
      *(Menu **)(param_1 + 0xc) = local_14;
      if (DAT_00210d90 != 0) {
        mono_print("TACTIC> Returning to address (%p) (%s)\n",*(undefined4 *)(param_1 + 0xc), DAT_00210da4);
      }
    }
    else {
      if (*(int *)(*(int *)(param_1 + 0x54) * 4 + param_1 + 0x2c) == 0) {
        mono_print("TACTIC> *ERROR* No event queue found & it\'s the end of the page.(%s)\n", DAT_00210da4);
      }
    }
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown token type (%d) (%s)\n",*local_1c,DAT_00210da4);
    *(int *)(param_1 + 0xc) = (int)local_1c + local_1c[2] + 0xc;
  }
  return;
}

extern undefined * PTR_FUN_001662bc;
extern undefined * PTR_FUN_00166374;
/** @brief (not yet identified)
 *  @note DOS VA 0x7d9b2, 957 bytes. */
void tactics_7d9b2(int param_1)

{
  int local_3c;
  int local_38;
  int local_34;
  int local_30;
  undefined4 *local_2c;
  int local_28;
  int local_24;
  Menu *local_20;
  int local_1c;
  uint local_18;
  int local_14;
  
  local_14 = 0;
  if (*(int *)(*(int *)(param_1 + 0x54) * 4 + param_1 + 0x2c) == 0) {
    *(undefined4 *)(param_1 + 0x58) = 1;
  }
  else {
    for (local_2c = *(undefined4 **)(*(int *)(param_1 + 0x54) * 4 + param_1 + 0x2c);
        local_2c != (undefined4 *)0x0; local_2c = (undefined4 *)local_2c[2]) {
      local_20 = (Menu *)*local_2c;
      local_1c = *(int *)((int)&local_20->field5_0x6 + 2);
      local_18 = *(uint *)&local_20->field_0x4;
      if (0x32 < local_18) {
        mono_print("TACTIC> *ERROR* Illegal Jump Address (WHEN) (%s)\n",DAT_00210da4);
        return;
      }
      if (!((*(code *)(&PTR_FUN_001662bc)[local_18])(&local_20->field7_0xc))) goto LAB_0007da16;
      if (0x32 < local_18) {
        mono_print("TACTIC> *ERROR* Illegal Jump Address (DO) (%s)\n",DAT_00210da4);
        return;
      }
      local_18 = *(uint *)((int)&local_20->field7_0xc + local_1c);
      if (local_18 == 0) {
LAB_0007dd34:
        mono_print("TACTIC> *ERROR* Unknown code in list (%s)\n",DAT_00210da4);
      }
      else {
        if (1 < local_18) {
          if (local_18 == 2) {
            *(uint **)(param_1 + 0xc) = (uint *)((int)&local_20->field7_0xc + local_1c);
            local_18 = *(uint *)((int)&local_20->field8_0x10 + local_1c);
            if (local_18 < 0x16) {
              if (local_18 < 4) {
                if (local_18 != 1) goto LAB_0007dbc3;
                tactics_tactic_button(param_1);
              }
              else if (local_18 < 5) {
                tactics_tactic_branch(param_1);
              }
              else {
                if (5 < local_18) {
                  if (local_18 == 6) goto LAB_0007dbb2;
                  goto LAB_0007dbc3;
                }
                *(int **)(*(int *)(param_1 + 0x54) * 4 + param_1 + 0x2c) = (int *)((Menu::lists_find_prev (*(Menu **)(*(int *)(param_1 + 0x54) * 4 + param_1 + 0x2c),local_20 )));
                tactics_tactic_branch(param_1);
              }
            }
            else if (local_18 <= 0x16) {
LAB_0007dbb2:
              tactics_bad_tactic_branch(param_1);
            }
            else if (local_18 < 0x22) {
              if (0x1d < local_18) {
                if (local_18 <= 0x1e) goto LAB_0007dbb2;
                if (local_18 == 0x21) {
                  tactics_tactic_subroutine(param_1);
                  goto LAB_0007dc69;
                }
              }
LAB_0007dbc3:
              mono_print("TACTIC> *ERROR* Unknown branch type! (%s)\n",DAT_00210da4);
            }
            else if (local_18 <= 0x22) {
              *(int **)(*(int *)(param_1 + 0x54) * 4 + param_1 + 0x2c) = (int *)((Menu::lists_find_prev (*(Menu **)(*(int *)(param_1 + 0x54) * 4 + param_1 + 0x2c),local_20)));
              tactics_tactic_subroutine(param_1);
            }
            else {
              if (local_18 >= 0x2b) goto LAB_0007dbc3; if (local_18 <= 0x2b) {
                if (local_18 != 0x2d) goto LAB_0007dbc3;
                tactics_tactic_oppose((int)&local_20->field11_0x18 + local_1c);
              }
              else {
                tactics_tactic_set_idle(param_1);
              }
            }
LAB_0007dc69:
            *(undefined4 *)(param_1 + 0x58) = 1;
            goto LAB_0007da16;
          }
          goto LAB_0007dd34;
        }
        local_18 = *(uint *)((int)&local_20->field8_0x10 + local_1c);
        if (local_18 < 10) {
          if (local_18 < 2) {
LAB_0007dcd1:
            (*(code *)(&PTR_FUN_00166374)[*(int *)((int)&local_20->field8_0x10 + local_1c)]) ((int)&local_20->field11_0x18 + local_1c);
          }
          else if (local_18 < 3) {
            tactics_tactic_queue_pushed(param_1);
          }
          else {
            if (local_18 != 3) goto LAB_0007dcd1;
            tactics_tactic_queue_popped(param_1);
          }
        }
        else if (local_18 <= 0xa) {
          tactics_tactic_queue_type(param_1);
        }
        else {
          if (local_18 >= 0x24) goto LAB_0007dcd1; if (local_18 <= 0x24) {
            if (local_18 != 0x2a) goto LAB_0007dcd1;
            tactics_tactic_returning_idle(param_1);
          }
          else {
            tactics_tactic_way_point();
          }
        }
      }
LAB_0007da16: ;
    }
  }
  return;
}

extern undefined * PTR_FUN_001662bc;
extern undefined * PTR_FUN_00166374;
/** @brief (not yet identified)
 *  @note DOS VA 0x7dd74, 872 bytes. */
void tactics_7dd74(int param_1)

{
  int local_38;
  int local_34;
  int local_30;
  int local_2c;
  uint local_28;
  int local_24;
  Menu *local_20;
  uint *local_1c;
  int local_18;
  int local_14;
  
  local_20 = *(Menu **)(param_1 + 0xc);
  local_1c = (uint *)(*(int *)((int)&local_20->field5_0x6 + 2) + *(int *)(param_1 + 0xc) + 0xc);
  *(int **)(*(int *)(param_1 + 0x54) * 4 + param_1 + 0x2c) = lists_push_front(*(Menu **)(*(int *)(param_1 + 0x54) * 4 + param_1 + 0x2c),local_20);
  if (!((*(code *)(&PTR_FUN_001662bc)[*(int *)&local_20->field_0x4])(&local_20->field7_0xc))) {
    *(uint *)(param_1 + 0xc) = (int)local_1c + local_1c[2] + 0xc;
    return;
  }
  local_28 = *local_1c;
  if (local_28 != 0) {
    if (local_28 < 2) {
      local_28 = local_1c[1];
      if (local_28 < 10) {
        if (1 < local_28) {
          if (local_28 < 3) {
            tactics_tactic_queue_pushed(param_1);
            return;
          }
          if (local_28 == 3) {
            tactics_tactic_queue_popped(param_1);
            return;
          }
        }
      }
      else {
        if (local_28 <= 0xa) {
          tactics_tactic_queue_type(param_1);
          return;
        }
        if (0x23 < local_28) {
          if (local_28 <= 0x24) {
            tactics_tactic_way_point();
            return;
          }
          if (local_28 == 0x2a) {
            tactics_tactic_returning_idle(param_1);
            return;
          }
        }
      }
      (*(code *)(&PTR_FUN_00166374)[local_1c[1]])(local_1c + 3);
      *(uint *)(param_1 + 0xc) = (int)local_1c + local_1c[2] + 0xc;
      return;
    }
    if (local_28 == 2) {
      *(uint **)(param_1 + 0xc) = local_1c;
      local_28 = local_1c[1];
      if (local_28 < 0x1e) {
        if (local_28 < 4) {
          if (local_28 == 1) {
            tactics_tactic_button(param_1);
            return;
          }
        }
        else {
          if (local_28 < 5) {
            tactics_tactic_branch(param_1);
            return;
          }
          if (local_28 < 6) {
            *(int **)(*(int *)(param_1 + 0x54) * 4 + param_1 + 0x2c) = (int *)((Menu::lists_find_prev (*(Menu **)(*(int *)(param_1 + 0x54) * 4 + param_1 + 0x2c),local_20)));
            tactics_tactic_branch(param_1);
            return;
          }
          if (local_28 == 6) goto LAB_0007ded0;
        }
      }
      else {
        if (local_28 <= 0x1e) {
LAB_0007ded0:
          tactics_bad_tactic_branch(param_1);
          return;
        }
        if (local_28 >= 0x22) {
          if (local_28 <= 0x22) {
            *(int **)(*(int *)(param_1 + 0x54) * 4 + param_1 + 0x2c) = (int *)((Menu::lists_find_prev (*(Menu **)(*(int *)(param_1 + 0x54) * 4 + param_1 + 0x2c),local_20)));
            tactics_tactic_subroutine(param_1);
            return;
          }
          if (0x2a < local_28) {
            if (local_28 <= 0x2b) {
              tactics_tactic_set_idle(param_1);
              return;
            }
            if (local_28 == 0x2d) {
              tactics_tactic_oppose(local_1c + 3);
              return;
            }
          }
        }
        else {
          if (local_28 == 0x21) {
            tactics_tactic_subroutine(param_1);
            return;
          }
        }
      }
      mono_print("TACTIC> *ERROR* Unknown branch type! (%s)\n",DAT_00210da4);
      return;
    }
  }
  mono_print("TACTIC> *ERROR* Unknown code was added to list (opcode: %d)\n",*local_1c);
  *(uint *)(param_1 + 0xc) = (int)local_1c + local_1c[2] + 0xc;
  return;
}

/** @brief (inferred [inf]) contains the string "TACTIC> Return address (%p) added to list (%s)\\n"
 *  @note DOS VA 0x7e0de, 107 bytes. */
void tactics_tactic_return_address(int param_1)

{
  int iVar1;
  
  iVar1 = *(int *)(*(int *)(param_1 + 0xc) + 8) + *(int *)(param_1 + 0xc) + 0xc;
  *(int **)(param_1 + 0x6c) = lists_push_front(*(Menu **)(param_1 + 0x6c),iVar1);
  if (DAT_00210d90 != 0) {
    mono_print("TACTIC> Return address (%p) added to list (%s)\n",iVar1,DAT_00210da4);
  }
  return;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x154dec.
 *  @note DOS VA 0x7e149, 197 bytes. */
void tactics_7e149(int param_1)

{
  undefined4 *local_1c;
  undefined4 local_18;
  int local_14;
  
  if ((param_1 != 0) && (*(int *)(param_1 + 0x6c) != 0)) {
    for (local_14 = 0; local_14 < 10; local_14++) {
      if (*(int *)(local_14 * 4 + param_1 + 0x2c) != 0) {
        lists_for_each(*(Menu **)(local_14 * 4 + param_1 + 0x2c),0);
        *(undefined4 *)(local_14 * 4 + param_1 + 0x2c) = 0;
      }
    }
    *(undefined4 *)(param_1 + 0x54) = 0;
    for (local_1c = *(undefined4 **)(param_1 + 0x6c); local_1c[2] != 0;
        local_1c = (undefined4 *)local_1c[2]) {
    }
    local_18 = *local_1c;
    lists_for_each(*(Menu **)(param_1 + 0x6c),0);
    *(undefined4 *)(param_1 + 0x6c) = 0;
    *(undefined4 *)(param_1 + 0xc) = local_18;
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x7e20e, 128 bytes. */
void tactics_7e20e(int *param_1)

{
  if ((((*(int *)(DAT_00210d9c + 0x24) == 0) && ((*(unsigned *)(DAT_00210d9c + 0x28) & 0x80) == 0)) && (g_countdown_deadline == 0)) && (*(int *)(DAT_00210d9c + 0x15) >> 0x18 == 2)) {
    if (*param_1 != 2) {
      flight_combined_reactor_output(DAT_00210d9c);
    }
    else {
      camera_8ef28(DAT_00210d9c);
    }
  }
  return;
}

/** @brief (inferred [inf]) contains the string "TACTIC> Queue type %s flushed.\\n"
 *  @note DOS VA 0x7e28e, 379 bytes. */
void tactics_tactic_queue_type(int param_1)

{
  Menu *local_24;
  Menu *local_20;
  uint *local_1c;
  int local_18;
  uint local_14;
  
  local_1c = (uint *)(*(int *)(param_1 + 0xc) + 0xc);
  local_14 = *local_1c;
  if (local_14 != 0) {
    if (local_14 <= 1) {
      if (DAT_00210d90 != 0) {
        mono_print("TACTIC> Buttons flushed.\n");
      }
      if (DAT_00210dac != 0) {
        lists_for_each(DAT_00210dac,0);
      }
      DAT_00210dac = (undefined4)((Menu *)0x0);
      return;
    }
    if (local_14 == 0x15) {
      if (DAT_00210d90 != 0) {
        mono_print("TACTIC> Queue flushed. (%s)\n",DAT_00210da4);
      }
      if (*(int *)(*(int *)(param_1 + 0x54) * 4 + param_1 + 0x2c) != 0) {
        lists_for_each(*(Menu **)(*(int *)(param_1 + 0x54) * 4 + param_1 + 0x2c),0);
      }
      *(undefined4 *)(*(int *)(param_1 + 0x54) * 4 + param_1 + 0x2c) = 0;
      return;
    }
  }
  mono_print("TACTIC> Queue type %s flushed.\n","*error*" + *local_1c * 0x18);
  local_24 = *(Menu **)(*(int *)(param_1 + 0x54) * 4 + param_1 + 0x2c);
  for (local_20 = local_24; local_20 != (Menu *)0x0;
      local_20 = *(Menu **)((int)&local_20->field5_0x6 + 2)) {
    if (*(uint *)(*(int *)local_20 + 4) == *local_1c) {
      local_20 = *(Menu **)((int)&local_20->field5_0x6 + 2);
      local_24 = (Menu *)lists_find_prev(local_24,local_20);
    }
  }
  *(Menu **)(*(int *)(param_1 + 0x54) * 4 + param_1 + 0x2c) = local_24;
  return;
}

/** @brief (inferred [inf]) contains the string "TACTIC> Way point cleared. (%s)\\n"
 *  @note DOS VA 0x7e409, 58 bytes. */
void tactics_tactic_way_point(void)

{
  if (DAT_00210d90 != 0) {
    mono_print("TACTIC> Way point cleared. (%s)\n",DAT_00210da4);
  }
  *(undefined1 *)(DAT_00210d9c + 0x1c4) = 0;
  return;
}

/** @brief (inferred [inf]) contains the string "TACTIC> Set idle page. (%s)\\n"
 *  @note DOS VA 0x7e443, 189 bytes. */
void tactics_tactic_set_idle(int param_1)

{
  int local_18;
  int local_14;
  
  local_18 = *(int *)(param_1 + 0xc);
  if (DAT_00210d90 != 0) {
    mono_print("TACTIC> Set idle page. (%s)\n",DAT_00210da4);
    mono_print("TACTIC> page        = %d\n",*(undefined4 *)(local_18 + 0xc));
    mono_print("TACTIC> offset      = %d\n",*(undefined4 *)(local_18 + 0x10));
  }
  if (*(int *)(local_18 + 0x10) == 0) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n","NULL idle page.\n","..\\space\\tactics.cpp",0x5c7) ;
  }
  local_18 = *(int *)(param_1 + 4) + *(int *)(local_18 + 0x10);
  *(undefined4 **)(param_1 + 0x6c) = lists_append(*(Menu **)(param_1 + 0x6c),local_18);
  *(int *)(param_1 + 0x10) = local_18;
  return;
}

/** @brief (inferred [inf]) contains the string "TACTIC> User Branch!\\n"
 *  @note DOS VA 0x7e500, 209 bytes. */
void tactics_tactic_user_branch(int param_1,int *param_2)

{
  if (DAT_00210d90 != 0) {
    mono_print("TACTIC> User Branch!\n");
    mono_print("TACTIC> type    = %d\n",*param_2);
    mono_print("TACTIC> len     = %d\n",param_2[3]);
    mono_print("TACTIC> offset  = %d\n",param_2[2]);
    mono_print("TACTIC> pagenum = %d\n",param_2[1]);
    mono_print("TACTIC> message = %s\n",param_2 + 4);
  }
  mono_print("branch: %s\n",param_2 + 4);
  if (*param_2 == 0x21) {
    tactics_tactic_return_address(param_1);
  }
  *(int *)(param_1 + 0xc) = *(int *)(param_1 + 4) + param_2[2];
  *(undefined4 *)(param_1 + 0x58) = 1;
  return;
}

/** @brief (inferred [inf]) contains the string "TACTIC> Queue pushed. (%s)\\n"
 *  @note DOS VA 0x7e5d1, 153 bytes. */
void tactics_tactic_queue_pushed(int param_1)

{
  if (DAT_00210d90 != 0) {
    mono_print("TACTIC> Queue pushed. (%s)\n",DAT_00210da4);
  }
  *(int *)(param_1 + 0x54) = *(int *)(param_1 + 0x54) + 1;
  if (8 < *(uint *)(param_1 + 0x54)) {
    mono_print("TACTIC> *ERROR* Event queue stack overflow attempted! (%s)\n",DAT_00210da4);
    *(undefined4 *)(param_1 + 0x54) = 9;
  }
  if (*(int *)(*(int *)(param_1 + 0x54) * 4 + param_1 + 0x2c) != 0) {
    lists_for_each(*(Menu **)(*(int *)(param_1 + 0x54) * 4 + param_1 + 0x2c),0);
  }
  *(undefined4 *)(*(int *)(param_1 + 0x54) * 4 + param_1 + 0x2c) = 0;
  return;
}

/** @brief (inferred [inf]) contains the string "TACTIC> Returning to idle address (%p) (%s)\\n"
 *  @note DOS VA 0x7e66a, 175 bytes. */
void tactics_tactic_returning_idle(int param_1)

{
  Menu *pMVar1;
  
  if (*(int *)(param_1 + 0x6c) != 0) {
    pMVar1 = (Menu *)**(undefined4 **)(param_1 + 0x6c);
    *(int **)(param_1 + 0x6c) = lists_find_prev(*(Menu **)(param_1 + 0x6c),pMVar1);
    *(Menu **)(param_1 + 0xc) = pMVar1;
    mono_print("TACTIC> Returning to address (%p) (%s)\n",*(undefined4 *)(param_1 + 0xc), DAT_00210da4);
  }
  else {
    if (*(int *)(param_1 + 0x10) != 0) {
      *(undefined4 *)(param_1 + 0xc) = *(undefined4 *)(param_1 + 0x10);
      mono_print("TACTIC> Returning to idle address (%p) (%s)\n",*(undefined4 *)(param_1 + 0xc), DAT_00210da4);
    }
    else {
      if (DAT_00210d90 != 0) {
        *(int *)(param_1 + 0xc) = *(int *)(param_1 + 4) + 0x6b;
      }
    }
  }
  return;
}

void tactics_tactic_queue_popped(int param_1)

{
  
  if (DAT_00210d90 != 0) {
    mono_print("TACTIC> Queue popped.\n");
  }
  if (9 < *(uint *)(param_1 + 0x54)) {
    mono_print("%s\n","Event queue.\n");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\tactics.cpp",0x63a);
    sttng_fatal_error(0,"Event queue.\n",config_error_exit_code());
  }
  if (*(int *)(*(int *)(param_1 + 0x54) * 4 + param_1 + 0x2c) != 0) {
    lists_for_each(*(Menu **)(*(int *)(param_1 + 0x54) * 4 + param_1 + 0x2c),0);
  }
  *(undefined4 *)(*(int *)(param_1 + 0x54) * 4 + param_1 + 0x2c) = 0;
  if (*(int *)(param_1 + 0x54) == 0) {
    mono_print("TACTIC> *ERROR* Event queue stack less than zero! (%s)\n",DAT_00210da4);
  }
  else {
    *(int *)(param_1 + 0x54) = *(int *)(param_1 + 0x54) + -1;
  }
  return;
}

/** @brief (inferred [inf]) contains the string "[dec] trivial body: mono_print("TACTIC> *ERROR* Unknown or unimplemented DO comm"
 *  @note DOS VA 0x7e7f0, 31 bytes. */
void tactics_mono_print_wrapper(void)

{
  mono_print("TACTIC> *ERROR* Unknown or unimplemented DO command!\n");
  return;
}

/** @brief (inferred [inf]) contains the string "TACTIC> Set Bearing\\n"
 *  @note DOS VA 0x7e80f, 40 bytes. */
void tactics_tactic_set_bearing(void)

{
  if (DAT_00210d90 != 0) {
    mono_print("TACTIC> Set Bearing\n");
  }
  return;
}

/** @brief (inferred [inf]) contains the string "TACTIC> Oppose\\n"
 *  @note DOS VA 0x7e837, 40 bytes. */
void tactics_tactic_oppose(undefined4 param_1)

{
  if (DAT_00210d90 != 0) {
    mono_print("TACTIC> Oppose\n");
  }
  return;
}

/** @brief (inferred [inf]) contains the string "TACTIC> Set Speed\\n"
 *  @note DOS VA 0x7e85f, 420 bytes. */
void tactics_tactic_set_speed(int *param_1)

{
  uint local_1c;
  int local_18;
  int iVar1;
  
  if (DAT_00210d90 != 0) {
    mono_print("TACTIC> Set Speed\n");
    mono_print("TACTIC> speed %s %d\n","*error*" + param_1[2] * 0x18,*param_1);
  }
  iVar1 = param_1[1];
  if (param_1[1] > 0) {
    local_1c = param_1[1];
  }
  else {
    local_1c = -param_1[1];
  }
  if (local_1c < 0x18) {
    if (local_1c == 0) {
      local_18 = *param_1;
      goto LAB_0007e94d;
    }
LAB_0007e919:
    mono_print("TACTIC> *ERROR* Unknown subject of speed verb\n");
  }
  else {
    if (0x18 < local_1c) {
      if (local_1c < 0x1a) {
        local_18 = (int)ROUND(__CHP(g_x87_lost));
        goto LAB_0007e94d;
      }
      if (local_1c != 0x1a) goto LAB_0007e919;
    }
    local_18 = (int)ROUND(__CHP(g_x87_lost));
  }
LAB_0007e94d:
  if (iVar1 < 0) {
    local_18 = -local_18;
  }
  switch(param_1[2]) {
  case 10:
    *(float *)(DAT_00210d9c + 400) = (float)local_18;
    break;
  case 0xb:
    *(float *)(DAT_00210d9c + 400) = (float)local_18 + *(float *)(DAT_00210d9c + 400);
    break;
  case 0xc:
    *(float *)(DAT_00210d9c + 400) -= (float)local_18;
    break;
  case 0xd:
    *(float *)(DAT_00210d9c + 400) = (float)local_18 * *(float *)(DAT_00210d9c + 400);
    break;
  case 0xe:
    *(float *)(DAT_00210d9c + 400) = *(float *)(DAT_00210d9c + 400) / (float)local_18;
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown operation for speed\n");
  }
  return;
}

/** @brief (inferred [inf]) contains the string "TACTIC> Set Position\\n"
 *  @note DOS VA 0x7ea1b, 571 bytes. */
void tactics_tactic_set_position(uint *param_1)

{
  float *pfVar4;
  int local_34;
  int local_30;
  uint local_2c;
  uint local_28;
  int local_24;
  float *local_20;
  float *local_1c;
  float local_18;
  uint local_14;
  
  local_20 = (float *)0x0;
  local_1c = (float *)0x0;
  local_18 = 0.0;
  if (DAT_00210d90 != 0) {
    mono_print("TACTIC> Set Position\n");
    mono_print("TACTIC> operation = %d\n");
    mono_print("TACTIC> axis = %d\n");
    mono_print("TACTIC> val  = %d\n",(double)(float)param_1[2]);
  }
  local_24 = DAT_00210d9c;
  pfVar4 = (float *)(DAT_00210d9c + 300);
  local_14 = param_1[1];
  if ((int)param_1[1] >= 1) {
    local_28 = param_1[1];
  }
  else {
    local_28 = -param_1[1];
  }
  if (local_28 >= 0x18) {
    if (0x18 < local_28) {
      if (local_28 < 0x1a) {
        local_20 = (float *)(DAT_00210d9c + 300);
        goto LAB_0007eb4c;
      }
      if (local_28 != 0x1a) goto LAB_0007eb12;
    }
    local_20 = (float *)(DAT_00210da0 + 300);
  }
  else {
    if (local_28 == 0) {
      local_18 = (float)param_1[2];
      goto LAB_0007eb4c;
    }
LAB_0007eb12:
    mono_print("TACTIC> *ERROR* Unknown subject of position (%d)\n");
  }
LAB_0007eb4c:
  local_2c = *param_1;
  if (local_2c < 2) {
    if (local_2c == 1) {
      if (local_18 == 0.0) {
        local_18 = *local_20;
      }
      local_1c = pfVar4;
    }
  }
  else if (local_2c < 3) {
    if (local_18 == 0.0) {
      local_18 = local_20[1];
    }
    local_1c = (float *)(local_24 + 0x130);
  }
  else if (local_2c == 3) {
    if (local_18 == 0.0) {
      local_18 = local_20[2];
    }
    local_1c = (float *)(local_24 + 0x134);
  }
  if ((int)local_14 < 0) {
    local_18 = -local_18;
  }
  switch(param_1[3]) {
  case 10:
    *local_1c = local_18;
    break;
  case 0xb:
    *local_1c = *local_1c + local_18;
    break;
  case 0xc:
    *local_1c = *local_1c - local_18;
    break;
  case 0xd:
    *local_1c = *local_1c * local_18;
    break;
  case 0xe:
    *local_1c = *local_1c / local_18;
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown operation for speed\n");
  }
  return;
}

/** @brief (inferred [inf]) contains the string "TACTIC> Set Way\\n"
 *  @note DOS VA 0x7ec6f, 672 bytes. */
void tactics_tactic_set_way(uint *param_1)

{
  float *pfVar5;
  int local_38;
  int local_34;
  int local_30;
  uint local_2c;
  uint local_28;
  int local_24;
  float *local_20;
  float *local_1c;
  float local_18;
  uint local_14;
  
  local_20 = (float *)0x0;
  local_1c = (float *)0x0;
  local_18 = 0.0;
  if (DAT_00210d90 != 0) {
    mono_print("TACTIC> Set Way\n");
    mono_print("TACTIC> operation = %d\n");
    mono_print("TACTIC> axis = %d\n");
    mono_print("TACTIC> val  = %d\n",(double)(float)param_1[2]);
  }
  *(undefined1 *)(DAT_00210d9c + 0x1c4) = 1;
  local_24 = DAT_00210d9c;
  pfVar5 = (float *)(DAT_00210d9c + 0x1b8);
  local_14 = param_1[1];
  if ((int)param_1[1] >= 1) {
    local_28 = param_1[1];
  }
  else {
    local_28 = -param_1[1];
  }
  if (local_28 >= 0x18) {
    if (0x18 < local_28) {
      if (local_28 < 0x1a) {
        local_20 = (float *)(DAT_00210d9c + 300);
        goto LAB_0007edd6;
      }
      if (local_28 != 0x1a) goto LAB_0007ed98;
    }
    local_20 = (float *)(DAT_00210da0 + 300);
    if (!!(texture_8ac6f(DAT_00210da0))) {
      *(undefined1 *)(DAT_00210d9c + 0x1c4) = 0;
      return;
    }
  }
  else {
    if (local_28 == 0) {
      local_18 = (float)param_1[2];
      goto LAB_0007edd6;
    }
LAB_0007ed98:
    mono_print("TACTIC> *ERROR* Unknown subject of way point (%d)\n");
  }
LAB_0007edd6:
  local_2c = *param_1;
  if (local_2c < 2) {
    if (local_2c == 1) {
      if (local_18 == 0.0) {
        local_18 = *local_20;
      }
      local_1c = pfVar5;
    }
  }
  else if (local_2c < 3) {
    if (local_18 == 0.0) {
      local_18 = local_20[1];
    }
    local_1c = (float *)(local_24 + 0x1bc);
  }
  else if (local_2c == 3) {
    if (local_18 == 0.0) {
      local_18 = local_20[2];
    }
    local_1c = (float *)(local_24 + 0x1c0);
  }
  if ((int)local_14 < 0) {
    local_18 = -local_18;
  }
  switch(param_1[3]) {
  case 10:
    *local_1c = local_18;
    break;
  case 0xb:
    *local_1c = *local_1c + local_18;
    break;
  case 0xc:
    *local_1c = *local_1c - local_18;
    break;
  case 0xd:
    *local_1c = *local_1c * local_18;
    break;
  case 0xe:
    *local_1c = *local_1c / local_18;
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown operation for speed\n");
  }
  if (!(tactics_7ef26(pfVar5))) {
    camera_try_increasing_camera(DAT_00210d9c,4,*(uint *)(DAT_00210d9c + 200) | 0x2000);
  }
  return;
}

undefined1 tactics_7ef26(float *param_1)

{
  float local_24;
  int local_20;
  float local_1c;
  uint local_18;
  uint local_14;
  
  if (param_1 != (float *)0x0) {
    local_14 = *(uint *)g_Combat_211380;
    for (local_18 = 0; local_18 < local_14; local_18++) {
      local_1c = *(float *)(*(int *)(&g_Combat_211380->field_0x10 + local_18 * 4) + 0x2c) * (*(float *)&DAT_000fa5d8);
      local_24 = runtime_b81ec((float *)(*(int *)(&g_Combat_211380->field_0x10 + local_18 * 4) + 300), param_1);
      if (local_24 < local_1c) {
        return 1;
      }
    }
  }
  return 0;
}

/** @brief (inferred [inf]) contains the string "TACTIC> Set Orientation\\n"
 *  @note DOS VA 0x7efc6, 715 bytes. */
void tactics_tactic_set_orientation(undefined4 *param_1)

{
  float *pfVar4;
  int local_48;
  int local_44;
  int local_40;
  int local_3c;
  int local_38;
  int local_34;
  uint local_30;
  int local_2c;
  float *local_28;
  int local_24;
  int *local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  local_2c = 0;
  local_28 = (float *)0x0;
  local_24 = 0;
  local_20 = (int *)0x0;
  local_1c = 0;
  local_18 = 0;
  local_14 = 0;
  if (DAT_00210d90 != 0) {
    mono_print("TACTIC> Set Orientation\n");
    mono_print("TACTIC> operation = %d\n",*param_1);
    mono_print("TACTIC> type      = %d\n",param_1[2]);
    mono_print("TACTIC> axis      = %d\n",param_1[1]);
    mono_print("TACTIC> val       = %d\n",param_1[3]);
  }
  pfVar4 = (float *)(DAT_00210d9c + 0x160);
  if ((int)param_1[2] > 0) {
    local_30 = param_1[2];
  }
  else {
    local_30 = -param_1[2];
  }
  if (local_30 >= 0x18) {
    if (0x18 < local_30) {
      if (local_30 < 0x1a) {
        local_20 = (int *)(DAT_00210d9c + 0x150);
        goto LAB_0007f10a;
      }
      if (local_30 != 0x1a) goto LAB_0007f0d6;
    }
    local_20 = (int *)(DAT_00210da0 + 0x150);
  }
  else {
    if (local_30 != 0) {
LAB_0007f0d6:
      mono_print("TACTIC> *ERROR* Unknown subject of orientation\n");
    }
    else {
      local_18 = param_1[3];
    }
  }
LAB_0007f10a:
  if (param_1[1] < 0xc) {
    if (param_1[1] == 0xb) {
      if (local_18 == 0) {
        local_18 = *local_20;
      }
      local_1c = (int)ROUND(__CHP(g_x87_lost));
      local_28 = pfVar4;
      goto LAB_0007f1be;
    }
  }
  else {
    if (param_1[1] < 0xd) {
      if (local_18 == 0) {
        local_18 = local_20[1];
      }
      local_1c = (int)ROUND(__CHP(g_x87_lost));
      local_28 = (float *)(DAT_00210d9c + 0x164);
      goto LAB_0007f1be;
    }
    if (param_1[1] == 0xd) {
      if (local_18 == 0) {
        local_18 = local_20[2];
      }
      local_1c = (int)ROUND(__CHP(g_x87_lost));
      local_28 = (float *)(DAT_00210d9c + 0x168);
      goto LAB_0007f1be;
    }
  }
  mono_print("TACTIC> *ERROR* Unknown axis of orientation\n");
LAB_0007f1be:
  if (param_1[2] < 0) {
    local_18 = -local_18;
  }
  switch(*param_1) {
  case 10:
    local_1c = local_18;
    break;
  case 0xb:
    local_1c = local_1c + local_18;
    break;
  case 0xc:
    local_1c = local_1c - local_18;
    break;
  case 0xd:
    local_1c = local_1c * local_18;
    break;
  case 0xe:
    local_1c = local_1c / local_18;
    break;
  case 0xf:
    local_1c = local_1c >> ((byte)local_18 & 0x1f);
    break;
  case 0x10:
    local_1c = local_1c << ((byte)local_18 & 0x1f);
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown operation for orientation\n");
  }
  if (local_1c > -0x64) {
    local_44 = local_1c;
  }
  else {
    local_44 = -100;
  }
  if (local_44 < 100) {
    local_48 = local_44;
  }
  else {
    local_48 = 100;
  }
  *local_28 = (float)local_48;
  return;
}

#ifndef HAVE_BLK_f8
#define HAVE_BLK_f8 1
struct BLK_f8 { unsigned long d[62]; };
#endif
/** @brief (inferred [inf]) contains the string "TACTIC> Set System\\n"
 *  @note DOS VA 0x7f2b1, 523 bytes. */
void tactics_tactic_set_system(int *param_1)

{
  int iVar1;
  undefined4 *puVar2;
  undefined4 *puVar3;
  undefined4 auStack_218 [59];
  undefined4 uStack_12c;
  undefined4 local_114 [62];
  int local_1c;
  int *local_18;
  int local_14;
  
  if (DAT_00210d90 != 0) {
    mono_print("TACTIC> Set System\n");
    uStack_12c = 0x7f2e8;
    mono_print("TACTIC> id       = %d\n");
    *(BLK_f8 *)(local_114) = *(BLK_f8 *)((undefined4 *)(param_1[1] * 0xf8 + local_14));
    *(BLK_f8 *)(auStack_218) = *(BLK_f8 *)(local_114);
    mono_print("TACTIC> type     = %s\n");
    uStack_12c = 0x7f345;
    mono_print("TACTIC> relation = %s\n");
    uStack_12c = 0x7f359;
    mono_print("TACTIC> val      = %d\n");
  }
  local_14 = *(int *)(DAT_00210d9c + 0x564);
  if (local_14 == 0) {
    mono_print("TACTIC> *ERROR* System not assigned to self entity.\n");
  }
  else {
    local_1c = *(int *)(local_14 + 0x20);
    if ((*(int *)(local_14 + 0x24) < *param_1) || (*param_1 < 0)) {
      mono_print("TACTIC> *ERROR* System id exceeds number of units.\n");
    }
    else {
      if (param_1[1] == 0) {
        local_18 = (int *)(*param_1 * 0x9c + local_1c + 0x60);
      }
      else if (param_1[1] == 1) {
        local_18 = (int *)(*param_1 * 0x9c + local_1c + 0x34);
      }
      else {
        mono_print("TACTIC> *ERROR* Unknown system type.\n");
      }
      switch(param_1[3]) {
      case 10:
        *local_18 = param_1[2];
        break;
      case 0xb:
        *local_18 = *local_18 + param_1[2];
        break;
      case 0xc:
        *local_18 = *local_18 - param_1[2];
        break;
      case 0xd:
        *local_18 = *local_18 * param_1[2];
        break;
      case 0xe:
        *local_18 = (int)((int)(*local_18) / param_1[2]);
        break;
      default:
        mono_print("TACTIC> *ERROR* Unknown operation for system\n");
      }
    }
  }
  return;
}

/** @brief (inferred [inf]) contains the string "[dec] trivial body: mono_print("TACTIC> %s \\n",param_1 + 4)"
 *  @note DOS VA 0x7f4d3, 38 bytes. */
void tactics_mono_print_wrapper_7f4d3(int param_1)

{
  mono_print("TACTIC> %s \n",param_1 + 4);
  return;
}

/** @brief (inferred [inf]) contains the string "TACTIC> MESSAGE \\"%s\\"\\n"
 *  @note DOS VA 0x7f4f9, 70 bytes. */
void tactics_tactic_message(int param_1)

{
  if (DAT_00210d90 != 0) {
    mono_print("TACTIC> MESSAGE \"%s\"\n",param_1 + 4);
  }
  scanner_92bc8(*(undefined4 *)(DAT_00210d9c + 0x1c),param_1 + 4);
  return;
}

/** @brief (inferred [inf]) contains the string "TACTIC> ACQUIRE %d\\n"
 *  @note DOS VA 0x7f53f, 148 bytes. */
void tactics_tactic_acquire(int *param_1)

{
  int iVar1;
  uint local_14;
  
  if (DAT_00210d90 != 0) {
    mono_print("TACTIC> ACQUIRE %d\n",*param_1);
  }
  local_14 = 0;
  while( true ) {
    if (*(uint *)g_Combat_211380 <= local_14) {
      return;
    }
    iVar1 = *(int *)(&g_Combat_211380->field_0x10 + local_14 * 4);
    if ((*(int *)(iVar1 + 0x15) >> 0x18 == *param_1) && (iVar1 != *(int *)(DAT_00210d9c + 0x548))) break;
    local_14 = local_14 + 1;
  }
  *(int *)(DAT_00210d9c + 0x548) = iVar1;
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x7f5d3, 88 bytes. */
void tactics_7f5d3(int *param_1)

{
  if (*param_1 != 0) {
    fx_7c554(DAT_00210d9c);
  }
  else {
    fx_7c5af(DAT_00210d9c);
  }
  camera_try_increasing_camera(DAT_00210d9c,5,*(uint *)(DAT_00210d9c + 200) | 0x10000);
  return;
}

/** @brief (inferred [inf]) contains the string "TACTIC> Set Story\\n"
 *  @note DOS VA 0x7f62b, 40 bytes. */
void tactics_tactic_set_story(void)

{
  if (DAT_00210d90 != 0) {
    mono_print("TACTIC> Set Story\n");
  }
  return;
}

/** @brief (inferred [inf]) contains the string "TACTIC> FIRE!\\n"
 *  @note DOS VA 0x7f653, 185 bytes. */
void tactics_tactic_fire(uint *param_1)

{
  int local_18;
  uint local_14;
  
  if (DAT_00210d90 != 0) {
    mono_print("TACTIC> FIRE!\n");
    mono_print("TACTIC> weapon   = %d\n",*param_1);
  }
  if (((*(int *)(DAT_00210d9c + 0x15) >> 0x18 != 2) || ((*(unsigned *)(DAT_00210da0 + 0x2b) & 8) == 0))) {
    local_14 = *param_1;
    if ((0xf < local_14)) {
      if (local_14 < 0x11) {
        weapons_engaging_auto_defenses(DAT_00210d9c);
      }
      else if (local_14 == 0x11) {
        weapons_target_cloaked_no(DAT_00210d9c,0,0);
      }
      }
  }
  return;
}

void tactics_bad_tactic_branch(int param_1)

{
  int *piVar2;
  uint local_18;
  int local_14;
  
  local_14 = *(int *)(param_1 + 0xc);
  piVar2 = (int *)(local_14 + 0xc);
  if (DAT_00210d90 != 0) {
    mono_print("TACTIC> Switch!\n");
    mono_print("TACTIC> type        = %d\n",*piVar2);
    mono_print("TACTIC> index       = %d\n",*(undefined4 *)(local_14 + 0x10));
    mono_print("TACTIC> total       = %d\n",*(undefined4 *)(local_14 + 0x18));
    for (local_18 = 0; (int)local_18 < *(int *)(local_14 + 0x18); local_18++) {
      mono_print("TACTIC> offset[%2d]  = %ld\n",local_18,piVar2[local_18 + 4]);
      mono_print("TACTIC> pagenum[%2d] = %d\n",local_18,piVar2[local_18 + 0xe]);
    }
  }
  local_18 = 0;
  if (*piVar2 == 0x1e) {
    local_18 = g_difficulty;
  }
  if (*piVar2 == 0x16) {
    local_18 = util_random_below(*(int *)(local_14 + 0x18) + -1);
  }
  if (((int)local_18 < 0) || (*(int *)(local_14 + 0x18) <= (int)local_18)) {
    mono_print("%s\n","Bad tactic branch address.");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\tactics.cpp",0x905);
    sttng_fatal_error(0,"Bad tactic branch address.",config_error_exit_code());
  }
  if (*(int *)(local_14 + 0x14) == 0x21) {
    tactics_tactic_return_address(param_1);
  }
  *(int *)(param_1 + 0xc) = *(int *)(param_1 + 4) + piVar2[local_18 + 4];
  return;
}

/** @brief (inferred [inf]) contains the string "[dec] trivial body: DAT_00210d90 = *param_1"
 *  @note DOS VA 0x7f88c, 27 bytes. */
void tactics_set_dat_210d90(undefined4 *param_1)

{
  DAT_00210d90 = *param_1;
  return;
}

/** @brief (inferred [inf]) contains the string "TACTIC> Button\\n"
 *  @note DOS VA 0x7f8a7, 216 bytes. */
void tactics_tactic_button(int param_1)

{
  int local_18;
  int local_14;
  
  local_14 = *(int *)(param_1 + 0xc);
  if (DAT_00210d9c != *(int *)&g_Combat_211380->field_0xc) {
    *(int *)(param_1 + 0xc) = local_14 + *(int *)(local_14 + 8) + 0xc;
  }
  else {
    local_18 = *(int *)(param_1 + 0xc);
    if (DAT_00210d90 != 0) {
      mono_print("TACTIC> Button\n");
      mono_print("TACTIC> label   = %s\n",local_18 + 0x1c);
      mono_print("TACTIC> offset  = %d\n",*(undefined4 *)(local_18 + 0x14));
      mono_print("TACTIC> pagenum = %d\n",*(undefined4 *)(local_18 + 0x10));
    }
    if (*(int *)(local_18 + 0x18) != 0) {
      menu_96eea(local_18 + 0xc);
    }
    else {
      menu_96f8d(local_18 + 0xc);
    }
    *(int *)(param_1 + 0xc) = local_14 + *(int *)(local_14 + 8) + 0xc;
  }
  return;
}

/** @brief (inferred [inf]) contains the string "TACTIC> Menu\\n"
 *  @note DOS VA 0x7f97f, 118 bytes. */
void tactics_tactic_menu(int param_1)

{
  if (DAT_00210d90 != 0) {
    mono_print("TACTIC> Menu\n");
    mono_print("TACTIC> label   = %s\n",param_1 + 0x10);
    mono_print("TACTIC> id      = %d\n",*(undefined4 *)(param_1 + 4));
  }
  if (*(int *)(param_1 + 0xc) != 0) {
    menu_9705a(param_1);
  }
  else {
    menu_970d5(*(undefined4 *)(param_1 + 4));
  }
  return;
}

void tactics_tactic_engage(int *param_1)

{
  if (DAT_00210d90 != 0) {
    mono_print("TACTIC> Engage ");
    switch(*param_1) {
    case 0:
      mono_print("OFF\n");
      break;
    case 1:
      mono_print("ON\n");
      break;
    case 2:
      mono_print("LOCK\n");
      break;
    case 3:
      mono_print("UNLOCK\n");
    }
  }
  if (*param_1 == 2) {
    DAT_00210d94 = '\x01';
  }
  if (*param_1 == 3) {
    if (!!(DAT_00210d94)) {
      DAT_00210d95 = 1;
    }
    DAT_00210d94 = '\0';
  }
  exit_error_unknown_engage(*param_1);
  return;
}

void tactics_tactic_branch(int param_1)

{
  int iVar1;
  
  iVar1 = *(int *)(param_1 + 0xc);
  if (DAT_00210d90 != 0) {
    mono_print("TACTIC> Branch!\n");
    mono_print("TACTIC> type    = %d\n",*(undefined4 *)(iVar1 + 0xc));
    mono_print("TACTIC> offset  = %d\n",*(undefined4 *)(iVar1 + 0x10));
    mono_print("TACTIC> pagenum = %d\n",*(undefined4 *)(iVar1 + 0x14));
  }
  if (*(int *)(iVar1 + 0x14) == -2) {
    if (*(int *)(param_1 + 0x10) != 0) {
      *(undefined4 *)(param_1 + 0xc) = *(undefined4 *)(param_1 + 0x10);
    }
    else {
      mono_print("ERROR: No idle page defined. (%s)",DAT_00210da4);
    }
  }
  else {
    *(int *)(param_1 + 0xc) = *(int *)(param_1 + 4) + *(int *)(iVar1 + 0x10);
  }
  return;
}

/** @brief (inferred [inf]) contains the string "TACTIC> Subroutine!\\n"
 *  @note DOS VA 0x7fb86, 163 bytes. */
void tactics_tactic_subroutine(int param_1)

{
  int iVar1;
  
  tactics_tactic_return_address(param_1);
  iVar1 = *(int *)(param_1 + 0xc);
  if (DAT_00210d90 != 0) {
    mono_print("TACTIC> Subroutine!\n");
    mono_print("TACTIC> type    = %d\n",*(undefined4 *)(iVar1 + 0xc));
    mono_print("TACTIC> offset  = %d\n",*(undefined4 *)(iVar1 + 0x10));
    mono_print("TACTIC> pagenum = %d\n",*(undefined4 *)(iVar1 + 0x14));
    mono_print("TACTIC> retval  = %d\n",*(undefined4 *)(iVar1 + 0x18));
  }
  *(int *)(param_1 + 0xc) = *(int *)(param_1 + 4) + *(int *)(iVar1 + 0x10);
  return;
}

/** @brief (inferred [inf]) contains the string "TACTIC> When Fired Upon\\n"
 *  @note DOS VA 0x7fc29, 88 bytes. */
bool tactics_tactic_when_fired(void)

{
  if (DAT_00210d90 != 0) {
    mono_print("TACTIC> When Fired Upon\n");
  }
  return (*(unsigned *)(DAT_00210d9c + 0x28) & 1) != 0;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x7fc81, 40 bytes. */
uint tactics_7fc81(void)

{
  uint uVar1;
  
  mono_print("TACTIC> *ERROR* Unknown or unimplemented WHEN command!\n");
  return uVar1 & 0xffffff00;
}

/** @brief (inferred [inf]) contains the string "TACTIC> When Story\\n"
 *  @note DOS VA 0x7fca9, 49 bytes. */
uint tactics_tactic_when_story(void)

{
  uint in_EAX;
  
  if (DAT_00210d90 != 0) {
    mono_print("TACTIC> When Story\n");
  }
  return in_EAX & 0xffffff00;
}

#ifndef HAVE_BLK_f8
#define HAVE_BLK_f8 1
struct BLK_f8 { unsigned long d[62]; };
#endif
/** @brief (inferred [inf]) contains the string "TACTIC> When System\\n"
 *  @note DOS VA 0x7fcda, 679 bytes. */
undefined4 tactics_tactic_when_system(int *param_1)

{
  uint extraout_var;
  uint uVar1;
  int iVar2;
  undefined4 *puVar3;
  undefined4 *puVar4;
  undefined4 auStack_234 [59];
  undefined4 uStack_148;
  undefined4 local_118 [62];
  int local_20;
  int local_1c;
  int *local_18;
  bool local_14;
  
  if (DAT_00210d90 != 0) {
    mono_print("TACTIC> When System\n");
    uStack_148 = 0x7fd11;
    mono_print("TACTIC> id       = %d\n");
    *(BLK_f8 *)(local_118) = *(BLK_f8 *)((undefined4 *)(param_1[1] * 0xf8 + local_20));
    *(BLK_f8 *)(auStack_234) = *(BLK_f8 *)(local_118);
    mono_print("TACTIC> type     = %s\n");
    uStack_148 = 0x7fd6e;
    mono_print("TACTIC> relation = %s\n");
    uStack_148 = 0x7fd82;
    mono_print("TACTIC> val      = %d\n");
  }
  if (*(int *)(DAT_00210d9c + 0x564) == 0) {
    mono_print("TACTIC> *ERROR* System not assigned to self entity.\n");
  }
  local_20 = *(int *)(DAT_00210d9c + 0x564);
  local_1c = *(int *)(local_20 + 0x20);
  if (*(int *)(local_20 + 0x24) < *param_1) {
    mono_print("TACTIC> *ERROR* System id exceeds number of units.\n");
  }
  if (param_1[1] == 0) {
    local_18 = (int *)(*param_1 * 0x9c + local_1c + 0x60);
  }
  else if (param_1[1] == 1) {
    local_18 = (int *)(*param_1 * 0x9c + local_1c + 0x34);
  }
  else {
    mono_print("TACTIC> *ERROR* Unknown system type.\n");
  }
  uVar1 = (uint)((uint)param_1 >> 8);
  switch(param_1[3]) {
  case 1:
    local_14 = param_1[2] < *local_18;
    break;
  case 2:
    local_14 = param_1[2] <= *local_18;
    break;
  case 3:
    local_14 = *local_18 == param_1[2];
    break;
  case 4:
    local_14 = *local_18 < param_1[2];
    break;
  case 5:
    local_14 = *local_18 <= param_1[2];
    break;
  case 6:
    local_14 = *local_18 != param_1[2];
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown operation for system\n");
    local_14 = false;
    uVar1 = extraout_var;
  }
  return CONCAT31(uVar1,local_14);
}
