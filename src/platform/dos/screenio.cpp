/** @file screenio.cpp */

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"

/** @brief (inferred [inf]) contains the string "DEBUG: Tristate"
 *  @note Mac TrekGame.ppc: 0x19215c.
 *  @note DOS VA 0x29621, 365 bytes. */

void screenio_debug_tristate(int param_1,uint param_2,uint param_3,int *param_4)

{
  uint local_18;
  int local_14;
  
  for (local_18 = param_2; local_18 <= param_3; local_18++) {
    *(undefined4 *)((*(int *)(DAT_001896a4 + 0x94) + local_18 * 0x40) + 0x3c) = 0;
    *(undefined4 *)(*(int *)(param_1 + 4) + *param_4 * 0x54 + 0x1c) = 8;
    *(int *)(*(int *)(param_1 + 4) + *param_4 * 0x54 + 0x20) = (*(int *)(DAT_001896a4 + 0x94) + local_18 * 0x40);
    *(undefined4 *)(*(int *)(param_1 + 4) + *param_4 * 0x54 + 4) =
         *(undefined4 *)(local_18 * 0x40 + *(int *)(DAT_001896a4 + 0x94) + 0x18);
    *(undefined4 *)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 8) =
         *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + local_18 * 0x40 + 0x1c);
    *(undefined4 *)(*(int *)(param_1 + 4) + *param_4 * 0x54 + 0xc) =
         *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + local_18 * 0x40 + 0x20);
    *(undefined4 *)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 0x10) =
         *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + local_18 * 0x40 + 0x24);
    *(char **)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 0x30) = "DEBUG: Tristate";
    *(undefined4 *)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 0x38) = 0;
    *(undefined1 *)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 0x48) = 1;
    *(code **)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 0x4c) = (code *)(awayteam_314cc);
    *param_4 = *param_4 + 1;
  }
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x2978e, 334 bytes. */
void screenio_2978e(int param_1,int param_2,int *param_3)

{
  
  *(undefined4 *)((*(int *)(DAT_001896a4 + 0x94) + param_2 * 0x40) + 0x3c) = 0;
  *(undefined4 *)(*(int *)(param_1 + 4) + *param_3 * 0x54 + 0x1c) = 8;
  *(int *)(*(int *)(param_1 + 4) + *param_3 * 0x54 + 0x20) = (*(int *)(DAT_001896a4 + 0x94) + param_2 * 0x40);
  *(undefined4 *)(*(int *)(param_1 + 4) + *param_3 * 0x54 + 4) =
       *(undefined4 *)(param_2 * 0x40 + *(int *)(DAT_001896a4 + 0x94) + 0x18);
  *(undefined4 *)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 8) =
       *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + param_2 * 0x40 + 0x1c);
  *(undefined4 *)(*(int *)(param_1 + 4) + *param_3 * 0x54 + 0xc) =
       *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + param_2 * 0x40 + 0x20);
  *(undefined4 *)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 0x10) =
       *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + param_2 * 0x40 + 0x24);
  *(char **)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 0x30) = "DEBUG: Tristate";
  *(undefined4 *)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 0x38) = 0;
  *(undefined1 *)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 0x48) = 1;
  *(code **)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 0x4c) = (code *)(awayteam_314cc);
  *param_3 = *param_3 + 1;
  return;
}

/** @brief (inferred [inf]) contains the string "Other screen selection"
 *  @note Mac TrekGame.ppc: 0x1922d0.
 *  @note DOS VA 0x298dc, 338 bytes. */

void screenio_other_screen_selection(int param_1,uint param_2,uint param_3,int *param_4)

