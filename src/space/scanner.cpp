/** @file scanner.cpp */

#define NOPROTO_scanner_92b94
#define NOPROTO_scanner_dorsal_fore
#define NOPROTO_scanner_92b4e
#define NOPROTO_scanner_92fe9
#define NOPROTO_scanner_932db

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
int runtime_b0b03(...);
void scanner_92b94(void);

int runtime_b2daa(...);
int runtime_b7f00(...);
int runtime_b80bc(...);
int runtime_b81ec(...);
int runtime_b8228(...);
int runtime_b83b8(...);
int runtime_b84b8(...);
int runtime_b884c(...);
int runtime_bfbd0(...);
void scanner_dorsal_fore(void);
void scanner_92b4e(void);
uint scanner_92fe9(void);
void scanner_932db(void);

extern char * PTR_s_Chodak_Warship_00167ef0;

void scanner_chodak_warship(int param_1)

{
  float local_118;
  float local_114;
  float local_110;
  float local_10c;
  undefined1 local_108 [4];
  undefined1 local_104 [4];
  float local_100;
  float local_fc;
  uint local_f8;
  undefined1 local_f4 [52];
  uint local_c0;
  undefined1 local_bc [72];
  undefined1 local_74 [56];
  int local_3c;
  int local_38;
  int local_34;
  undefined *local_30;
  int local_2c;
  int local_28;
  uint local_24;
  undefined *local_20;
  int local_1c;
  signed char local_18;
  signed char local_14;
  
  local_2c = 0;
  local_30 = &DAT_00166434;
  if (param_1 == 0x10) {
    DAT_00211348 = 0;
  }
  else {
    awayteam_save_draw_state();
    awayteam_select_font(0);
    awayteam_set_text_colors(0xad,0);
    if (param_1 == 0) {
      local_34 = *(int *)&g_Combat_211380->field_0xc;
      local_38 = *(int *)&g_Combat_211380->field_0x4;
      local_2c = DAT_00211378;
      if (((local_34 == 0) || (DAT_00211378 == 0)) || (*(int *)(local_34 + 0x564) == 0)) {
        memset(&DAT_0021134c,0,0x21);
        memcpy(&DAT_0020f9c7,&DAT_0021134c,0x21);
        cpputils_148f8();
        return;
      }
      local_3c = *(int *)(*(int *)(local_34 + 0x564) + 0x20);
      camera_91889(local_3c,local_bc);
      scanner_92f63(local_30 + 0xa0, (Menu *)(&PTR_s_Chodak_Warship_00167ef0)[*(int *)(local_34 + 0x15) >> 0x18],0);
    }
    else {
      local_34 = *(int *)&g_Combat_211380->field_0x4;
      local_38 = *(int *)&g_Combat_211380->field_0xc;
      local_2c = DAT_00211374;
      if ((((local_34 == 0) || (DAT_00211374 == 0)) || ((*(int *)(local_34 + 0x564) == 0 || ((!!(texture_8ac6f(local_34)) || (*(int *)(local_34 + 0x24) != 0)))))) || (local_c0 = (uint)((*(unsigned *)(*(int *)&g_Combat_211380->field_0xc + 0x2a) & 0x80) != 0), local_c0 != 0)) {
        memset(&DAT_0021134c,0,0x21);
        memcpy(&DAT_0020f9c7,&DAT_0021134c,0x21);
        cpputils_148f8();
        return;
      }
      local_3c = *(int *)(*(int *)(local_34 + 0x564) + 0x20);
      camera_91aa7(local_3c,local_bc);
      local_24 = scanner_93538(local_38,local_34);
      cpputils_fill_rect(0x102,0x1a6,0x17c,0x1ae,0);
      if (((*(int *)(local_34 + 0x15) >> 0x18 != 0) && (*(int *)(local_34 + 0x15) >> 0x18 != 4))) {
        scanner_92f63(local_30 + 0xa0, (Menu *)(&PTR_s_Chodak_Warship_00167ef0)[*(int *)(local_34 + 0x15) >> 0x18],0);
      }
      else {
        if (!(DAT_00167f90)) {
          scanner_92f63(local_30 + 0xa0,(Menu *)0xfc70c,0);
        }
        else {
          scanner_92f63(local_30 + 0xa0, (Menu *)(&PTR_s_Chodak_Warship_00167ef0)[*(int *)(local_34 + 0x15) >> 0x18],0 );
        }
      }
      if ((-1 < (int)local_24) && ((int)local_24 <= 5)) {
        runtime_b0b03(local_f4,"%s");
        awayteam_33e04(0xea,0x1a6,(Menu *)local_f4);
        runtime_b0b03(local_f4,"Pwr: %3.2f MW", (double)*(int *)(local_24 * 0x9c + local_3c + 0x30) / (*(double *)&DAT_000fc72a));
        awayteam_33e04(0x140,0x1a6,(Menu *)local_f4);
        awayteam_update_span_bounds(0x102,0x1a6,0x17c,0x1ae);
      }
      local_f8 = (uint)((*(unsigned *)(*(int *)&g_Combat_211380->field_0xc + 0x2b) & 1) != 0);
      if (local_f8 != 0) {
        memset(local_74,0,0x38);
      }
    }
    if (local_38 != 0) {
      local_100 = runtime_b81ec((float *)(local_34 + 300),(float *)(local_38 + 300));
      local_fc = local_100;
      local_fc = (float)(int)ROUND(__CHP(g_x87_lost));
      runtime_b0b03(local_f4,"%d");
      scanner_92f63(local_30 + 100,(Menu *)local_f4,0xa9);
      awayteam_33e04(0x1bd,0x153,(Menu *)"Km");
      scanner_933cd(local_38,local_34,local_108,local_104);
      local_fc = runtime_b7f00(*(int *)(local_34 + 0x150));
      local_fc = (float)(int)ROUND(__CHP(g_x87_lost));
      runtime_b0b03(local_f4,"%3d");
      scanner_92f63(local_30 + 0x78,(Menu *)local_f4,0xa9);
      awayteam_33e04(0x1a5,0x18b,(Menu *)"MK");
      local_fc = runtime_b7f00(*(int *)(local_34 + 0x154));
      local_fc = (float)(int)ROUND(__CHP(g_x87_lost));
      runtime_b0b03(local_f4,"%3d");
      awayteam_33e04(0x1b8,0x18b,(Menu *)local_f4);
      local_114 = *(float *)(local_38 + 0x138) - *(float *)(local_34 + 0x138);
      local_110 = *(float *)(local_38 + 0x13c) - *(float *)(local_34 + 0x13c);
      local_10c = *(float *)(local_38 + 0x140) - *(float *)(local_34 + 0x140);
      local_118 = runtime_b8228(&local_114);
      local_fc = local_118;
      if (runtime_b884c(local_38 + 0x138,local_34 + 0x138) == 1) {
        local_118 = -local_118;
      }
      runtime_b0b03(local_f4,"%1.2f",(double)(local_118 / (float)(*(double *)&DAT_000fc758)));
      scanner_92f63(local_30 + 0x8c,(Menu *)local_f4,0xa9);
      runtime_b0b03(local_f4,"%.2f",(double)(*(float *)(local_34 + 0x194) / (float)(*(double *)&DAT_000fc758)));
      awayteam_33e04(0x1a0,0x1c3,(Menu *)&DAT_000fc752);
      awayteam_33e04(0x1af,0x1c3,(Menu *)&DAT_000fc754);
      awayteam_33e04(0x1b8,0x1c3,(Menu *)local_f4);
      awayteam_33e04(0x1cb,0x1c3,(Menu *)&DAT_000fc756);
      scanner_92cc3(*(undefined4 *)(local_34 + 0x1c));
    }
    awayteam_restore_draw_state();
    if (DAT_00211348 != local_34) {
      DAT_00211348 = local_34;
      local_28 = 1;
      memset(&DAT_0021134c,0,0x21);
    }
    else {
      local_28 = 0;
    }
    for (local_20 = (undefined *)0x0; (int)local_20 < 0xb; local_20++) {
      local_fc = (float)(int)ROUND(__CHP(g_x87_lost));
      local_14 = (*(undefined1 *)((char *)&local_fc + 0));
      local_fc = (float)(int)ROUND(__CHP(g_x87_lost));
      local_18 = (*(undefined1 *)((char *)&local_fc + 0));
      if ((*(undefined1 *)((char *)&local_fc + 0)) != '\0') {
        local_18 = (*(undefined1 *)((char *)&local_fc + 0)) + '\x1f';
      }
      if (!!(local_14)) {
        local_14 = local_14 + '\x1f';
      }
      local_1c = (int)local_20 * 3;
      if (local_18 != (&DAT_0021134c)[local_1c]) {
        (&DAT_0021134c)[local_1c] = local_18;
        local_28 = 1;
      }
      if (local_14 != (&DAT_0021134d)[local_1c]) {
        (&DAT_0021134d)[local_1c] = local_14;
        local_28 = 1;
      }
      (&DAT_0021134e)[local_1c] = 0;
    }
    if (local_28 != 0) {
      memcpy(&DAT_0020f9c7,&DAT_0021134c,0x21);
      cpputils_148f8();
    }
  }
  return;
}

