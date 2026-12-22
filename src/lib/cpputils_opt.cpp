/** @file cpputils_opt.cpp */

#define NOPROTO_cpputils_148f8
#define NOPROTO_cpputils_14c28
#define NOPROTO_cpputils_14804
#define NOPROTO_cpputils_14910
#define NOPROTO_cpputils_14bf0

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#define g_game_clock g_game_clock_untyped   /* globals.h types it undefined4; this file needs it volatile */
#include "globals.h"
#undef g_game_clock
extern volatile long g_game_clock;           /**< DOS 0x159554: 18.2 Hz BIOS tick counter */
#include "protos_loose.h"
#include "draft_compat.h"

/** Framebuffer width in pixels (used for the clip span in result_general/result_ship). [asm] Was Ghidra DAT_00105340 (DOS 0x105340). */
#define g_screen_width (DAT_00105340)

/** Shadow VGA palette, 256 x 3 bytes (0x300). [asm] Was Ghidra DAT_0020f6e8 (DOS 0x20f6e8). */
#define g_palette (DAT_0020f6e8)

/** Upper 128 colours of g_palette (g_palette + 0x180). [asm] Was Ghidra DAT_0020f868 (DOS 0x20f868). */
#define g_palette_upper_half (DAT_0020f868)

/** Clip/update rectangle left, set by cpputils_14840 and passed (as a rect) to awayteam_35064. [inf] Was Ghidra DAT_001896b4 (DOS 0x1896b4). */
#define g_clip_rect_left (DAT_001896b4)

/** Clip/update rectangle top. [inf] Was Ghidra DAT_001896b8 (DOS 0x1896b8). */
#define g_clip_rect_top (DAT_001896b8)

/** Clip/update rectangle right. [inf] Was Ghidra DAT_001896bc (DOS 0x1896bc). */
#define g_clip_rect_right (DAT_001896bc)

/** Clip/update rectangle bottom. [inf] Was Ghidra DAT_001896c0 (DOS 0x1896c0). */
#define g_clip_rect_bottom (DAT_001896c0)

/** Palette update pending flag (set by cpputils_1499c, tested by cpputils_14874). [inf] Was Ghidra DAT_001896c4 (DOS 0x1896c4). */
#define g_palette_dirty (DAT_001896c4)

/** Re-entrancy guard toggled by cpputils_14910/1499c. [inf] Was Ghidra DAT_001896b0 (DOS 0x1896b0). */
#define g_palette_busy (DAT_001896b0)
int runtime_b2b94(...);
void cpputils_148f8(void);
void cpputils_14c28(void);

int runtime_b292a(...);
void cpputils_14804(undefined4 param_1);
void cpputils_14910(void);
void cpputils_14bf0(void);
extern int zipfd;
extern char zipfn[0x40];

/** @brief Busy-wait for a delay of (units * 0x123 / 10) game ticks.
 *  @note [asm] DOS VA 0x14804, 59 bytes. */
void cpputils_14804(short units)
{
  unsigned short elapsed = 0;
  unsigned long ticks = units * 0x123 / 10;
  unsigned long start = g_game_clock;

  do {
    if ((unsigned long)g_game_clock - start > ticks) {
      elapsed = 1;
    }
  } while (!elapsed);
}