{
  uint local_18;
  undefined1 *local_14;
  
  for (local_18 = param_2; local_18 <= param_3; local_18++) {
    local_14 = (undefined1 *)(*(int *)(DAT_001896a4 + 0x7c) + local_18 * 0x40);
    *local_14 = 0;
    *(undefined4 *)(*(int *)(param_1 + 4) + *param_4 * 0x54 + 0x1c) = 5;
    *(undefined1 **)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 0x20) = local_14;
    *(undefined4 *)(*(int *)(param_1 + 4) + *param_4 * 0x54 + 0x24) =
         *(undefined4 *)(*(int *)(DAT_001896a4 + 0xa4) + 0xc);
    *(undefined4 *)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 4) =
         *(undefined4 *)(*(int *)(DAT_001896a4 + 0x7c) + local_18 * 0x40 + 0x28);
    *(undefined4 *)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 8) =
         *(undefined4 *)(*(int *)(DAT_001896a4 + 0x7c) + local_18 * 0x40 + 0x2c);
    *(undefined4 *)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 0xc) =
         *(undefined4 *)(*(int *)(DAT_001896a4 + 0x7c) + local_18 * 0x40 + 0x30);
    *(undefined4 *)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 0x10) =
         *(undefined4 *)(local_18 * 0x40 + *(int *)(DAT_001896a4 + 0x7c) + 0x34);
    *(char **)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 0x30) = "Other screen selection";
    *(undefined4 *)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 0x38) = 0;
    *param_4 = *param_4 + 1;
  }
  return;
}

/** @brief (inferred [inf]) contains the string "DEBUG: Hilight"
 *  @note Mac TrekGame.ppc: 0x19244c.
 *  @note DOS VA 0x29a2e, 322 bytes. */

void screenio_debug_hilight(int param_1,uint param_2,uint param_3,int *param_4)

{
  uint local_18;
  undefined1 *local_14;
  
  for (local_18 = param_2; local_18 <= param_3; local_18++) {
    local_14 = (undefined1 *)(local_18 * 0x1c + *(int *)(DAT_001896a4 + 0x9c));
    *local_14 = 0;
    *(undefined4 *)(local_14 + 0x18) = 0;
    *(undefined4 *)(*(int *)(param_1 + 4) + *param_4 * 0x54 + 0x1c) = 10;
    *(undefined1 **)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 0x20) = local_14;
    *(undefined4 *)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 4) =
         *(undefined4 *)(*(int *)(DAT_001896a4 + 0x9c) + local_18 * 0x1c + 4);
    *(undefined4 *)(*(int *)(param_1 + 4) + *param_4 * 0x54 + 8) =
         *(undefined4 *)(local_18 * 0x1c + *(int *)(DAT_001896a4 + 0x9c) + 8);
    *(undefined4 *)(*(int *)(param_1 + 4) + *param_4 * 0x54 + 0xc) =
         *(undefined4 *)(*(int *)(DAT_001896a4 + 0x9c) + local_18 * 0x1c + 0xc);
    *(undefined4 *)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 0x10) =
         *(undefined4 *)(*(int *)(DAT_001896a4 + 0x9c) + local_18 * 0x1c + 0x10);
    *(char **)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 0x30) = "DEBUG: Hilight";
    *(code **)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 0x38) = (code *)(util_289de);
    *param_4 = *param_4 + 1;
  }
  return;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x192598.
 *  @note DOS VA 0x29b70, 366 bytes. */

void screenio_29b70(int param_1,uint param_2,uint param_3,int *param_4)

{
  uint local_18;
  int local_14;
  
  for (local_18 = param_2; local_18 <= param_3; local_18 = local_18 + 1) {
    local_14 = *(int *)(DAT_001896a4 + 0x8c) + local_18 * 0x40;
    *(undefined1 *)(local_14 + 1) = 0;
    *(undefined4 *)(local_14 + 4) = 0;
    *(undefined4 *)(*(int *)(param_1 + 4) + *param_4 * 0x54 + 0x1c) = 1;
    *(int *)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 0x20) = local_14;
    *(undefined4 *)(*(int *)(param_1 + 4) + *param_4 * 0x54 + 0x24) =
         *(undefined4 *)(*(int *)(DAT_001896a4 + 0xa4) + 4);
    *(undefined4 *)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 4) =
         *(undefined4 *)(*(int *)(DAT_001896a4 + 0x8c) + local_18 * 0x40 + 0x20);
    *(undefined4 *)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 8) =
         *(undefined4 *)(*(int *)(DAT_001896a4 + 0x8c) + local_18 * 0x40 + 0x24);
    *(undefined4 *)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 0xc) =
         *(undefined4 *)(*(int *)(DAT_001896a4 + 0x8c) + local_18 * 0x40 + 0x28);
    *(undefined4 *)(*(int *)(param_1 + 4) + *param_4 * 0x54 + 0x10) =
         *(undefined4 *)(local_18 * 0x40 + *(int *)(DAT_001896a4 + 0x8c) + 0x2c);
    *(char **)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 0x30) = "DEBUG: Button";
    *(code **)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 0x38) = (code *)(util_28d24);
    *param_4 = *param_4 + 1;
  }
  return;
}