extern char * PTR_s_Dorsal_Fore_00167f3c;
void scanner_dorsal_fore(void)

{
  undefined1 local_58 [52];
  int local_24;
  int local_20;
  undefined4 *local_1c;
  undefined *local_18;
  void *local_14;
  
  local_24 = *(int *)&g_Combat_211380->field_0x4;
  local_20 = *(int *)&g_Combat_211380->field_0xc;
  if ((local_24 == 0) || (local_20 == 0)) {
    *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0x3c) = 2;
    *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0x7c) = 2;
    *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0xbc) = 2;
    *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0xfc) = 2;
    *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0x13c) = 2;
    *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0x17c) = 2;
    *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0x1bc) = 2;
    *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0x1fc) = 2;
  }
  if (DAT_00167eec != 0) {
    local_1c = *(undefined4 **)(DAT_001896a8 + 0x20);
    if (local_1c[0x213] != 0) {
      *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0x3c) = 1;
    }
    if (local_1c[0x23a] != 0) {
      *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0x7c) = 1;
    }
    if (local_1c[0x261] != 0) {
      *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0xbc) = 1;
    }
    if (local_1c[0x288] != 0) {
      *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0xfc) = 1;
    }
    if (local_1c[0x2af] != 0) {
      *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0x13c) = 1;
    }
    if (local_1c[0x2d6] != 0) {
      *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0x17c) = 1;
    }
    if (local_1c[0x2fd] != 0) {
      *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0x1bc) = 1;
    }
    if (local_1c[0x324] != 0) {
      *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0x1fc) = 1;
    }
    awayteam_314cc(*(undefined4 *)(DAT_001896a4 + 0x94));
    awayteam_314cc(*(int *)(DAT_001896a4 + 0x94) + 0x40);
    awayteam_314cc(*(int *)(DAT_001896a4 + 0x94) + 0x80);
    awayteam_314cc(*(int *)(DAT_001896a4 + 0x94) + 0xc0);
    awayteam_314cc(*(int *)(DAT_001896a4 + 0x94) + 0x100);
    awayteam_314cc(*(int *)(DAT_001896a4 + 0x94) + 0x140);
    awayteam_314cc(*(int *)(DAT_001896a4 + 0x94) + 0x180);
    awayteam_314cc(*(int *)(DAT_001896a4 + 0x94) + 0x1c0);
    awayteam_315c7(*(undefined4 *)(*(int *)(DAT_00210e18 * 0x10 + DAT_001896a4 + 0x18) + 0x560));
    awayteam_315c7(*(undefined4 *)(*(int *)(DAT_00210e18 * 0x10 + DAT_001896a4 + 0x18) + 0x5b4));
    awayteam_315c7(*(undefined4 *)(*(int *)(DAT_00210e18 * 0x10 + DAT_001896a4 + 0x18) + 0x608));
  }
  if (local_20 != 0) {
    local_18 = &DAT_00166434;
    awayteam_save_draw_state();
    awayteam_select_font(0);
    awayteam_set_text_colors(0xad,0);
    if ((*(int *)&g_Combat_211380->field_0x4 != 0) && (*(int *)(*(int *)&g_Combat_211380->field_0x4 + 0x24) == 0)) {
      local_14 = (void *)scanner_92fe9();
      scanner_92f63(local_18,(Menu *)(&PTR_s_Dorsal_Fore_00167f3c)[(int)local_14],0xa9);
      local_1c = *(undefined4 **)(DAT_001896a8 + 0x20);
      runtime_b0b03(local_58,"%4.2f", (double)(int)local_1c[*(int *)(&DAT_00167f1c + (int)local_14 * 4) * 0x27 + 0xc] / (*(double *)&DAT_000fc76d));
      scanner_92f63(local_18 + 0x14,(Menu *)local_58,0xa9);
      awayteam_33e04(0x23e,0x140,(Menu *)"MW");
    }
    scanner_92ec0(local_18 + 0x28,(int)ROUND((int)(runtime_b7f00(*(int *)(local_20 + 0x154)))),0xa9);
    scanner_92ec0(local_18 + 0x3c,(int)ROUND((int)(runtime_b7f00(*(int *)(local_20 + 0x150)))),0xa9);
    runtime_b0b03(local_58,"%.2f",(double)(*(float *)(local_20 + 0x194) / (float)(*(double *)&DAT_000fc77c)));
    scanner_92f63(local_18 + 0x50,(Menu *)local_58,0xa9);
    awayteam_33e04(0x233,0x161,(Menu *)&DAT_000fc77a);
    awayteam_restore_draw_state();
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x92b4e, 70 bytes. */
void scanner_92b4e(void)

{
  DAT_00211370 = (undefined4)(_ncalloc(0x2184,0xfc799));
  memset(DAT_00211370,0,4);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x92b94, 52 bytes. */
void scanner_92b94(void)

{
  sprite_free(DAT_00211370,"..\\space\\scanner.cpp",0x3e5);
  DAT_00211370 = 0;
  return;
}

void scanner_92bc8(int param_1,undefined4 param_2)

{
  int iVar1;
  
  if (DAT_00211370 == 0) {
    scanner_92b4e();
  }
  if ((DAT_0021137c & 1 << ((byte)param_1 & 0x1f)) == 0) {
    iVar1 = DAT_00211370 + param_1 * 0x30c;
    runtime_b2daa(*(int *)(iVar1 + 0x304) * 0x33 + iVar1,param_2,0x32);
    *(int *)(iVar1 + 0x304) = *(int *)(iVar1 + 0x304) + 1;
    if (0xe < *(int *)(iVar1 + 0x304)) {
      *(int *)(iVar1 + 0x304) = *(int *)(iVar1 + 0x304) + -0xf;
    }
    if ((*(int *)(iVar1 + 0x304) == *(int *)(iVar1 + 0x308))) {
      *(int *)(iVar1 + 0x308) = *(int *)(iVar1 + 0x308) + 1;
      if ((0xe < *(int *)(iVar1 + 0x308))) {
        *(int *)(iVar1 + 0x308) = *(int *)(iVar1 + 0x308) + -0xf;
          }
    }
  }
  return;
}

void scanner_92c7f(undefined4 param_1)

{
  DAT_0021137c = DAT_0021137c | 1 << ((byte)param_1 & 0x1f);
  return;
}

void scanner_92ca0(undefined4 param_1)

{
  DAT_0021137c = DAT_0021137c & ~(1 << ((byte)param_1 & 0x1f));
  return;
}

void scanner_92cc3(int param_1)

{
  int local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  if (DAT_00211370 != 0) {
    local_1c = DAT_00211370 + param_1 * 0x30c;
    local_18 = *(int *)(local_1c + 0x308) + -1;
    local_14 = *(int *)(local_1c + 0x308) + -2;
    if (local_18 < 0) {
      local_18 = *(int *)(local_1c + 0x308) + 0xe;
    }
    if (local_14 < 0) {
      local_14 = *(int *)(local_1c + 0x308) + 0xd;
    }
    awayteam_update_span_bounds(0x82,0x1b8,0x17f,0x1da);
    cpputils_fill_rect(0x82,0x1b8,0x17f,0x1da,0);
    if (*(signed char *)(*(int *)(local_1c + 0x308) * 0x33 + local_1c) != (signed char)'\0') {
      awayteam_33e04(0x82,0x1d0,(Menu *)(*(int *)(local_1c + 0x308) * 0x33 + local_1c));
    }
    if (*(signed char *)(local_18 * 0x33 + local_1c) != (signed char)'\0') {
      awayteam_33e04(0x82,0x1c4,(Menu *)(local_18 * 0x33 + local_1c));
    }
    if (*(signed char *)(local_14 * 0x33 + local_1c) != (signed char)'\0') {
      awayteam_33e04(0x82,0x1b8,(Menu *)(local_14 * 0x33 + local_1c));
    }
    if (*(int *)(local_1c + 0x300) - g_game_clock <= 0) {
      local_20 = -(*(int *)(local_1c + 0x300) - g_game_clock);
    }
    else {
      local_20 = *(int *)(local_1c + 0x300) - g_game_clock;
    }
    if (0x8868 < local_20) {
      *(int *)(local_1c + 0x300) = g_game_clock;
    }
    if (*(int *)(local_1c + 0x300) < g_game_clock) {
      *(int *)(local_1c + 0x308) = *(int *)(local_1c + 0x308) + 1;
      if ((((*(int *)(local_1c + 0x308) == 0xf) && (*(int *)(local_1c + 0x304) == 0)) || (*(int *)(local_1c + 0x308) == *(int *)(local_1c + 0x304)))) {
        *(int *)(local_1c + 0x308) = *(int *)(local_1c + 0x308) + -1;
        if ((*(int *)(local_1c + 0x308) < 0)) {
          *(int *)(local_1c + 0x308) = *(int *)(local_1c + 0x308) + 0xf;
              }
      }
      *(int *)(local_1c + 0x300) = g_game_clock + 0x48;
      if (0xe < *(int *)(local_1c + 0x308)) {
        *(int *)(local_1c + 0x308) = *(int *)(local_1c + 0x308) + -0xf;
      }
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x92ec0, 163 bytes. */
void scanner_92ec0(int *param_1,undefined4 param_2,undefined4 param_3)

{
  runtime_b0b03(param_1[4],"%d",param_2);
  cpputils_fill_rect(*param_1 + 1,param_1[1] + 1,param_1[2],param_1[3],param_3);
  if (param_1[4] != 0) {
    awayteam_33e04(*param_1 + 1,param_1[1] + 2,(Menu *)param_1[4]);
  }
  awayteam_update_span_bounds(*param_1 + 1,param_1[1] + 2,param_1[2] + 1,param_1[3] + 2);
  return;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x14de9c.
 *  @note DOS VA 0x92f63, 134 bytes.
 *  @note Merged from the DOS and Mac builds (control flow 94% identical). Mac call -> DOS call: compat_mac_19a068 -> awayteam_update_span_bounds, inflate_1874fc -> awayteam_33e04.
 */
void scanner_92f63(int *param_1,Menu *param_2,undefined4 param_3)

{
  cpputils_fill_rect(*param_1 + 1,param_1[1] + 1,param_1[2],param_1[3],param_3);
  if (param_2 != (Menu *)0x0) {
    awayteam_33e04(*param_1 + 1,param_1[1] + 2,param_2);
  }
  awayteam_update_span_bounds(*param_1 + 1,param_1[1] + 2,param_1[2] + 1,param_1[3] + 2);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x92fe9, 721 bytes. */
uint scanner_92fe9(void)

{
  int local_1c;
  undefined4 local_18;
  uint uVar1;
  
  local_1c = 0;
  local_18 = 0;
  if (*(int *)&g_Combat_211380->field_0x4 != 0) {
    local_1c = *(int *)&g_Combat_211380->field_0x4 + 300;
  }
  if (*(int *)&g_Combat_211380->field_0xc != 0) {
    local_18 = *(undefined4 *)&g_Combat_211380->field_0xc;
  }
  uVar1 = texture_8aac1(local_18,local_1c);
  if (DAT_00167ee8 != uVar1) {
    mono_print("<%d>\n",uVar1);
  }
  DAT_00167ee8 = uVar1;
  *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0x3c) = 2;
  *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0x7c) = 2;
  *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0xbc) = 2;
  *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0xfc) = 2;
  *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0x13c) = 2;
  *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0x17c) = 2;
  *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0x1bc) = 2;
  *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0x1fc) = 2;
  switch(uVar1) {
  case 0:
    *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0x3c) = 0;
    *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0xbc) = 0;
    *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0x1bc) = 0;
    break;
  case 1:
    *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0x7c) = 0;
    *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0xbc) = 0;
    *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0x1bc) = 0;
    break;
  case 2:
    *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0x13c) = 0;
    break;
  case 3:
  case 5:
    *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0x7c) = 0;
    *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0xfc) = 0;
    *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0x1fc) = 0;
    break;
  case 4:
    *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0x17c) = 0;
    break;
  case 6:
    *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0x3c) = 0;
    *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0xfc) = 0;
    *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0x1fc) = 0;
    break;
  case 7:
    *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0x7c) = 0;
    *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0xfc) = 0;
    *(undefined4 *)(*(int *)(DAT_001896a4 + 0x94) + 0x1fc) = 0;
  }
  return uVar1;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x932db, 242 bytes. */