void cpputils_14840(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  g_clip_rect_left = param_1;
  g_clip_rect_top = param_2;
  g_clip_rect_right = param_3;
  g_clip_rect_bottom = param_4;
  awayteam_35064(&g_clip_rect_left);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x14874, 129 bytes. */
void cpputils_14874(undefined4 *param_1,int param_2,int param_3,undefined4 param_4)

{
  uint uVar1;
  undefined4 *puVar2;
  
  if ((signed char)param_4 == '\0') {
    puVar2 = (undefined4 *)(&g_palette + param_3 * 3);
    for (uVar1 = (uint)(param_2 * 3) >> 2; uVar1 != 0; uVar1 = uVar1 - 1) {
      *puVar2 = *param_1;
      param_1 = param_1 + 1;
      puVar2 = puVar2 + 1;
    }
    for (uVar1 = param_2 * 3 & 3; uVar1 != 0; uVar1 = uVar1 - 1) {
      *(undefined1 *)puVar2 = *(undefined1 *)param_1;
      param_1 = (undefined4 *)((int)param_1 + 1);
      puVar2 = (undefined4 *)((int)puVar2 + 1);
    }
    if (!(g_palette_dirty)) {
      param_1 = (undefined4 *)&g_palette;
    }
    else {
      param_3 = 0;
      param_2 = 0x100;
      param_1 = (undefined4 *)&g_palette;
      g_palette_dirty = (signed char)param_4;
    }
  }
  else {
    g_palette_dirty = '\x01';
  }
  awayteam_33bda(param_1,param_2,param_3);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x148f8, 21 bytes. */
void cpputils_148f8(void)

{
  awayteam_33bda(&g_palette,0x100,0);
  return;
}

void cpputils_14910(void)

{
  char *pcVar3;
  Menu *pMVar2;
  int iVar1;
  Menu *self;
  
  if (g_palette_busy == 0) {
    self = (Menu *)resmgr_2160c("STANDARD.PAL",(SCRIPT *)0x0);
    pMVar2 = self;
    pcVar3 = (char *)&g_palette_upper_half;
    for (iVar1 = 0x60; iVar1 != 0; iVar1--) {
      *(undefined4 *)pcVar3 = *(undefined4 *)pMVar2;
      pMVar2 = (Menu *)&pMVar2->field_0x4;
      pcVar3 = pcVar3 + 4;
    }
    for (iVar1 = 0; iVar1 != 0; iVar1--) {
      *pcVar3 = pMVar2->field0_0x0;
      pMVar2 = (Menu *)&pMVar2->field1_0x1;
      pcVar3++;
    }
    resmgr_free(self);
    g_palette_busy = 1;
  }
  return;
}

void cpputils_14964(int param_1)

{
  memset(PTR_DAT_0010534c,param_1,0x4b000);
  awayteam_update_span_bounds(0,0,0x27f,0x1df);
  sprite_2769f();
  return;
}

void cpputils_1499c(undefined4 param_1,uint param_2)

{
  Menu *self;
  uint uVar1;
  int iVar2;
  char *pcVar3;
  char *pcVar4;
  int local_14;
  
  if ((param_2 & 0x20) != 0) {
    g_palette_busy = 0;
  }
  cpputils_14910();
  self = (Menu *)resmgr_2160c(param_1,(SCRIPT *)&local_14);
  if ((param_2 & 0x40) == 0) {
    cpputils_14964(0x80);
  }
  uVar1 = (param_2 & 0xff) << 8;
  if ((((uVar1 & 0x100) != 0) && ((param_2 & 0x80) == 0))) {
    iVar2 = 0x100;
    if ((uVar1 & 0x200) != 0) {
      iVar2 = 0x80;
    }
    if ((param_2 & 0x20) != 0) {
      g_palette_dirty = 1;
    }
    cpputils_14874(self,0x80,0,0);
    iVar2 = iVar2 * 3;
  }
  else {
    uVar1 = (param_2 & 0xff) << 8;
    if ((((uVar1 & 0x100) != 0) && ((param_2 & 0x80) != 0))) {
      iVar2 = 0x300;
      if ((uVar1 & 0x200) != 0) {
        iVar2 = 0x180;
      }
    }
    else {
      iVar2 = 0;
    }
  }
  pcVar3 = &self->field0_0x0 + iVar2;
  pcVar4 = (char *)(PTR_DAT_0010534c);
  for (uVar1 = (uint)(local_14 - iVar2) >> 2; uVar1 != 0; uVar1 = uVar1 - 1) {
    *(undefined4 *)pcVar4 = *(undefined4 *)pcVar3;
    pcVar3 = pcVar3 + 4;
    pcVar4 = pcVar4 + 4;
  }
  for (uVar1 = local_14 - iVar2 & 3; uVar1 != 0; uVar1 = uVar1 - 1) {
    *pcVar4 = *pcVar3;
    pcVar3 = pcVar3 + 1;
    pcVar4 = pcVar4 + 1;
  }
  resmgr_free(self);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x14a78, 26 bytes. */
void cpputils_14a78(int param_1)

{
  do {
  } while (g_game_clock < g_game_clock + param_1);
  return;
}

#define PTR_DAT_0010534c (*(char **)&PTR_DAT_0010534c)
void cpputils_fill_rect(int param_1,int param_2,int param_3,int param_4,int param_5)

{
  undefined *s;
  undefined *puVar1;
  
  puVar1 = (undefined *)(PTR_DAT_0010534c + param_1 + param_4 * g_screen_width);
  for (s = (undefined *)(PTR_DAT_0010534c + param_1 + param_2 * g_screen_width); s <= puVar1; s = s + g_screen_width) {
    memset(s,param_5,(param_3 - param_1) + 1);
  }
  return;
}
#undef PTR_DAT_0010534c

undefined4 cpputils_14ae8(int *param_1,int *param_2,int param_3,int param_4,size_t param_5)

{
  int iVar1;
  undefined4 *puVar2;
  uint uVar3;
  size_t in_EDX;
  undefined4 *puVar4;
  uint uVar5;
  undefined4 *puVar6;
  
  iVar1 = *param_2;
  if (iVar1 <= param_3) {
    uVar5 = iVar1 * param_4;
    while (iVar1 <= param_3) {
      iVar1 = (iVar1 * param_4 + 0x1ff) / param_4;
      in_EDX = iVar1 * param_4;
    }
    puVar2 = (undefined4 *)_ncalloc(in_EDX,(const char *)param_5,"..\\lib\\cpputils.cpp",0xee);
    if (puVar2 == (undefined4 *)0x0) {
      sttng_fatal_error(1,"can\'t alloc",0xffffffff);
    }
    if (0 < (int)uVar5) {
      puVar4 = (undefined4 *)*param_1;
      puVar6 = puVar2;
      for (uVar3 = uVar5 >> 2; uVar3 != 0; uVar3 = uVar3 - 1) {
        *puVar6 = *puVar4;
        puVar4 = puVar4 + 1;
        puVar6 = puVar6 + 1;
      }
      for (uVar5 = uVar5 & 3; uVar5 != 0; uVar5 = uVar5 - 1) {
        *(undefined1 *)puVar6 = *(undefined1 *)puVar4;
        puVar4 = (undefined4 *)((int)puVar4 + 1);
        puVar6 = (undefined4 *)((int)puVar6 + 1);
      }
    }
    *param_2 = iVar1;
    if (*param_1 != 0) {
      sprite_free(*param_1,"..\\lib\\cpputils.cpp",0xf9);
    }
    *param_1 = (int)puVar2;
  }
  return 1;
}

/** @brief Read a little-endian 16-bit value from an unaligned byte pointer.
 *  @note [asm] DOS VA 0x14bb0, 19 bytes. */
unsigned short cpputils_14bb0(unsigned char *bytes)
{
  return (unsigned short)((bytes[1] << 8) | bytes[0]);
}

/** @brief Read a little-endian 32-bit value from an unaligned byte pointer.
 *  @note [asm] DOS VA 0x14bc4, 44 bytes. */
unsigned long cpputils_14bc4(unsigned char *bytes)
{
  return ((unsigned long)bytes[3] << 24) | ((unsigned long)bytes[2] << 16) | ((unsigned long)bytes[1] << 8) | bytes[0];
}

/** @brief Open the data file (retrying every 0xc0 ticks until it succeeds), storing the handle in a global.
 *  @note [asm] DOS VA 0x14bf0, 55 bytes. */
void cpputils_14bf0(void)
{
  long deadline;

  for (;;) {
    zipfd = runtime_b292a(zipfn, 0x200);
    if (zipfd >= 0) {
      break;
    }
    deadline = g_game_clock + 0xc0;
    while (g_game_clock < deadline) {
    }
  }
}

/** @brief (not yet identified)
 *  @note DOS VA 0x14c28, 29 bytes. */
void cpputils_14c28(void)

{
  runtime_b2b94(zipfd);
  zipfd = -1;
  return;
}