/** @brief (inferred [inf]) contains the string "DEBUG: TxtButton"
 *  @note DOS VA 0x29cde, 396 bytes. */

void screenio_debug_txtbutton(int param_1,uint param_2,uint param_3,int *param_4)

{
  uint local_18;
  int local_14;
  
  for (local_18 = param_2; local_18 <= param_3; local_18++) {
    local_14 = *(int *)(DAT_001896a4 + 0xa0) + local_18 * 0x58;
    *(undefined1 *)(local_14 + 1) = 0;
    *(undefined4 *)(local_14 + 4) = 0;
    *(undefined4 *)(local_14 + 0x40) = 0;
    *(undefined4 *)(local_14 + 0x44) = 0;
    *(undefined4 *)(local_14 + 0x48) = 0;
    *(undefined4 *)(local_14 + 0x4c) = 0;
    *(undefined4 *)(*(int *)(param_1 + 4) + *param_4 * 0x54 + 0x1c) = 0xb;
    *(int *)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 0x20) = local_14;
    *(undefined4 *)(*(int *)(param_1 + 4) + *param_4 * 0x54 + 0x24) =
         *(undefined4 *)(*(int *)(DAT_001896a4 + 0xa4) + 4);
    *(undefined4 *)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 4) =
         *(undefined4 *)(*(int *)(DAT_001896a4 + 0xa0) + local_18 * 0x58 + 0x20);
    *(undefined4 *)(*(int *)(param_1 + 4) + *param_4 * 0x54 + 8) =
         *(undefined4 *)(*(int *)(DAT_001896a4 + 0xa0) + local_18 * 0x58 + 0x24);
    *(undefined4 *)(*(int *)(param_1 + 4) + *param_4 * 0x54 + 0xc) =
         *(undefined4 *)(*(int *)(DAT_001896a4 + 0xa0) + local_18 * 0x58 + 0x28);
    *(undefined4 *)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 0x10) =
         *(undefined4 *)(*(int *)(DAT_001896a4 + 0xa0) + local_18 * 0x58 + 0x2c);
    *(char **)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 0x30) = "DEBUG: TxtButton";
    *(code **)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 0x38) = (code *)(util_2900e);
    *param_4 = *param_4 + 1;
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x29e6a, 300 bytes. */

void screenio_29e6a(int param_1,uint param_2,uint param_3,int *param_4)

{
  uint local_14;
  
  for (local_14 = param_2; local_14 <= param_3; local_14++) {
    *(undefined4 *)(*(int *)(param_1 + 4) + *param_4 * 0x54 + 0x1c) = 2;
    *(uint *)(*(int *)(param_1 + 4) + *param_4 * 0x54 + 0x20) =
         *(int *)(DAT_001896a4 + 0x84) + local_14 * 0x14;
    *(undefined4 *)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 4) =
         *(undefined4 *)(*(int *)(DAT_001896a4 + 0x84) + local_14 * 0x14);
    *(undefined4 *)(*(int *)(param_1 + 4) + *param_4 * 0x54 + 8) =
         *(undefined4 *)(local_14 * 0x14 + *(int *)(DAT_001896a4 + 0x84) + 4);
    *(undefined4 *)(*(int *)(param_1 + 4) + *param_4 * 0x54 + 0xc) =
         *(undefined4 *)(*(int *)(DAT_001896a4 + 0x84) + local_14 * 0x14 + 8);
    *(undefined4 *)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 0x10) =
         *(undefined4 *)(*(int *)(DAT_001896a4 + 0x84) + local_14 * 0x14 + 0xc);
    *(char **)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 0x30) = "DEBUG: Text";
    *(undefined4 *)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 0x38) = 0;
    *param_4 = *param_4 + 1;
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x29f96, 267 bytes. */

