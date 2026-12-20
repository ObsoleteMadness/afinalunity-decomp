/** @file sprite_opt.cpp */

#define NOPROTO_sprite_25105
#define NOPROTO_sprite_2511a
#define NOPROTO_sprite_2514f
#define NOPROTO_sprite_25181
#define NOPROTO_sprite_251b6
#define NOPROTO_sprite_25244
#define NOPROTO_sprite_252d0
#define NOPROTO_sprite_252f7
#define NOPROTO_sprite_2534d
#define NOPROTO_sprite_25368
#define NOPROTO_sprite_2538a
#define NOPROTO_sprite_253ac
#define NOPROTO_sprite_25663
#define NOPROTO_sprite_25829
#define NOPROTO_sprite_25908
#define NOPROTO_sprite_25ae8
#define NOPROTO_sprite_25b67
#define NOPROTO_sprite_25c6f
#define NOPROTO_sprite_25c9d
#define NOPROTO_sprite_25cd2
#define NOPROTO_sprite_25cf6
#define NOPROTO_sprite_25d33
#define NOPROTO_sprite_25d9c
#define NOPROTO_sprite_25e3c
#define NOPROTO_sprite_25ffc
#define NOPROTO_sprite_2609f
#define NOPROTO_sprite_26180
#define NOPROTO_sprite_26193
#define NOPROTO_sprite_26198

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
int crt_rand(...);
int runtime_b2860(...);
void sprite_25105(void);
void sprite_2511a(void);
void sprite_2514f(void);
void sprite_25181(void);
void sprite_251b6(void);
void sprite_25244(void);
void sprite_252d0(void);
void sprite_252f7(void);
void sprite_2534d(void);
void sprite_25368(void);
void sprite_2538a(void);
void sprite_253ac(void);
void sprite_25663(void);
void sprite_25829(void);
void sprite_25908(void);
void sprite_25ae8(void);
void sprite_25b67(void);
void sprite_25c6f(void);
void sprite_25c9d(void);
void sprite_25cd2(void);
void sprite_25cf6(void);
void sprite_25d33(void);
void sprite_25d9c(void);
void sprite_25e3c(void);
void sprite_25ffc(void);
void sprite_2609f(void);
void sprite_26180(void);
void sprite_26193(void);
void sprite_26198(void);

/** @brief (not yet identified)
 *  @note DOS VA 0x25105, 21 bytes. */
void sprite_25105(void)