void scanner_932db(void)

{
  byte *pbVar1;
  byte local_120 [256];
  int local_20;
  byte *local_1c;
  byte *local_18;
  uint local_14;
  
  for (local_14 = 0; local_14 < *(uint *)g_Combat_211380; local_14++) {
    local_20 = *(int *)(&g_Combat_211380->field_0x10 + local_14 * 4);
    if (*(int *)(local_20 + 0x14) != 0) {
      strcpy((char *)local_120,*(char **)(local_20 + 0x14));
      local_1c = local_120;
      while( true ) {
        local_18 = (byte *)(runtime_bfbd0(local_1c,"\\n"));
        if (local_18 == (byte *)0x0) break;
        pbVar1 = local_18 + 1;
        *local_18 = 0;
        local_18 = local_18 + 2;
        *pbVar1 = 0;
        if (*local_1c != 0) {
          scanner_92bc8(*(undefined4 *)(local_20 + 0x1c),local_1c);
        }
        while (*local_18 == 0x20) {
          *local_18 = 0;
          local_18++;
        }
        local_1c = local_18;
      }
      if (*local_1c != 0) {
        scanner_92bc8(*(undefined4 *)(local_20 + 0x1c),local_1c);
      }
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x933cd, 351 bytes. */
void scanner_933cd(int param_1,int param_2,int *param_3,int *param_4)

{
  int iVar1;
  undefined1 local_78 [12];
  float local_6c;
  float local_68;
  float local_64;
  undefined1 local_60 [48];
  float local_30 [3];
  float local_24;
  float local_20;
  float local_1c;
  
  local_24 = *(float *)(param_2 + 300) - *(float *)(param_1 + 300);
  local_20 = *(float *)(param_1 + 0x134) - *(float *)(param_2 + 0x134);
  local_30[0] = *(float *)(param_2 + 0x130) - *(float *)(param_1 + 0x130);
  local_30[1] = 0.0;
  local_30[2] = -local_24;
  local_1c = local_30[0];
  runtime_b83b8(*(undefined4 *)(param_1 + 0x150),*(undefined4 *)(param_1 + 0x154), *(undefined4 *)(param_1 + 0x158),local_60);
  runtime_b84b8(&local_6c,&local_24,local_60);
  runtime_b84b8(local_78,local_30,local_60);
  local_24 = local_6c;
  local_1c = local_64;
  local_20 = 0.0;
  iVar1 = runtime_b80bc(local_6c,local_64);
  *param_3 = iVar1;
  if (0x2000 < *param_3) {
    *param_3 = *param_3 + -0x4000;
  }
  if (*param_3 < 0) {
    *param_3 = *param_3 + 0x4000;
  }
  iVar1 = runtime_b80bc(-local_68,runtime_b8228(&local_24));
  *param_4 = iVar1;
  if (0x2000 < *param_4) {
    *param_4 = *param_4 + -0x4000;
  }
  if (*param_4 < 0) {
    *param_4 = *param_4 + 0x4000;
  }
  return;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x14e478.
 *  @note DOS VA 0x93538, 150 bytes. */
uint scanner_93538(undefined4 param_1,int param_2)

{
  uint local_18;
  
  local_18 = texture_8aac1(param_1,param_2 + 300);
  if (((int)local_18 < 0) || (7 < (int)local_18)) {
    local_18 = 0;
  }
  else {
    switch(local_18) {
    case 0:
    case 1:
    case 2:
      break;
    case 3:
      local_18 = 2;
      break;
    case 4:
    case 5:
      local_18 = 3;
      break;
    case 6:
      local_18 = 4;
      break;
    case 7:
      local_18 = 5;
      break;
    default:
      local_18 = 0;
    }
  }
  return local_18;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x935f0, 82 bytes. */
undefined4 scanner_935f0(undefined4 param_1,int param_2)

{
  undefined4 uStack_18;
  uint local_14;
  
  local_14 = texture_8aac1(param_1,param_2 + 300);
  if (((int)local_14 < 0) || (7 < (int)local_14)) {
    uStack_18 = 0;
  }
  else {
    uStack_18 = *(undefined4 *)(&DAT_00167f1c + local_14 * 4);
  }
  return uStack_18;
}