void screenio_29f96(int param_1,int param_2,int *param_3)

{
  *(undefined4 *)(*(int *)(param_1 + 4) + *param_3 * 0x54 + 0x1c) = 2;
  *(int *)(*(int *)(param_1 + 4) + *param_3 * 0x54 + 0x20) =
       *(int *)(DAT_001896a4 + 0x84) + param_2 * 0x14;
  *(undefined4 *)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 4) =
       *(undefined4 *)(*(int *)(DAT_001896a4 + 0x84) + param_2 * 0x14);
  *(undefined4 *)(*(int *)(param_1 + 4) + *param_3 * 0x54 + 8) =
       *(undefined4 *)(param_2 * 0x14 + *(int *)(DAT_001896a4 + 0x84) + 4);
  *(undefined4 *)(*(int *)(param_1 + 4) + *param_3 * 0x54 + 0xc) =
       *(undefined4 *)(*(int *)(DAT_001896a4 + 0x84) + param_2 * 0x14 + 8);
  *(undefined4 *)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 0x10) =
       *(undefined4 *)(*(int *)(DAT_001896a4 + 0x84) + param_2 * 0x14 + 0xc);
  *(char **)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 0x30) = "DEBUG: Text";
  *(undefined4 *)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 0x38) = 0;
  *param_3 = *param_3 + 1;
  return;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x192890.
 *  @note DOS VA 0x2a0a1, 300 bytes. */

void screenio_2a0a1(int param_1,uint param_2,uint param_3,int *param_4)

{
  uint local_14;
  
  for (local_14 = param_2; local_14 <= param_3; local_14++) {
    *(undefined4 *)(*(int *)(param_1 + 4) + *param_4 * 0x54 + 0x1c) = 0xc;
    *(uint *)(*(int *)(param_1 + 4) + *param_4 * 0x54 + 0x20) =
         *(int *)(DAT_001896a4 + 0x84) + local_14 * 0x14;
    *(undefined4 *)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 4) =
         *(undefined4 *)(*(int *)(DAT_001896a4 + 0x84) + local_14 * 0x14);
    *(undefined4 *)(*(int *)(param_1 + 4) + *param_4 * 0x54 + 8) =
         *(undefined4 *)(local_14 * 0x14 + *(int *)(DAT_001896a4 + 0x84) + 4);
    *(undefined4 *)(*(int *)(param_1 + 4) + *param_4 * 0x54 + 0xc) =
         *(undefined4 *)(*(int *)(DAT_001896a4 + 0x84) + local_14 * 0x14 + 8);
    *(undefined4 *)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 0x10) =
         *(undefined4 *)(*(int *)(DAT_001896a4 + 0x84) + local_14 * 0x14 + 0xc);
    *(char **)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 0x30) = "DEBUG: Text";
    *(undefined4 *)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 0x38) = 0;
    *param_4 = *param_4 + 1;
  }
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x2a1cd, 267 bytes. */
void screenio_2a1cd(int param_1,int param_2,int *param_3)

{
  *(undefined4 *)(*(int *)(param_1 + 4) + *param_3 * 0x54 + 0x1c) = 0xc;
  *(int *)(*(int *)(param_1 + 4) + *param_3 * 0x54 + 0x20) =
       *(int *)(DAT_001896a4 + 0x84) + param_2 * 0x14;
  *(undefined4 *)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 4) =
       *(undefined4 *)(*(int *)(DAT_001896a4 + 0x84) + param_2 * 0x14);
  *(undefined4 *)(*(int *)(param_1 + 4) + *param_3 * 0x54 + 8) =
       *(undefined4 *)(param_2 * 0x14 + *(int *)(DAT_001896a4 + 0x84) + 4);
  *(undefined4 *)(*(int *)(param_1 + 4) + *param_3 * 0x54 + 0xc) =
       *(undefined4 *)(*(int *)(DAT_001896a4 + 0x84) + param_2 * 0x14 + 8);
  *(undefined4 *)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 0x10) =
       *(undefined4 *)(*(int *)(DAT_001896a4 + 0x84) + param_2 * 0x14 + 0xc);
  *(char **)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 0x30) = "DEBUG: Text";
  *(undefined4 *)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 0x38) = 0;
  *param_3 = *param_3 + 1;
  return;
}