{
  byte *pbVar1;
  int unaff_EBP;
  
  pbVar1 = (byte *)(*(int *)(unaff_EBP + 0x14) + 0x38);
  *pbVar1 = *pbVar1 | 4;
  *(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0x44) = *(undefined4 *)(unaff_EBP + -4);
  sprite_26198();
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x2511a, 53 bytes. */
void sprite_2511a(void)

{
  byte *pbVar1;
  int unaff_EBP;
  
  *(int *)(*(int *)(unaff_EBP + 0x14) + 0x9c) =
       (*(int *)(*(int *)(unaff_EBP + -0xc) + 8) >> 4) + g_game_clock;
  pbVar1 = (byte *)(*(int *)(unaff_EBP + 0x14) + 0x38);
  *pbVar1 = *pbVar1 | 0x20;
  *(int *)(unaff_EBP + -4) = *(int *)(unaff_EBP + -4) + *(int *)(unaff_EBP + -8);
  *(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0x44) = *(undefined4 *)(unaff_EBP + -4);
  sprite_26198();
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x2514f, 50 bytes. */
void sprite_2514f(void)

{
  int unaff_EBP;
  
  *(undefined4 *)(unaff_EBP + -0x20) = *(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0xa4);
  if (*(int *)(unaff_EBP + -0x20) != 0) {
    *(undefined1 *)(*(int *)(unaff_EBP + -0x20) + 8) =
         *(undefined1 *)(*(int *)(unaff_EBP + -0xc) + 8);
  }
  *(int *)(unaff_EBP + -4) = *(int *)(unaff_EBP + -4) + *(int *)(unaff_EBP + -8);
  *(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0x44) = *(undefined4 *)(unaff_EBP + -4);
  sprite_26198();
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x25181, 53 bytes. */
void sprite_25181(void)

{
  int unaff_EBP;
  
  *(undefined4 *)(unaff_EBP + -0x24) = *(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0xa4);
  if (*(int *)(unaff_EBP + -0x24) != 0) {
    *(short *)(*(int *)(unaff_EBP + -0x24) + 0xc) = (short)*(signed char *)(*(int *)(unaff_EBP + -0xc) + 8)
    ;
  }
  *(int *)(unaff_EBP + -4) = *(int *)(unaff_EBP + -4) + *(int *)(unaff_EBP + -8);
  *(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0x44) = *(undefined4 *)(unaff_EBP + -4);
  sprite_26198();
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x251b6, 142 bytes. */
void sprite_251b6(void)

{
  byte *pbVar1;
  uint *puVar2;
  undefined4 uVar3;
  int unaff_EBP;
  
  if (*(int *)(*(int *)(unaff_EBP + -0xc) + 8) >= 0x22) {
    mono_print("%s\n","BAD UNSETF in sprite\n");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\lib\\sprite.cpp",0x281);
    uVar3 = config_error_exit_code();
    sttng_fatal_error(0,"BAD UNSETF in sprite\n",uVar3);
  }
  else {
    *(undefined4 *)(unaff_EBP + -0x28) = *(undefined4 *)(*(int *)(unaff_EBP + -0xc) + 8);
    if (*(int *)(unaff_EBP + -0x28) == 0x20) {
      pbVar1 = (byte *)(*(int *)(unaff_EBP + 0x14) + 0x15);
      *pbVar1 = *pbVar1 & 0xfd;
    }
    else {
      puVar2 = (uint *)(*(int *)(unaff_EBP + 0x14) + 0x3c);
      *puVar2 = *puVar2 & ~(1 << (*(byte *)(*(int *)(unaff_EBP + -0xc) + 8) & 0x1f));
    }
  }
  *(int *)(unaff_EBP + -4) = *(int *)(unaff_EBP + -4) + *(int *)(unaff_EBP + -8);
  sprite_26193();
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x25244, 140 bytes. */
void sprite_25244(void)

{
  byte *pbVar1;
  uint *puVar2;
  undefined4 uVar3;
  int unaff_EBP;
  
  if (*(int *)(*(int *)(unaff_EBP + -0xc) + 8) >= 0x22) {
    mono_print("%s\n","BAD UNSETF in sprite\n");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\lib\\sprite.cpp",0x295);
    uVar3 = config_error_exit_code();
    sttng_fatal_error(0,"BAD UNSETF in sprite\n",uVar3);
  }
  else {
    *(undefined4 *)(unaff_EBP + -0x2c) = *(undefined4 *)(*(int *)(unaff_EBP + -0xc) + 8);
    if (*(int *)(unaff_EBP + -0x2c) == 0x20) {
      pbVar1 = (byte *)(*(int *)(unaff_EBP + 0x14) + 0x15);
      *pbVar1 = *pbVar1 | 2;
    }
    else {
      puVar2 = (uint *)(*(int *)(unaff_EBP + 0x14) + 0x3c);
      *puVar2 = *puVar2 | 1 << (*(byte *)(*(int *)(unaff_EBP + -0xc) + 8) & 0x1f);
    }
  }
  *(int *)(unaff_EBP + -4) = *(int *)(unaff_EBP + -4) + *(int *)(unaff_EBP + -8);
  sprite_26193();
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x252d0, 39 bytes. */
void sprite_252d0(void)

{
  int unaff_EBP;
  
  *(undefined2 *)(*(int *)(unaff_EBP + 0x14) + 100) =
       *(undefined2 *)(*(int *)(unaff_EBP + -0xc) + 8);
  *(undefined2 *)(*(int *)(unaff_EBP + 0x14) + 0x66) =
       *(undefined2 *)(*(int *)(unaff_EBP + -0xc) + 0xc);
  *(int *)(unaff_EBP + -4) = *(int *)(unaff_EBP + -4) + *(int *)(unaff_EBP + -8);
  sprite_26193();
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x252f7, 86 bytes. */
void sprite_252f7(void)

{
  byte *pbVar1;
  int *piVar2;
  uint uVar4;
  int unaff_EBP;
  
  *(int *)(*(int *)(unaff_EBP + 0x14) + 0x9c) = *(int *)(*(int *)(unaff_EBP + -0xc) + 0xc) >> 4;
  uVar4 = crt_rand();
  piVar2 = (int *)(*(int *)(unaff_EBP + 0x14) + 0x9c);
  *piVar2 = *piVar2 + (int)((int)((int)uVar4 >> 4) % ((*(int *)(*(int *)(unaff_EBP + -0xc) + 8)) >> 4)) +
                      g_game_clock;
  pbVar1 = (byte *)(*(int *)(unaff_EBP + 0x14) + 0x38);
  *pbVar1 = *pbVar1 | 0x20;
  *(int *)(unaff_EBP + -4) = *(int *)(unaff_EBP + -4) + *(int *)(unaff_EBP + -8);
  *(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0x44) = *(undefined4 *)(unaff_EBP + -4);
  sprite_26198();
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x2534d, 27 bytes. */
void sprite_2534d(void)

{
  byte *pbVar1;
  int unaff_EBP;
  
  pbVar1 = (byte *)(*(int *)(unaff_EBP + 0x14) + 0x15);
  *pbVar1 = *pbVar1 & 0xfe;
  *(int *)(unaff_EBP + -4) = *(int *)(unaff_EBP + -4) + *(int *)(unaff_EBP + -8);
  *(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0x44) = *(undefined4 *)(unaff_EBP + -4);
  sprite_26193();
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x25368, 34 bytes. */
void sprite_25368(void)

{
  byte *pbVar1;
  int unaff_EBP;
  
  pbVar1 = (byte *)(*(int *)(unaff_EBP + 0x14) + 0x15);
  *pbVar1 = *pbVar1 | 4;
  pbVar1 = (byte *)(*(int *)(unaff_EBP + 0x14) + 0x15);
  *pbVar1 = *pbVar1 & 0xfe;
  *(int *)(unaff_EBP + -4) = *(int *)(unaff_EBP + -4) + *(int *)(unaff_EBP + -8);
  *(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0x44) = *(undefined4 *)(unaff_EBP + -4);
  sprite_26193();
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x2538a, 34 bytes. */
void sprite_2538a(void)

{
  byte *pbVar1;
  int unaff_EBP;
  
  pbVar1 = (byte *)(*(int *)(unaff_EBP + 0x14) + 0x15);
  *pbVar1 = *pbVar1 | 1;
  pbVar1 = (byte *)(*(int *)(unaff_EBP + 0x14) + 0x15);
  *pbVar1 = *pbVar1 & 0xfb;
  *(int *)(unaff_EBP + -4) = *(int *)(unaff_EBP + -4) + *(int *)(unaff_EBP + -8);
  *(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0x44) = *(undefined4 *)(unaff_EBP + -4);
  sprite_26193();
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x253ac, 695 bytes. */
void sprite_253ac(void)

{
  byte *pbVar1;
  int *piVar2;
  int unaff_EBP;
  
  if (*(int *)(*(int *)(unaff_EBP + 0x14) + 0x84) == 0) {
    *(int *)(unaff_EBP + -4) = *(int *)(unaff_EBP + -4) + *(int *)(unaff_EBP + -8);
  }
  else {
    *(undefined2 *)(*(int *)(unaff_EBP + 0x14) + 0x6c) =
         *(undefined2 *)(*(int *)(unaff_EBP + -0xc) + 8);
    *(undefined2 *)(*(int *)(unaff_EBP + 0x14) + 0x6e) =
         *(undefined2 *)(*(int *)(unaff_EBP + -0xc) + 0xc);
    if ((*(unsigned *)(*(int *)(unaff_EBP + 0x14) + 0x38) & 0x10) == 0) {
      *(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0x68) =
           *(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0x50);
    }
    *(undefined4 *)((*(int *)(unaff_EBP + 0x14)) + 0x50) = *(undefined4 *)((*(int *)(unaff_EBP + 0x14)) + 0x74);
    *(undefined4 *)((*(int *)(unaff_EBP + 0x14)) + 0x54) = *(undefined4 *)((*(int *)(unaff_EBP + 0x14)) + 0x78);
    *(int *)(unaff_EBP + -0x30) = *(int *)(unaff_EBP + 0x14) + 0x50;
    if ((*(unsigned *)(*(int *)(unaff_EBP + 0x14) + 0x38) & 2) != 0) {
      *(int *)(unaff_EBP + -0x34) =
           (*(int *)(*(int *)(unaff_EBP + 0x14) + 0x7e) >> 0x10) * *(int *)(*(int *)(unaff_EBP + 0x14) + 0x98) + 0x80 >> 8;
    }
    else {
      *(int *)(unaff_EBP + -0x34) = *(int *)(*(int *)(unaff_EBP + 0x14) + 0x7e) >> 0x10;
    }
    **(short **)(unaff_EBP + -0x30) =
         **(short **)(unaff_EBP + -0x30) + (short)*(undefined4 *)(unaff_EBP + -0x34);
    *(int *)(unaff_EBP + -0x38) = *(int *)(unaff_EBP + 0x14) + 0x52;
    if ((*(unsigned *)(*(int *)(unaff_EBP + 0x14) + 0x38) & 2) != 0) {
      *(int *)(unaff_EBP + -0x3c) =
           (*(int *)(*(int *)(unaff_EBP + 0x14) + 0x80) >> 0x10) * *(int *)(*(int *)(unaff_EBP + 0x14) + 0x98) + 0x80 >> 8;
    }
    else {
      *(int *)(unaff_EBP + -0x3c) = *(int *)(*(int *)(unaff_EBP + 0x14) + 0x80) >> 0x10;
    }
    **(short **)(unaff_EBP + -0x38) =
         **(short **)(unaff_EBP + -0x38) + (short)*(undefined4 *)(unaff_EBP + -0x3c);
    *(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0x4c) =
         *(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0x7c);
    if ((*(unsigned *)(*(int *)(unaff_EBP + 0x14) + 0x38) & 2) != 0) {
      if ((*(unsigned *)(*(int *)(unaff_EBP + 0x14) + 0x38) & 2) != 0) {
        *(int *)(unaff_EBP + -0x40) =
             (*(int *)(*(int *)(unaff_EBP + 0x14) + 0x4a) >> 0x10) * *(int *)(*(int *)(unaff_EBP + 0x14) + 0x98) + 0x80 >> 8;
      }
      else {
        *(int *)(unaff_EBP + -0x40) = *(int *)(*(int *)(unaff_EBP + 0x14) + 0x4a) >> 0x10;
      }
      *(short *)(*(int *)(unaff_EBP + 0x14) + 0x54) = (short)*(undefined4 *)(unaff_EBP + -0x40);
      if ((*(unsigned *)(*(int *)(unaff_EBP + 0x14) + 0x38) & 2) == 0) {
        *(int *)(unaff_EBP + -0x44) = *(int *)(*(int *)(unaff_EBP + 0x14) + 0x4c) >> 0x10;
      }
      else {
        *(int *)(unaff_EBP + -0x44) =
             (*(int *)(*(int *)(unaff_EBP + 0x14) + 0x4c) >> 0x10) * *(int *)(*(int *)(unaff_EBP + 0x14) + 0x98) + 0x80 >> 8;
      }
      *(short *)(*(int *)(unaff_EBP + 0x14) + 0x56) = (short)*(undefined4 *)(unaff_EBP + -0x44);
    }
    else {
      *(undefined2 *)(*(int *)(unaff_EBP + 0x14) + 0x54) =
           *(undefined2 *)(*(int *)(unaff_EBP + 0x14) + 0x4c);
      *(undefined2 *)(*(int *)(unaff_EBP + 0x14) + 0x56) =
           *(undefined2 *)(*(int *)(unaff_EBP + 0x14) + 0x4e);
    }
    if (*(int *)(unaff_EBP + -0x10) != 0) {
      *(undefined4 *)(*(int *)(unaff_EBP + -0x10) + 4) =
           *(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0x54);
    }
    pbVar1 = (byte *)(*(int *)(unaff_EBP + 0x14) + 0x38);
    *pbVar1 = *pbVar1 | 0x10;
    pbVar1 = (byte *)(*(int *)(unaff_EBP + 0x14) + 0x14);
    *pbVar1 = *pbVar1 | 4;
    newwins_1b2e2(*(undefined4 *)(unaff_EBP + 0x14),4,*(int *)(unaff_EBP + 0x14) + 0x20,0);
    if (*(int *)(*(int *)(unaff_EBP + 0x14) + 0x34) == 0) {
      pbVar1 = (byte *)(*(int *)(unaff_EBP + 0x14) + 0x38);
      *pbVar1 = *pbVar1 | 0x80;
    }
    else if (((((((*(short *)(*(int *)(*(int *)(unaff_EBP + 0x14) + 0x34) + 8) != *(short *)(*(int *)(unaff_EBP + 0x14) + 0x7c)) || (*(short *)(*(int *)(*(int *)(unaff_EBP + 0x14) + 0x34) + 10) != *(short *)(*(int *)(unaff_EBP + 0x14) + 0x7e)))) || (*(short *)(*(int *)(*(int *)(unaff_EBP + 0x14) + 0x34) + 4) != *(short *)(*(int *)(unaff_EBP + 0x14) + 0x74)))) || (*(short *)(*(int *)(*(int *)(unaff_EBP + 0x14) + 0x34) + 6) != *(short *)(*(int *)(unaff_EBP + 0x14) + 0x76)))) {
      pbVar1 = (byte *)(*(int *)(unaff_EBP + 0x14) + 0x14);
      *pbVar1 = *pbVar1 | 0x18;
    }
    else {
      pbVar1 = (byte *)(*(int *)(unaff_EBP + 0x14) + 0x38);
      *pbVar1 = *pbVar1 | 0x80;
    }
    piVar2 = (int *)(*(int *)(unaff_EBP + 0x14) + 0x90);
    *piVar2 = *piVar2 + 1;
    *(int *)(*(int *)(unaff_EBP + 0x14) + 0x58) = *(int *)(unaff_EBP + -0xc) + 0x10;
    *(int *)(unaff_EBP + -4) = *(int *)(unaff_EBP + -4) + *(int *)(unaff_EBP + -8);
    if ((**(int **)(unaff_EBP + -4) == 0x434f4d50) || (**(int **)(unaff_EBP + -4) == 0x53434f4d)) {
      *(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0x9c) = g_game_clock;
      pbVar1 = (byte *)(*(int *)(unaff_EBP + 0x14) + 0x38);
      *pbVar1 = *pbVar1 | 0x20;
      *(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0x44) = *(undefined4 *)(unaff_EBP + -4);
      sprite_26198();
      return;
    }
  }
  sprite_26193();
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x25663, 454 bytes. */
void sprite_25663(void)

{
  byte *pbVar1;
  int *piVar2;
  int unaff_EBP;
  
  pbVar1 = (byte *)(*(int *)(unaff_EBP + 0x14) + 0x38);
  *pbVar1 = *pbVar1 & 0xef;
  *(undefined2 *)(*(int *)(unaff_EBP + 0x14) + 0x4c) =
       *(undefined2 *)(*(int *)(unaff_EBP + -0xc) + 8);
  *(undefined2 *)(*(int *)(unaff_EBP + 0x14) + 0x4e) =
       *(undefined2 *)(*(int *)(unaff_EBP + -0xc) + 0xc);
  if ((*(unsigned *)(*(int *)(unaff_EBP + 0x14) + 0x38) & 2) != 0) {
    if ((*(unsigned *)(*(int *)(unaff_EBP + 0x14) + 0x38) & 2) != 0) {
      *(int *)(unaff_EBP + -0x48) =
           (*(int *)(*(int *)(unaff_EBP + 0x14) + 0x4a) >> 0x10) * *(int *)(*(int *)(unaff_EBP + 0x14) + 0x98) + 0x80 >> 8;
    }
    else {
      *(int *)(unaff_EBP + -0x48) = *(int *)(*(int *)(unaff_EBP + 0x14) + 0x4a) >> 0x10;
    }
    *(short *)(*(int *)(unaff_EBP + 0x14) + 0x54) = (short)*(undefined4 *)(unaff_EBP + -0x48);
    if ((*(unsigned *)(*(int *)(unaff_EBP + 0x14) + 0x38) & 2) == 0) {
      *(int *)(unaff_EBP + -0x4c) = *(int *)(*(int *)(unaff_EBP + 0x14) + 0x4c) >> 0x10;
    }
    else {
      *(int *)(unaff_EBP + -0x4c) =
           (*(int *)(*(int *)(unaff_EBP + 0x14) + 0x4c) >> 0x10) * *(int *)(*(int *)(unaff_EBP + 0x14) + 0x98) + 0x80 >> 8;
    }
    *(short *)(*(int *)(unaff_EBP + 0x14) + 0x56) = (short)*(undefined4 *)(unaff_EBP + -0x4c);
  }
  else {
    *(undefined2 *)(*(int *)(unaff_EBP + 0x14) + 0x54) =
         *(undefined2 *)(*(int *)(unaff_EBP + 0x14) + 0x4c);
    *(undefined2 *)(*(int *)(unaff_EBP + 0x14) + 0x56) =
         *(undefined2 *)(*(int *)(unaff_EBP + 0x14) + 0x4e);
  }
  if (*(int *)(unaff_EBP + -0x10) != 0) {
    *(undefined2 *)(*(int *)(unaff_EBP + -0x10) + 4) =
         *(undefined2 *)(*(int *)(unaff_EBP + 0x14) + 0x54);
    *(undefined2 *)(*(int *)(unaff_EBP + -0x10) + 6) =
         *(undefined2 *)(*(int *)(unaff_EBP + 0x14) + 0x56);
  }
  if (*(int *)(*(int *)(unaff_EBP + 0x14) + 0x34) != 0) {
    pbVar1 = (byte *)(*(int *)(unaff_EBP + 0x14) + 0x14);
    *pbVar1 = *pbVar1 | 4;
    if ((((*(short *)(*(int *)(*(int *)(unaff_EBP + 0x14) + 0x34) + 8) != *(short *)(*(int *)(unaff_EBP + 0x14) + 0x54)) || (*(short *)(*(int *)(*(int *)(unaff_EBP + 0x14) + 0x34) + 10) != *(short *)(*(int *)(unaff_EBP + 0x14) + 0x56))) || (*(short *)(*(int *)(*(int *)(unaff_EBP + 0x14) + 0x34) + 4) != *(short *)(*(int *)(unaff_EBP + 0x14) + 0x50))) || (*(short *)(*(int *)(*(int *)(unaff_EBP + 0x14) + 0x34) + 6) != *(short *)(*(int *)(unaff_EBP + 0x14) + 0x52))) {
      pbVar1 = (byte *)(*(int *)(unaff_EBP + 0x14) + 0x14);
      *pbVar1 = *pbVar1 | 0x18;
    }
  }
  else {
    pbVar1 = (byte *)(*(int *)(unaff_EBP + 0x14) + 0x14);
    *pbVar1 = *pbVar1 | 0x14;
  }
  piVar2 = (int *)(*(int *)(unaff_EBP + 0x14) + 0x90);
  *piVar2 = *piVar2 + 1;
  *(int *)(*(int *)(unaff_EBP + 0x14) + 0x58) = *(int *)(unaff_EBP + -0xc) + 0x10;
  *(int *)(unaff_EBP + -4) = *(int *)(unaff_EBP + -4) + *(int *)(unaff_EBP + -8);
  sprite_24f2f(*(undefined4 *)(unaff_EBP + 0x14));
  if ((**(int **)(unaff_EBP + -4) == 0x434f4d50) || (**(int **)(unaff_EBP + -4) == 0x53434f4d)) {
    *(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0x9c) = g_game_clock;
    pbVar1 = (byte *)(*(int *)(unaff_EBP + 0x14) + 0x38);
    *pbVar1 = *pbVar1 | 0x20;
    *(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0x44) = *(undefined4 *)(unaff_EBP + -4);
    sprite_26198();
    return;
  }
  sprite_26193();
  return;
}

#ifndef HAVE_BLK_8
#define HAVE_BLK_8 1
struct BLK_8 { unsigned long d[2]; };
#endif
/** @brief (not yet identified)
 *  @note DOS VA 0x25829, 223 bytes. */
void sprite_25829(void)

{
  int iVar1;
  int iVar2;
  int unaff_EBP;
  
  *(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0x84) =
       *(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0x58);
  iVar1 = *(int *)(unaff_EBP + 0x14);
  iVar2 = *(int *)(unaff_EBP + 0x14);
  *(BLK_8 *)(iVar1 + 0x74) = *(BLK_8 *)(iVar2 + 0x50);
  *(int *)(unaff_EBP + -0x50) = *(int *)(unaff_EBP + 0x14) + 0x74;
  if ((*(unsigned *)(*(int *)(unaff_EBP + 0x14) + 0x38) & 2) != 0) {
    *(int *)(unaff_EBP + -0x54) =
         (*(int *)(*(int *)(unaff_EBP + 0x14) + 0x6e) >> 0x10) * *(int *)(*(int *)(unaff_EBP + 0x14) + 0x98) + 0x80 >> 8;
  }
  else {
    *(int *)(unaff_EBP + -0x54) = *(int *)(*(int *)(unaff_EBP + 0x14) + 0x6e) >> 0x10;
  }
  **(short **)(unaff_EBP + -0x50) =
       **(short **)(unaff_EBP + -0x50) - (short)*(undefined4 *)(unaff_EBP + -0x54);
  *(int *)(unaff_EBP + -0x58) = *(int *)(unaff_EBP + 0x14) + 0x76;
  if ((*(unsigned *)(*(int *)(unaff_EBP + 0x14) + 0x38) & 2) == 0) {
    *(int *)(unaff_EBP + -0x5c) = *(int *)(*(int *)(unaff_EBP + 0x14) + 0x70) >> 0x10;
  }
  else {
    *(int *)(unaff_EBP + -0x5c) =
         (*(int *)(*(int *)(unaff_EBP + 0x14) + 0x70) >> 0x10) * *(int *)(*(int *)(unaff_EBP + 0x14) + 0x98) + 0x80 >> 8;
  }
  **(short **)(unaff_EBP + -0x58) =
       **(short **)(unaff_EBP + -0x58) - (short)*(undefined4 *)(unaff_EBP + -0x5c);
  *(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0x80) =
       *(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0x70);
  *(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0x7c) =
       *(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0x4c);
  *(int *)(unaff_EBP + -4) = *(int *)(unaff_EBP + -4) + *(int *)(unaff_EBP + -8);
  sprite_26193();
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x25908, 480 bytes. */
void sprite_25908(void)

{
  byte *pbVar1;
  int unaff_EBP;
  
  if (*(int *)(*(int *)(*(int *)(unaff_EBP + 0x14) + 0x88) + *(int *)(*(int *)(unaff_EBP + -0xc) + 8) * 4) != 0) {
    *(int *)(unaff_EBP + -4) =
         *(int *)(*(int *)(*(int *)(unaff_EBP + 0x14) + 0x88) +
                 *(int *)(*(int *)(unaff_EBP + -0xc) + 8) * 4) +
         *(int *)(*(int *)(unaff_EBP + 0x14) + 0x88) + -0xc;
    *(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0x8c) =
         *(undefined4 *)(*(int *)(unaff_EBP + -0xc) + 8);
  }
  else {
    *(int *)(unaff_EBP + -4) = *(int *)(unaff_EBP + -4) + *(int *)(unaff_EBP + -8);
  }
  if ((*(unsigned *)(*(int *)(unaff_EBP + 0x14) + 0x38) & 0x10) != 0) {
    *(int *)(unaff_EBP + -0x60) = *(int *)(unaff_EBP + 0x14) + 0x68;
    if ((*(unsigned *)(*(int *)(unaff_EBP + 0x14) + 0x38) & 2) == 0) {
      *(int *)(unaff_EBP + -100) = *(int *)(*(int *)(unaff_EBP + 0x14) + 0x6e) >> 0x10;
    }
    else {
      *(int *)(unaff_EBP + -100) =
           (*(int *)(*(int *)(unaff_EBP + 0x14) + 0x6e) >> 0x10) * *(int *)(*(int *)(unaff_EBP + 0x14) + 0x98) + 0x80 >> 8;
    }
    **(short **)(unaff_EBP + -0x60) =
         **(short **)(unaff_EBP + -0x60) - (short)*(undefined4 *)(unaff_EBP + -100);
    *(int *)(unaff_EBP + -0x68) = *(int *)(unaff_EBP + 0x14) + 0x6a;
    if ((*(unsigned *)(*(int *)(unaff_EBP + 0x14) + 0x38) & 2) == 0) {
      *(int *)(unaff_EBP + -0x6c) = *(int *)(*(int *)(unaff_EBP + 0x14) + 0x70) >> 0x10;
    }
    else {
      *(int *)(unaff_EBP + -0x6c) =
           (*(int *)(*(int *)(unaff_EBP + 0x14) + 0x70) >> 0x10) * *(int *)(*(int *)(unaff_EBP + 0x14) + 0x98) + 0x80 >> 8;
    }
    **(short **)(unaff_EBP + -0x68) =
         **(short **)(unaff_EBP + -0x68) - (short)*(undefined4 *)(unaff_EBP + -0x6c);
  }
  else {
    *(int *)(unaff_EBP + -0x70) = *(int *)(unaff_EBP + 0x14) + 0x50;
    if ((*(unsigned *)(*(int *)(unaff_EBP + 0x14) + 0x38) & 2) != 0) {
      *(int *)(unaff_EBP + -0x74) =
           (*(int *)(*(int *)(unaff_EBP + 0x14) + 0x6e) >> 0x10) * *(int *)(*(int *)(unaff_EBP + 0x14) + 0x98) + 0x80 >> 8;
    }
    else {
      *(int *)(unaff_EBP + -0x74) = *(int *)(*(int *)(unaff_EBP + 0x14) + 0x6e) >> 0x10;
    }
    **(short **)(unaff_EBP + -0x70) =
         **(short **)(unaff_EBP + -0x70) - (short)*(undefined4 *)(unaff_EBP + -0x74);
    *(int *)(unaff_EBP + -0x78) = *(int *)(unaff_EBP + 0x14) + 0x52;
    if ((*(unsigned *)(*(int *)(unaff_EBP + 0x14) + 0x38) & 2) != 0) {
      *(int *)(unaff_EBP + -0x7c) =
           (*(int *)(*(int *)(unaff_EBP + 0x14) + 0x70) >> 0x10) * *(int *)(*(int *)(unaff_EBP + 0x14) + 0x98) + 0x80 >> 8;
    }
    else {
      *(int *)(unaff_EBP + -0x7c) = *(int *)(*(int *)(unaff_EBP + 0x14) + 0x70) >> 0x10;
    }
    **(short **)(unaff_EBP + -0x78) =
         **(short **)(unaff_EBP + -0x78) - (short)*(undefined4 *)(unaff_EBP + -0x7c);
  }
  if ((*(short *)(*(int *)(unaff_EBP + 0x14) + 0x70) != 0) || (*(short *)(*(int *)(unaff_EBP + 0x14) + 0x72) != 0)) {
    pbVar1 = (byte *)(*(int *)(unaff_EBP + 0x14) + 0x14);
    *pbVar1 = *pbVar1 | 0x1c;
  }
  *(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0x90) = 0;
  *(undefined2 *)(*(int *)(unaff_EBP + 0x14) + 0x70) = 0;
  *(undefined2 *)(*(int *)(unaff_EBP + 0x14) + 0x72) = 0;
  sprite_26193();
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x25ae8, 127 bytes. */
void sprite_25ae8(void)

{
  SpriteSound *pSVar1;
  int unaff_EBP;
  
  if (*(int *)(*(int *)(unaff_EBP + 0x14) + 0xa0) != 0) {
    sound_free_sample(*(Menu **)(*(int *)(unaff_EBP + 0x14) + 0xa0));
  }
  if (DAT_00189538 == 0) {
    if (*(int *)(*(int *)(unaff_EBP + 0x14) + 0x48) != 0) {
      *(undefined4 *)(unaff_EBP + -0x80) = *(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0x48);
    }
    else {
      *(char **)(unaff_EBP + -0x80) = "hack";
    }
    pSVar1 = sounds_239d8(*(int *)(unaff_EBP + -4) + 8,*(int *)(unaff_EBP + -8) + -8, *(char **)(unaff_EBP + -0x80));
    *(SpriteSound **)(*(int *)(unaff_EBP + 0x14) + 0xa0) = pSVar1;
  }
  else {
    *(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0xa0) = 0;
  }
  *(int *)(unaff_EBP + -4) = *(int *)(unaff_EBP + -4) + *(int *)(unaff_EBP + -8);
  sprite_26193();
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x25b67, 264 bytes. */
void sprite_25b67(void)

{
  int iVar1;
  undefined4 *puVar2;
  undefined4 uVar3;
  int unaff_EBP;
  uint uVar4;
  
  if (*(int *)(*(int *)(unaff_EBP + 0x14) + 0xa0) != 0) {
    iVar1 = sounds_2232c(*(Menu **)(*(int *)(unaff_EBP + 0x14) + 0xa0));
    uVar4 = runtime_b2860(*(int *)(unaff_EBP + -0xc) + 0x10,iVar1);
    if ((int)uVar4 != 0) {
      sound_free_sample(*(Menu **)(*(int *)(unaff_EBP + 0x14) + 0xa0));
      *(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0xa0) = 0;
    }
  }
  if (DAT_00189538 == 0) {
    if (*(int *)(*(int *)(unaff_EBP + 0x14) + 0xa0) == 0) {
      puVar2 = sound_play_sample(0,*(int *)(unaff_EBP + -0xc) + 0x10, *(int *)(*(int *)(unaff_EBP + -0xc) + 9) >> 0x18,0, (*(int *)(*(int *)(unaff_EBP + -0xc) + 8) * 0x7fff) / 100);
      *(undefined4 **)(*(int *)(unaff_EBP + 0x14) + 0xa0) = puVar2;
    }
    else {
      sounds_tried_stop_null(*(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0xa0));
      uVar3 = adminmnu_get_dat_102ac4();
      sounds_play_sample(*(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0xa0),uVar3);
    }
  }
  else {
    if (*(int *)(*(int *)(unaff_EBP + 0x14) + 0xa0) != 0) {
      sound_free_sample(*(Menu **)(*(int *)(unaff_EBP + 0x14) + 0xa0));
    }
    *(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0xa0) = 0;
  }
  *(int *)(unaff_EBP + -4) = *(int *)(unaff_EBP + -4) + *(int *)(unaff_EBP + -8);
  sprite_26193();
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x25c6f, 46 bytes. */
void sprite_25c6f(void)

{
  undefined4 uVar1;
  int unaff_EBP;
  
  if (*(int *)(*(int *)(unaff_EBP + 0x14) + 0xa0) != 0) {
    uVar1 = adminmnu_get_dat_102ac4();
    sounds_play_sample(*(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0xa0),uVar1);
  }
  *(int *)(unaff_EBP + -4) = *(int *)(unaff_EBP + -4) + *(int *)(unaff_EBP + -8);
  sprite_26193();
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x25c9d, 53 bytes. */
void sprite_25c9d(void)

{
  int unaff_EBP;
  
  if (*(int *)(*(int *)(unaff_EBP + 0x14) + 0xa0) != 0) {
    sound_free_sample(*(Menu **)(*(int *)(unaff_EBP + 0x14) + 0xa0));
    *(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0xa0) = 0;
  }
  *(int *)(unaff_EBP + -4) = *(int *)(unaff_EBP + -4) + *(int *)(unaff_EBP + -8);
  sprite_26193();
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x25cd2, 36 bytes. */
void sprite_25cd2(void)

{
  int unaff_EBP;
  
  cpputils_14874(*(int *)(unaff_EBP + -4) + 8,0x100,0,0);
  *(int *)(unaff_EBP + -4) = *(int *)(unaff_EBP + -4) + *(int *)(unaff_EBP + -8);
  sprite_26193();
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x25cf6, 61 bytes. */
void sprite_25cf6(void)

{
  byte *pbVar1;
  bool bVar2;
  int unaff_EBP;
  
  bVar2 = sound_is_playing(*(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0xa0));
  if (bVar2) {
    *(int *)(*(int *)(unaff_EBP + 0x14) + 0x9c) = g_game_clock + 0x12;
    pbVar1 = (byte *)(*(int *)(unaff_EBP + 0x14) + 0x38);
    *pbVar1 = *pbVar1 | 0x20;
    sprite_26198();
    return;
  }
  *(int *)(unaff_EBP + -4) = *(int *)(unaff_EBP + -4) + *(int *)(unaff_EBP + -8);
  sprite_26193();
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x25d33, 105 bytes. */
void sprite_25d33(void)

{
  int unaff_EBP;
  
  *(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0x94) =
       *(undefined4 *)(*(int *)(unaff_EBP + -0xc) + 8);
  *(int *)(*(int *)(unaff_EBP + 0x14) + 0x88) = *(int *)(unaff_EBP + -0xc) + 0xc;
  *(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0x8c) = 0xffffffff;
  *(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0x90) = 0;
  *(int *)(*(int *)(unaff_EBP + 0x14) + 0x44) =
       *(int *)(unaff_EBP + -0xc) + *(int *)(*(int *)(unaff_EBP + 0x14) + 0x94) * 4 + 0xc;
  *(int *)(unaff_EBP + -4) =
       *(int *)(unaff_EBP + -4) + (*(int *)(*(int *)(unaff_EBP + 0x14) + 0x94) + 3) * 4;
  sprite_26193();
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x25d9c, 160 bytes. */
void sprite_25d9c(void)

{
  byte *pbVar1;
  int unaff_EBP;
  
  if ((*(unsigned *)(*(int *)(unaff_EBP + 0x14) + 0x38) & 0x10) != 0) {
    if ((*(int *)(*(int *)(unaff_EBP + 0x14) + 0x66) >> 0x10 != *(int *)(*(int *)(unaff_EBP + -0xc) + 8)) || (*(int *)(*(int *)(unaff_EBP + 0x14) + 0x68) >> 0x10 != *(int *)(*(int *)(unaff_EBP + -0xc) + 0xc))) {
      pbVar1 = (byte *)(*(int *)(unaff_EBP + 0x14) + 0x14);
      *pbVar1 = *pbVar1 | 0x1c;
    }
    *(undefined2 *)(*(int *)(unaff_EBP + 0x14) + 0x68) =
         *(undefined2 *)(*(int *)(unaff_EBP + -0xc) + 8);
    *(undefined2 *)(*(int *)(unaff_EBP + 0x14) + 0x6a) =
         *(undefined2 *)(*(int *)(unaff_EBP + -0xc) + 0xc);
  }
  else {
    if ((*(int *)(*(int *)(unaff_EBP + 0x14) + 0x4e) >> 0x10 != *(int *)(*(int *)(unaff_EBP + -0xc) + 8)) || (*(int *)(*(int *)(unaff_EBP + 0x14) + 0x50) >> 0x10 != *(int *)(*(int *)(unaff_EBP + -0xc) + 0xc))) {
      pbVar1 = (byte *)(*(int *)(unaff_EBP + 0x14) + 0x14);
      *pbVar1 = *pbVar1 | 0x1c;
    }
    *(undefined2 *)(*(int *)(unaff_EBP + 0x14) + 0x50) =
         *(undefined2 *)(*(int *)(unaff_EBP + -0xc) + 8);
    *(undefined2 *)(*(int *)(unaff_EBP + 0x14) + 0x52) =
         *(undefined2 *)(*(int *)(unaff_EBP + -0xc) + 0xc);
  }
  *(int *)(unaff_EBP + -4) = *(int *)(unaff_EBP + -4) + *(int *)(unaff_EBP + -8);
  sprite_26193();
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x25e3c, 448 bytes. */
void sprite_25e3c(void)

{
  byte *pbVar1;
  int unaff_EBP;
  
  *(undefined2 *)(*(int *)(unaff_EBP + 0x14) + 0x70) =
       *(undefined2 *)(*(int *)(unaff_EBP + -0xc) + 8);
  *(undefined2 *)(*(int *)(unaff_EBP + 0x14) + 0x72) =
       *(undefined2 *)(*(int *)(unaff_EBP + -0xc) + 0xc);
  if ((*(unsigned *)(*(int *)(unaff_EBP + 0x14) + 0x38) & 0x10) != 0) {
    *(int *)(unaff_EBP + -0x84) = *(int *)(unaff_EBP + 0x14) + 0x68;
    if ((*(unsigned *)(*(int *)(unaff_EBP + 0x14) + 0x38) & 2) != 0) {
      *(int *)(unaff_EBP + -0x88) =
           (*(int *)(*(int *)(unaff_EBP + 0x14) + 0x6e) >> 0x10) * *(int *)(*(int *)(unaff_EBP + 0x14) + 0x98) + 0x80 >> 8;
    }
    else {
      *(int *)(unaff_EBP + -0x88) = *(int *)(*(int *)(unaff_EBP + 0x14) + 0x6e) >> 0x10;
    }
    **(short **)(unaff_EBP + -0x84) =
         **(short **)(unaff_EBP + -0x84) + (short)*(undefined4 *)(unaff_EBP + -0x88);
    *(int *)(unaff_EBP + -0x8c) = *(int *)(unaff_EBP + 0x14) + 0x6a;
    if ((*(unsigned *)(*(int *)(unaff_EBP + 0x14) + 0x38) & 2) == 0) {
      *(int *)(unaff_EBP + -0x90) = *(int *)(*(int *)(unaff_EBP + 0x14) + 0x70) >> 0x10;
    }
    else {
      *(int *)(unaff_EBP + -0x90) =
           (*(int *)(*(int *)(unaff_EBP + 0x14) + 0x70) >> 0x10) * *(int *)(*(int *)(unaff_EBP + 0x14) + 0x98) + 0x80 >> 8;
    }
    **(short **)(unaff_EBP + -0x8c) =
         **(short **)(unaff_EBP + -0x8c) + (short)*(undefined4 *)(unaff_EBP + -0x90);
  }
  else {
    *(int *)(unaff_EBP + -0x94) = *(int *)(unaff_EBP + 0x14) + 0x50;
    if ((*(unsigned *)(*(int *)(unaff_EBP + 0x14) + 0x38) & 2) == 0) {
      *(int *)(unaff_EBP + -0x98) = *(int *)(*(int *)(unaff_EBP + 0x14) + 0x6e) >> 0x10;
    }
    else {
      *(int *)(unaff_EBP + -0x98) =
           (*(int *)(*(int *)(unaff_EBP + 0x14) + 0x6e) >> 0x10) * *(int *)(*(int *)(unaff_EBP + 0x14) + 0x98) + 0x80 >> 8;
    }
    **(short **)(unaff_EBP + -0x94) =
         **(short **)(unaff_EBP + -0x94) + (short)*(undefined4 *)(unaff_EBP + -0x98);
    *(int *)(unaff_EBP + -0x9c) = *(int *)(unaff_EBP + 0x14) + 0x52;
    if ((*(unsigned *)(*(int *)(unaff_EBP + 0x14) + 0x38) & 2) == 0) {
      *(int *)(unaff_EBP + -0xa0) = *(int *)(*(int *)(unaff_EBP + 0x14) + 0x70) >> 0x10;
    }
    else {
      *(int *)(unaff_EBP + -0xa0) =
           (*(int *)(*(int *)(unaff_EBP + 0x14) + 0x70) >> 0x10) * *(int *)(*(int *)(unaff_EBP + 0x14) + 0x98) + 0x80 >> 8;
    }
    **(short **)(unaff_EBP + -0x9c) =
         **(short **)(unaff_EBP + -0x9c) + (short)*(undefined4 *)(unaff_EBP + -0xa0);
  }
  pbVar1 = (byte *)(*(int *)(unaff_EBP + 0x14) + 0x14);
  *pbVar1 = *pbVar1 | 0x1c;
  *(int *)(unaff_EBP + -4) = *(int *)(unaff_EBP + -4) + *(int *)(unaff_EBP + -8);
  sprite_26193();
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x25ffc, 163 bytes. */
void sprite_25ffc(void)

{
  byte *pbVar1;
  int iVar2;
  int iVar3;
  int unaff_EBP;
  
  iVar2 = *(int *)(*(int *)(unaff_EBP + -0xc) + 8) * *(int *)(*(int *)(unaff_EBP + 0x14) + 0x98) + 0x80;
  iVar3 = iVar2 >> 0x1f;
  *(int *)(unaff_EBP + -0xa4) = (int)((iVar2 + iVar3 * -0x100) - (uint)(iVar3 << 7 < 0)) >> 8;
  iVar2 = *(int *)(*(int *)(unaff_EBP + -0xc) + 0xc) * *(int *)(*(int *)(unaff_EBP + 0x14) + 0x98) + 0x80;
  iVar3 = iVar2 >> 0x1f;
  *(int *)(unaff_EBP + -0xa8) = (int)((iVar2 + iVar3 * -0x100) - (uint)(iVar3 << 7 < 0)) >> 8;
  if ((*(unsigned *)(*(int *)(unaff_EBP + 0x14) + 0x38) & 0x10) != 0) {
    *(short *)(*(int *)(unaff_EBP + 0x14) + 0x68) = (short)*(undefined4 *)(unaff_EBP + -0xa4);
    *(short *)(*(int *)(unaff_EBP + 0x14) + 0x6a) = (short)*(undefined4 *)(unaff_EBP + -0xa8);
  }
  else {
    *(short *)(*(int *)(unaff_EBP + 0x14) + 0x50) = (short)*(undefined4 *)(unaff_EBP + -0xa4);
    *(short *)(*(int *)(unaff_EBP + 0x14) + 0x52) = (short)*(undefined4 *)(unaff_EBP + -0xa8);
  }
  pbVar1 = (byte *)(*(int *)(unaff_EBP + 0x14) + 0x14);
  *pbVar1 = *pbVar1 | 0x1c;
  *(int *)(unaff_EBP + -4) = *(int *)(unaff_EBP + -4) + *(int *)(unaff_EBP + -8);
  sprite_26193();
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x2609f, 11 bytes. */
void sprite_2609f(void)

{
  int unaff_EBP;
  
  *(int *)(unaff_EBP + -4) = *(int *)(unaff_EBP + -4) + *(int *)(unaff_EBP + -8);
  sprite_26193();
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x26180, 19 bytes. */
void sprite_26180(void)

{
  int iVar1;
  int iVar2;
  int unaff_EBP;
  int *piVar3;
  int *piVar4;
  
  iVar2 = 0x1b;
  piVar3 = (int *)(&DAT_000260ac);
  do {
    piVar4 = piVar3;
    if (iVar2 == 0) break;
    iVar2 = iVar2 + -1;
    piVar4 = piVar3 + 1;
    iVar1 = *piVar3;
    piVar3 = piVar4;
  } while (*(int *)(unaff_EBP + -0x1c) != iVar1);
                    /* WARNING: Could not recover jumptable at 0x0002618f. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (*(code *)piVar4[0x19])();
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x26193, 5 bytes. */
void sprite_26193(void)

{
  int unaff_EBP;
  
  if (*(int *)(unaff_EBP + -0x10) != 0) {
    if ((*(unsigned *)(*(int *)(unaff_EBP + 0x14) + 0x38) & 2) == 0) {
      *(int *)(unaff_EBP + -0x18) = *(int *)(*(int *)(unaff_EBP + 0x14) + 0x6e) >> 0x10;
    }
    else {
      *(int *)(unaff_EBP + -0x18) =
           (*(int *)(*(int *)(unaff_EBP + 0x14) + 0x6e) >> 0x10) * *(int *)(*(int *)(unaff_EBP + 0x14) + 0x98) + 0x80 >> 8;
    }
    **(short **)(unaff_EBP + -0x10) =
         (short)((uint)*(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0x4e) >> 0x10) - (short)*(undefined4 *)(unaff_EBP + -0x18);
    if ((*(unsigned *)(*(int *)(unaff_EBP + 0x14) + 0x38) & 2) == 0) {
      *(int *)(unaff_EBP + -0x14) = *(int *)(*(int *)(unaff_EBP + 0x14) + 0x70) >> 0x10;
    }
    else {
      *(int *)(unaff_EBP + -0x14) =
           (*(int *)(*(int *)(unaff_EBP + 0x14) + 0x70) >> 0x10) * *(int *)(*(int *)(unaff_EBP + 0x14) + 0x98) + 0x80 >> 8;
    }
    *(short *)(*(int *)(unaff_EBP + -0x10) + 2) =
         (short)((uint)*(undefined4 *)(*(int *)(unaff_EBP + 0x14) + 0x50) >> 0x10) - (short)*(undefined4 *)(unaff_EBP + -0x14);
  }
  *(undefined4 *)(unaff_EBP + -0xc) = *(undefined4 *)(unaff_EBP + -4);
  *(undefined4 *)(unaff_EBP + -8) = *(undefined4 *)(*(int *)(unaff_EBP + -0xc) + 4);
  *(undefined4 *)(unaff_EBP + -0x1c) = **(undefined4 **)(unaff_EBP + -0xc);
  sprite_26180();
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x26198, 7 bytes. */
void sprite_26198(void)

{
  return;
}