/** @brief (inferred [inf]) contains the string "DEBUG: Gauge"
 *  @note Mac TrekGame.ppc: 0x192c44.
 *  @note DOS VA 0x2a2d8, 417 bytes. */

void screenio_debug_gauge(int param_1,uint param_2,uint param_3,int *param_4)

{
  uint local_18;
  undefined4 *local_14;
  
  for (local_18 = param_2; local_18 <= param_3; local_18++) {
    local_14 = (undefined4 *)(*(int *)(DAT_001896a4 + 0x88) + local_18 * 0x30);
    *local_14 = 0;
    local_14[1] = 0;
    local_14[2] = 0xffffffff;
    local_14[3] = 0xffffffff;
    local_14[9] = 0;
    local_14[0xb] = 0;
    *(undefined4 *)(*(int *)(param_1 + 4) + *param_4 * 0x54 + 0x1c) = 4;
    *(undefined4 **)(*(int *)(param_1 + 4) + *param_4 * 0x54 + 0x20) = local_14;
    *(undefined4 *)(*(int *)(param_1 + 4) + *param_4 * 0x54 + 4) =
         *(undefined4 *)(*(int *)(DAT_001896a4 + 0x88) + local_18 * 0x30 + 0x10);
    *(undefined4 *)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 8) =
         *(undefined4 *)(*(int *)(DAT_001896a4 + 0x88) + local_18 * 0x30 + 0x14);
    *(int *)(*(int *)(param_1 + 4) + *param_4 * 0x54 + 0xc) =
         *(int *)(*(int *)(DAT_001896a4 + 0x88) + local_18 * 0x30 + 0x10) + 0x77;
    *(int *)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 0x10) =
         *(int *)(*(int *)(DAT_001896a4 + 0x88) + local_18 * 0x30 + 0x14) + 0x11;
    *(char **)(*param_4 * 0x54 + *(int *)(param_1 + 4) + 0x30) = "DEBUG: Gauge";
    if ((*(unsigned *)(*(int *)(DAT_001896a4 + 0x88) + local_18 * 0x30 + 0x18) & 0x40) != 0) {
      *(code **)(*(int *)(param_1 + 4) + *param_4 * 0x54 + 0x38) = (code *)(util_28aef);
    }
    else {
      *(code **)(*(int *)(param_1 + 4) + *param_4 * 0x54 + 0x38) = (code *)(util_28a66);
    }
    *param_4 = *param_4 + 1;
  }
  return;
}

/** @brief (inferred [inf]) contains the string "DEBUG: Toggle"
 *  @note Mac TrekGame.ppc: 0x192df4.
 *  @note DOS VA 0x2a479, 291 bytes. */

void screenio_debug_toggle(int param_1,int param_2,int *param_3)

{
  undefined1 *puVar1;
  
  puVar1 = (undefined1 *)(param_2 * 0x68 + *(int *)(DAT_001896a4 + 0x90));
  *puVar1 = 0;
  *(undefined4 *)(puVar1 + 4) = 0;
  *(undefined4 *)(*(int *)(param_1 + 4) + *param_3 * 0x54 + 0x1c) = 7;
  *(undefined1 **)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 0x20) = puVar1;
  *(undefined4 *)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 4) =
       *(undefined4 *)(*(int *)(DAT_001896a4 + 0x90) + param_2 * 0x68 + 0x30);
  *(undefined4 *)(*(int *)(param_1 + 4) + *param_3 * 0x54 + 8) =
       *(undefined4 *)(param_2 * 0x68 + *(int *)(DAT_001896a4 + 0x90) + 0x34);
  *(undefined4 *)(*(int *)(param_1 + 4) + *param_3 * 0x54 + 0xc) =
       *(undefined4 *)(*(int *)(DAT_001896a4 + 0x90) + param_2 * 0x68 + 0x38);
  *(undefined4 *)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 0x10) =
       *(undefined4 *)(*(int *)(DAT_001896a4 + 0x90) + param_2 * 0x68 + 0x3c);
  *(char **)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 0x30) = "DEBUG: Toggle";
  *(code **)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 0x38) = (code *)(util_293d0);
  *param_3 = *param_3 + 1;
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x2a59c, 307 bytes. */
void screenio_2a59c(int param_1,int param_2,int *param_3)

{
  undefined1 *puVar1;
  
  puVar1 = (undefined1 *)(*(int *)(DAT_001896a4 + 0x7c) + param_2 * 0x40);
  *puVar1 = 0;
  *(undefined4 *)(*(int *)(param_1 + 4) + *param_3 * 0x54 + 0x1c) = 5;
  *(undefined1 **)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 0x20) = puVar1;
  *(undefined4 *)(*(int *)(param_1 + 4) + *param_3 * 0x54 + 0x24) =
       *(undefined4 *)(*(int *)(DAT_001896a4 + 0xa4) + 0xc);
  *(undefined4 *)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 4) =
       *(undefined4 *)(*(int *)(DAT_001896a4 + 0x7c) + param_2 * 0x40 + 0x28);
  *(undefined4 *)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 8) =
       *(undefined4 *)(*(int *)(DAT_001896a4 + 0x7c) + param_2 * 0x40 + 0x2c);
  *(undefined4 *)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 0xc) =
       *(undefined4 *)(*(int *)(DAT_001896a4 + 0x7c) + param_2 * 0x40 + 0x30);
  *(undefined4 *)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 0x10) =
       *(undefined4 *)(param_2 * 0x40 + *(int *)(DAT_001896a4 + 0x7c) + 0x34);
  *(char **)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 0x30) = "DEBUG: Tag";
  *(undefined4 *)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 0x38) = 0;
  *param_3 = *param_3 + 1;
  return;
}

/** @brief (inferred [inf]) contains the string "DEBUG: Pic"
 *  @note Mac TrekGame.ppc: 0x192f34.
 *  @note DOS VA 0x2a6cf, 252 bytes. */

void screenio_debug_pic(int param_1,int param_2,int *param_3)

{
  *(undefined4 *)(*(int *)(param_1 + 4) + *param_3 * 0x54 + 0x1c) = 6;
  *(int *)(*(int *)(param_1 + 4) + *param_3 * 0x54 + 0x20) =
       *(int *)(DAT_001896a4 + 0x78) + param_2 * 0x1c;
  *(undefined4 *)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 4) =
       *(undefined4 *)(*(int *)(DAT_001896a4 + 0x78) + param_2 * 0x1c);
  *(undefined4 *)(*(int *)(param_1 + 4) + *param_3 * 0x54 + 8) =
       *(undefined4 *)(param_2 * 0x1c + *(int *)(DAT_001896a4 + 0x78) + 4);
  *(undefined4 *)(*(int *)(param_1 + 4) + *param_3 * 0x54 + 0xc) =
       *(undefined4 *)(*(int *)(DAT_001896a4 + 0x78) + param_2 * 0x1c + 8);
  *(undefined4 *)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 0x10) =
       *(undefined4 *)(*(int *)(DAT_001896a4 + 0x78) + param_2 * 0x1c + 0xc);
  *(char **)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 0x30) = "DEBUG: Pic";
  *(undefined4 *)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 0x38) = 0;
  *param_3 = *param_3 + 1;
  return;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x192704.
 *  @note DOS VA 0x2a7cb, 335 bytes. */

void screenio_2a7cb(int param_1,int param_2,int *param_3)

{
  int iVar1;
  
  iVar1 = *(int *)(DAT_001896a4 + 0x8c) + param_2 * 0x40;
  *(undefined1 *)(iVar1 + 1) = 0;
  *(undefined4 *)(iVar1 + 4) = 0;
  *(undefined4 *)(*(int *)(param_1 + 4) + *param_3 * 0x54 + 0x1c) = 1;
  *(int *)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 0x20) = iVar1;
  *(undefined4 *)(*(int *)(param_1 + 4) + *param_3 * 0x54 + 0x24) =
       *(undefined4 *)(*(int *)(DAT_001896a4 + 0xa4) + 4);
  *(undefined4 *)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 4) =
       *(undefined4 *)(*(int *)(DAT_001896a4 + 0x8c) + param_2 * 0x40 + 0x20);
  *(undefined4 *)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 8) =
       *(undefined4 *)(*(int *)(DAT_001896a4 + 0x8c) + param_2 * 0x40 + 0x24);
  *(undefined4 *)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 0xc) =
       *(undefined4 *)(*(int *)(DAT_001896a4 + 0x8c) + param_2 * 0x40 + 0x28);
  *(undefined4 *)(*(int *)(param_1 + 4) + *param_3 * 0x54 + 0x10) =
       *(undefined4 *)(param_2 * 0x40 + *(int *)(DAT_001896a4 + 0x8c) + 0x2c);
  *(char **)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 0x30) = "DEBUG: Button";
  *(code **)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 0x38) = (code *)(util_28d24);
  *param_3 = *param_3 + 1;
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x2a91a, 365 bytes. */
void screenio_2a91a(int param_1,int param_2,int *param_3)

{
  int iVar1;
  
  iVar1 = *(int *)(DAT_001896a4 + 0xa0) + param_2 * 0x58;
  *(undefined1 *)(iVar1 + 1) = 0;
  *(undefined4 *)(iVar1 + 4) = 0;
  *(undefined4 *)(iVar1 + 0x40) = 0;
  *(undefined4 *)(iVar1 + 0x44) = 0;
  *(undefined4 *)(iVar1 + 0x48) = 0;
  *(undefined4 *)(iVar1 + 0x4c) = 0;
  *(undefined4 *)(*(int *)(param_1 + 4) + *param_3 * 0x54 + 0x1c) = 0xb;
  *(int *)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 0x20) = iVar1;
  *(undefined4 *)(*(int *)(param_1 + 4) + *param_3 * 0x54 + 0x24) =
       *(undefined4 *)(*(int *)(DAT_001896a4 + 0xa4) + 4);
  *(undefined4 *)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 4) =
       *(undefined4 *)(*(int *)(DAT_001896a4 + 0xa0) + param_2 * 0x58 + 0x20);
  *(undefined4 *)(*(int *)(param_1 + 4) + *param_3 * 0x54 + 8) =
       *(undefined4 *)(*(int *)(DAT_001896a4 + 0xa0) + param_2 * 0x58 + 0x24);
  *(undefined4 *)(*(int *)(param_1 + 4) + *param_3 * 0x54 + 0xc) =
       *(undefined4 *)(*(int *)(DAT_001896a4 + 0xa0) + param_2 * 0x58 + 0x28);
  *(undefined4 *)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 0x10) =
       *(undefined4 *)(*(int *)(DAT_001896a4 + 0xa0) + param_2 * 0x58 + 0x2c);
  *(char **)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 0x30) = "DEBUG: TxtButton";
  *(code **)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 0x38) = (code *)(util_2900e);
  *param_3 = *param_3 + 1;
  return;
}

/** @brief (inferred [inf]) contains the string "DEBUG: Sensor"
 *  @note Mac TrekGame.ppc: 0x1931b8.
 *  @note DOS VA 0x2aa87, 268 bytes. */

void screenio_debug_sensor(int param_1,int param_2,int *param_3)

{
  *(undefined4 *)(*(int *)(param_1 + 4) + *param_3 * 0x54 + 0x1c) = 9;
  *(int *)(*(int *)(param_1 + 4) + *param_3 * 0x54 + 0x20) =
       *(int *)(DAT_001896a4 + 0x98) + param_2 * 0x68;
  *(undefined4 *)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 4) =
       *(undefined4 *)(*(int *)(DAT_001896a4 + 0x98) + param_2 * 0x68 + 0x18);
  *(undefined4 *)(*(int *)(param_1 + 4) + *param_3 * 0x54 + 8) =
       *(undefined4 *)(param_2 * 0x68 + *(int *)(DAT_001896a4 + 0x98) + 0x1c);
  *(undefined4 *)(*(int *)(param_1 + 4) + *param_3 * 0x54 + 0xc) =
       *(undefined4 *)(*(int *)(DAT_001896a4 + 0x98) + param_2 * 0x68 + 0x20);
  *(undefined4 *)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 0x10) =
       *(undefined4 *)(*(int *)(DAT_001896a4 + 0x98) + param_2 * 0x68 + 0x24);
  *(char **)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 0x30) = "DEBUG: Sensor";
  *(undefined4 *)(*param_3 * 0x54 + *(int *)(param_1 + 4) + 0x38) = 0;
  *param_3 = *param_3 + 1;
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x2ab93, 101 bytes. */

void screenio_2ab93(int param_1,uint param_2,int param_3)

{
  uint local_14;
  
  for (local_14 = param_2; local_14 <= param_3 - 1U; local_14++) {
    *(uint *)(*(int *)(param_1 + 4) + local_14 * 0x54 + 0x44) =
         *(int *)(param_1 + 4) + (local_14 + 1) * 0x54;
  }
  *(uint *)(*(int *)(param_1 + 4) + param_3 * 0x54 + 0x44) = *(int *)(param_1 + 4) + param_2 * 0x54;
  return;
}

/** @brief (inferred [inf]) contains the string "Undefined item type!"
 *  @note Mac TrekGame.ppc: 0x193340.
 *  @note DOS VA 0x2abf8, 337 bytes. */

void screenio_undefined_item_type(int param_1)

{
  int local_20;
  bool bVar4;
  int iVar3;
  char *pcVar2;
  uint uVar1;
  
  local_20 = *(int *)(param_1 + 0x44);
  do {
    if (local_20 == param_1) {
      return;
    }
    if ((*(int *)(local_20 + 0x24) != 0)) {
      bVar4 = sound_is_playing(*(undefined4 *)(local_20 + 0x24));
      if ((!bVar4)) {
        sounds_play_sample(*(undefined4 *)(local_20 + 0x24),adminmnu_get_dat_102ac4());
          }
    }
    uVar1 = *(uint *)(local_20 + 0x1c);
    if (uVar1 < 10) {
      if (uVar1 != 1) {
LAB_0002ace4:
        mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n","Undefined item type!","..\\lib\\screenio.cpp", 0x45e);
        mono_print("ITEM ID %d\n",*(undefined4 *)(local_20 + 0x1c));
        return;
      }
      iVar3 = *(int *)(local_20 + 0x20);
      if (*(signed char *)(iVar3 + 1) != (signed char)'\0') {
        *(undefined4 *)(iVar3 + 4) = 0;
        util_28d24(iVar3);
      }
    }
    else if (uVar1 < 0xb) {
      pcVar2 = *(char **)(local_20 + 0x20);
      if (*pcVar2 != '\0') {
        pcVar2[0x18] = '\0';
        pcVar2[0x19] = '\0';
        pcVar2[0x1a] = '\0';
        pcVar2[0x1b] = '\0';
        util_28956(pcVar2);
      }
    }
    else {
      if (uVar1 != 0xb) goto LAB_0002ace4;
      iVar3 = *(int *)(local_20 + 0x20);
      if (*(signed char *)(iVar3 + 1) != (signed char)'\0') {
        *(undefined4 *)(iVar3 + 4) = 0;
        util_2900e(iVar3);
      }
    }
    local_20 = *(int *)(local_20 + 0x44);
  } while( true );
}

#ifndef HAVE_BLK_8
#define HAVE_BLK_8 1
struct BLK_8 { unsigned long d[2]; };
#endif
/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x2ad49, 167 bytes. */
void screenio_2ad49(int param_1)

{
  *(bool *)(DAT_001896a0 + 0xac) = *(signed char *)(DAT_001896a0 + 0xac) == (signed char)'\0';
  if (*(signed char *)(DAT_001896a0 + 0xac) != (signed char)'\0') {
    *(BLK_8 *)(param_1 + 0x60) = *(BLK_8 *)(*(int *)(DAT_001896a0 + 0x84) + 0x2c);
  }
  else {
    *(undefined4 *)(param_1 + 0x60) = *(undefined4 *)(*(int *)(DAT_001896a0 + 0x84) + 0x30);
    *(undefined4 *)(param_1 + 100) = *(undefined4 *)(*(int *)(DAT_001896a0 + 0x84) + 0x2c);
  }
  util_2935b(param_1);
  return;
}

