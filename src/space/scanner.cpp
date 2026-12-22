/** @file scanner.cpp */

#define NOPROTO_scanner_set_flag
#define NOPROTO_scanner_clear_flag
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

/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] Was Ghidra DAT_001896a4 (DOS 0x1896a4). */
#define g_space_env_ptr (DAT_001896a4)

/** Current ship object compared against in the damage_* routines. [asm] Was Ghidra DAT_001896a8 (DOS 0x1896a8). */
#define g_player_ship (DAT_001896a8)

/** Set to 3 during space initialisation. [inf] Was Ghidra DAT_00210e18 (DOS 0x210e18). */
#define g_space_init_mode (DAT_00210e18)

/** Non-zero while ship explosions need updating. [inf] Was Ghidra DAT_00167f90 (DOS 0x167f90). */
#define g_ship_explosion_active (DAT_00167f90)

/** Scanner row/entry table used by scanner_chodak_warship and scanner_dorsal_fore. [inf] Was Ghidra DAT_00166434 (DOS 0x166434). */
#define g_scanner_row_table (DAT_00166434)

/** Currently displayed scanner target (cleared when it changes). [inf] Was Ghidra DAT_00211348 (DOS 0x211348). */
#define g_scanner_target (DAT_00211348)

/** Scanner ship pointer A (texture/AI info tested before drawing). [inf] Was Ghidra DAT_00211378 (DOS 0x211378). */
#define g_scanner_ship_a (DAT_00211378)

/** 0x21-byte scanner line buffer (current). [inf] Was Ghidra DAT_0021134c (DOS 0x21134c). */
#define g_scanner_line_cur (DAT_0021134c)

/** 0x21-byte scanner line buffer (previous copy). [inf] Was Ghidra DAT_0020f9c7 (DOS 0x20f9c7). */
#define g_scanner_line_prev (DAT_0020f9c7)

/** Scanner ship pointer B. [inf] Was Ghidra DAT_00211374 (DOS 0x211374). */
#define g_scanner_ship_b (DAT_00211374)

/** Double divisor in the 'Pwr: %3.2f MW' readout. [inf] Was Ghidra DAT_000fc72a (DOS 0xfc72a). */
#define g_scanner_power_divisor (DAT_000fc72a)

/** Double divisor in the '%1.2f' readouts. [inf] Was Ghidra DAT_000fc758 (DOS 0xfc758). */
#define g_scanner_unit_divisor (DAT_000fc758)

/** Label text drawn at (0x1a0,0x1c3). [inf] Was Ghidra DAT_000fc752 (DOS 0xfc752). */
#define g_scanner_label_a (DAT_000fc752)

/** Label text drawn at (0x1af,0x1c3). [inf] Was Ghidra DAT_000fc754 (DOS 0xfc754). */
#define g_scanner_label_b (DAT_000fc754)

/** Label text drawn at (0x1cb,0x1c3). [inf] Was Ghidra DAT_000fc756 (DOS 0xfc756). */
#define g_scanner_label_c (DAT_000fc756)

/** Per-row cached value A (compared before redrawing). [inf] Was Ghidra DAT_0021134d (DOS 0x21134d). */
#define g_scanner_cache_a (DAT_0021134d)

/** Per-row cached value B (cleared on redraw). [inf] Was Ghidra DAT_0021134e (DOS 0x21134e). */
#define g_scanner_cache_b (DAT_0021134e)

/** Non-zero when the dorsal/fore scanner is active. [inf] Was Ghidra DAT_00167eec (DOS 0x167eec). */
#define g_scanner_dorsal_active (DAT_00167eec)

/** Table of scanner grid cell indices (dword per cell). [dec] Was Ghidra DAT_00167f1c (DOS 0x167f1c). */
#define g_scanner_grid_cells (DAT_00167f1c)

/** Divisor in the '%4.2f' dorsal readout. [inf] Was Ghidra DAT_000fc76d (DOS 0xfc76d). */
#define g_scanner_dorsal_divisor (DAT_000fc76d)

/** Double divisor in the '%.2f' dorsal readout. [inf] Was Ghidra DAT_000fc77c (DOS 0xfc77c). */
#define g_scanner_dorsal_unit_divisor (DAT_000fc77c)

/** Label drawn at (0x233,0x161) in the dorsal view. [inf] Was Ghidra DAT_000fc77a (DOS 0xfc77a). */
#define g_scanner_dorsal_label (DAT_000fc77a)

/** Message queue buffer ('MsgQ', 0x2184 bytes). [dec] Was Ghidra DAT_00211370 (DOS 0x211370). */
#define g_scanner_msg_queue (DAT_00211370)

/** Bit set of scanner flags (scanner_set_flag / scanner_clear_flag). [dec] Was Ghidra DAT_0021137c (DOS 0x21137c). */
#define g_scanner_flags (DAT_0021137c)

/** Last value shown by scanner_92fe9 (change detection). [inf] Was Ghidra DAT_00167ee8 (DOS 0x167ee8). */
#define g_scanner_last_value (DAT_00167ee8)
int runtime_b0b03(...);
void scanner_92b94(void);

int runtime_b2daa(...);
int runtime_b7f00(...);
int runtime_b80bc(float x, float y);
int runtime_b81ec(...);
float runtime_b8228(float *v);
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
  local_30 = &g_scanner_row_table;
  if (param_1 == 0x10) {
    g_scanner_target = 0;
  }
  else {
    awayteam_save_draw_state();
    awayteam_select_font(0);
    awayteam_set_text_colors(0xad,0);
    if (param_1 == 0) {
      local_34 = *(int *)&g_Combat_211380->field_0xc;
      local_38 = *(int *)&g_Combat_211380->field_0x4;
      local_2c = g_scanner_ship_a;
      if (((local_34 == 0) || (g_scanner_ship_a == 0)) || (*(int *)(local_34 + 0x564) == 0)) {
        memset(&g_scanner_line_cur,0,0x21);
        memcpy(&g_scanner_line_prev,&g_scanner_line_cur,0x21);
        cpputils_show_palette();
        return;
      }
      local_3c = *(int *)(*(int *)(local_34 + 0x564) + 0x20);
      camera_target_system_gauges(local_3c,local_bc);
      scanner_92f63(local_30 + 0xa0, (Menu *)(&PTR_s_Chodak_Warship_00167ef0)[*(int *)(local_34 + 0x15) >> 0x18],0);
    }
    else {
      local_34 = *(int *)&g_Combat_211380->field_0x4;
      local_38 = *(int *)&g_Combat_211380->field_0xc;
      local_2c = g_scanner_ship_b;
      if ((((local_34 == 0) || (g_scanner_ship_b == 0)) || ((*(int *)(local_34 + 0x564) == 0 || ((!!(texture_8ac6f(local_34)) || (*(int *)(local_34 + 0x24) != 0)))))) || (local_c0 = (uint)((*(unsigned *)(*(int *)&g_Combat_211380->field_0xc + 0x2a) & 0x80) != 0), local_c0 != 0)) {
        memset(&g_scanner_line_cur,0,0x21);
        memcpy(&g_scanner_line_prev,&g_scanner_line_cur,0x21);
        cpputils_show_palette();
        return;
      }
      local_3c = *(int *)(*(int *)(local_34 + 0x564) + 0x20);
      camera_own_system_gauges(local_3c,local_bc);
      local_24 = scanner_grid_cell_class(local_38,local_34);
      cpputils_fill_rect(0x102,0x1a6,0x17c,0x1ae,0);
      if (((*(int *)(local_34 + 0x15) >> 0x18 != 0) && (*(int *)(local_34 + 0x15) >> 0x18 != 4))) {
        scanner_92f63(local_30 + 0xa0, (Menu *)(&PTR_s_Chodak_Warship_00167ef0)[*(int *)(local_34 + 0x15) >> 0x18],0);
      }
      else {
        if (!(g_ship_explosion_active)) {
          scanner_92f63(local_30 + 0xa0,(Menu *)0xfc70c,0);
        }
        else {
          scanner_92f63(local_30 + 0xa0, (Menu *)(&PTR_s_Chodak_Warship_00167ef0)[*(int *)(local_34 + 0x15) >> 0x18],0 );
        }
      }
      if ((-1 < (int)local_24) && ((int)local_24 <= 5)) {
        runtime_b0b03(local_f4,"%s",(char *)(local_24 * 0x9c + local_3c));  /* the unit name [asm] 0x9216d */
        screen_draw_text_alias(0xea,0x1a6,(Menu *)local_f4);
        runtime_b0b03(local_f4,"Pwr: %3.2f MW", (double)*(int *)(local_24 * 0x9c + local_3c + 0x30) / (*(double *)&g_scanner_power_divisor));
        screen_draw_text_alias(0x140,0x1a6,(Menu *)local_f4);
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
      runtime_b0b03(local_f4,"%d",(int)(local_fc * 27.0f));  /* range in km [asm] 0x92276 */
      scanner_92f63(local_30 + 100,(Menu *)local_f4,0xa9);
      screen_draw_text_alias(0x1bd,0x153,(Menu *)"Km");
      scanner_bearing_to_ship(local_38,local_34,local_108,local_104);
      local_fc = runtime_b7f00(*(int *)(local_34 + 0x150));
      runtime_b0b03(local_f4,"%3d",(int)local_fc);  /* [asm] 0x92327 */
      scanner_92f63(local_30 + 0x78,(Menu *)local_f4,0xa9);
      screen_draw_text_alias(0x1a5,0x18b,(Menu *)"MK");
      local_fc = runtime_b7f00(*(int *)(local_34 + 0x154));
      runtime_b0b03(local_f4,"%3d",(int)local_fc);  /* [asm] 0x9239d */
      screen_draw_text_alias(0x1b8,0x18b,(Menu *)local_f4);
      local_114 = *(float *)(local_38 + 0x138) - *(float *)(local_34 + 0x138);
      local_110 = *(float *)(local_38 + 0x13c) - *(float *)(local_34 + 0x13c);
      local_10c = *(float *)(local_38 + 0x140) - *(float *)(local_34 + 0x140);
      local_118 = runtime_b8228(&local_114);
      local_fc = local_118;
      if (runtime_b884c(local_38 + 0x138,local_34 + 0x138) == 1) {
        local_118 = -local_118;
      }
      runtime_b0b03(local_f4,"%1.2f",(double)(local_118 / (float)(*(double *)&g_scanner_unit_divisor)));
      scanner_92f63(local_30 + 0x8c,(Menu *)local_f4,0xa9);
      runtime_b0b03(local_f4,"%.2f",(double)(*(float *)(local_34 + 0x194) / (float)(*(double *)&g_scanner_unit_divisor)));
      screen_draw_text_alias(0x1a0,0x1c3,(Menu *)&g_scanner_label_a);
      screen_draw_text_alias(0x1af,0x1c3,(Menu *)&g_scanner_label_b);
      screen_draw_text_alias(0x1b8,0x1c3,(Menu *)local_f4);
      screen_draw_text_alias(0x1cb,0x1c3,(Menu *)&g_scanner_label_c);
      scanner_92cc3(*(undefined4 *)(local_34 + 0x1c));
    }
    awayteam_restore_draw_state();
    if (g_scanner_target != local_34) {
      g_scanner_target = local_34;
      local_28 = 1;
      memset(&g_scanner_line_cur,0,0x21);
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
      if (local_18 != (&g_scanner_line_cur)[local_1c]) {
        (&g_scanner_line_cur)[local_1c] = local_18;
        local_28 = 1;
      }
      if (local_14 != (&g_scanner_cache_a)[local_1c]) {
        (&g_scanner_cache_a)[local_1c] = local_14;
        local_28 = 1;
      }
      (&g_scanner_cache_b)[local_1c] = 0;
    }
    if (local_28 != 0) {
      memcpy(&g_scanner_line_prev,&g_scanner_line_cur,0x21);
      cpputils_show_palette();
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
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x3c) = 2;
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x7c) = 2;
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0xbc) = 2;
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0xfc) = 2;
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x13c) = 2;
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x17c) = 2;
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x1bc) = 2;
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x1fc) = 2;
  }
  if (g_scanner_dorsal_active != 0) {
    local_1c = *(undefined4 **)(g_player_ship + 0x20);
    if (local_1c[0x213] != 0) {
      *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x3c) = 1;
    }
    if (local_1c[0x23a] != 0) {
      *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x7c) = 1;
    }
    if (local_1c[0x261] != 0) {
      *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0xbc) = 1;
    }
    if (local_1c[0x288] != 0) {
      *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0xfc) = 1;
    }
    if (local_1c[0x2af] != 0) {
      *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x13c) = 1;
    }
    if (local_1c[0x2d6] != 0) {
      *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x17c) = 1;
    }
    if (local_1c[0x2fd] != 0) {
      *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x1bc) = 1;
    }
    if (local_1c[0x324] != 0) {
      *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x1fc) = 1;
    }
    awayteam_draw_animated_image(*(undefined4 *)(g_space_env_ptr + 0x94));
    awayteam_draw_animated_image(*(int *)(g_space_env_ptr + 0x94) + 0x40);
    awayteam_draw_animated_image(*(int *)(g_space_env_ptr + 0x94) + 0x80);
    awayteam_draw_animated_image(*(int *)(g_space_env_ptr + 0x94) + 0xc0);
    awayteam_draw_animated_image(*(int *)(g_space_env_ptr + 0x94) + 0x100);
    awayteam_draw_animated_image(*(int *)(g_space_env_ptr + 0x94) + 0x140);
    awayteam_draw_animated_image(*(int *)(g_space_env_ptr + 0x94) + 0x180);
    awayteam_draw_animated_image(*(int *)(g_space_env_ptr + 0x94) + 0x1c0);
    panel_button_draw(*(undefined4 *)(*(int *)(g_space_init_mode * 0x10 + g_space_env_ptr + 0x18) + 0x560));
    panel_button_draw(*(undefined4 *)(*(int *)(g_space_init_mode * 0x10 + g_space_env_ptr + 0x18) + 0x5b4));
    panel_button_draw(*(undefined4 * )(*(int * )((g_space_env_ptr + 0x18) + g_space_init_mode * 0x10) + 0x608));
  }
  if (local_20 != 0) {
    local_18 = &g_scanner_row_table;
    awayteam_save_draw_state();
    awayteam_select_font(0);
    awayteam_set_text_colors(0xad,0);
    if ((*(int *)&g_Combat_211380->field_0x4 != 0) && (*(int *)(*(int *)&g_Combat_211380->field_0x4 + 0x24) == 0)) {
      local_14 = (void *)scanner_92fe9();
      scanner_92f63(local_18,(Menu *)(&PTR_s_Dorsal_Fore_00167f3c)[(int)local_14],0xa9);
      local_1c = *(undefined4 **)(g_player_ship + 0x20);
      runtime_b0b03(local_58,"%4.2f", (double)(int)local_1c[*(int *)(&g_scanner_grid_cells + (int)local_14 * 4) * 0x27 + 0xc] / (*(double *)&g_scanner_dorsal_divisor));
      scanner_92f63(local_18 + 0x14,(Menu *)local_58,0xa9);
      screen_draw_text_alias(0x23e,0x140,(Menu *)"MW");
    }
    scanner_92ec0(local_18 + 0x28,(int)ROUND((int)(runtime_b7f00(*(int *)(local_20 + 0x154)))),0xa9);
    scanner_92ec0(local_18 + 0x3c,(int)ROUND((int)(runtime_b7f00(*(int *)(local_20 + 0x150)))),0xa9);
    runtime_b0b03(local_58,"%.2f",(double)(*(float *)(local_20 + 0x194) / (float)(*(double *)&g_scanner_dorsal_unit_divisor)));
    scanner_92f63(local_18 + 0x50,(Menu *)local_58,0xa9);
    screen_draw_text_alias(0x233,0x161,(Menu *)&g_scanner_dorsal_label);
    awayteam_restore_draw_state();
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x92b4e, 70 bytes. */
void scanner_92b4e(void)

{
  g_scanner_msg_queue = (undefined4)(_ncalloc(0x2184,"MsgQ","..\\space\\scanner.cpp",0x3d6));
  memset(g_scanner_msg_queue,0,4);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x92b94, 52 bytes. */
void scanner_92b94(void)

{
  sprite_free(g_scanner_msg_queue,"..\\space\\scanner.cpp",0x3e5);
  g_scanner_msg_queue = 0;
  return;
}

void scanner_92bc8(int param_1,undefined4 param_2)

{
  int iVar1;

  if (g_scanner_msg_queue == 0) {
    scanner_92b4e();
  }
  if ((g_scanner_flags & 1 << ((byte)param_1 & 0x1f)) == 0) {
    iVar1 = g_scanner_msg_queue + param_1 * 0x30c;
    runtime_b2daa(*(int *)(iVar1 + 0x304) * 0x33 + iVar1,param_2,0x32);
    *(int * )(0x304 + iVar1) = *(int * )(0x304 + iVar1) + 1;
    if (*(int * )(iVar1 + 0x304) >= 15) {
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

void scanner_set_flag(int param_1)

{
  *(uint *)&g_scanner_flags |= 1 << param_1;
}

void scanner_clear_flag(int param_1)

{
  *(uint *)&g_scanner_flags &= ~(1 << param_1);
}

void scanner_92cc3(int param_1)

{
  int local_20;
  int local_1c;
  int local_18;
  int local_14;

  if (g_scanner_msg_queue != 0) {
    local_1c = g_scanner_msg_queue + param_1 * 0x30c;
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
      screen_draw_text_alias(0x82,0x1d0,(Menu *)(*(int *)(local_1c + 0x308) * 0x33 + local_1c));
    }
    if (*(signed char *)(local_18 * 0x33 + local_1c) != (signed char)'\0') {
      screen_draw_text_alias(0x82,0x1c4,(Menu *)(local_18 * 0x33 + local_1c));
    }
    if (*(signed char *)(local_14 * 0x33 + local_1c) != (signed char)'\0') {
      screen_draw_text_alias(0x82,0x1b8,(Menu *)(local_14 * 0x33 + local_1c));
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
    if (g_game_clock > *(int * )(local_1c + 0x300)) {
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
    screen_draw_text_alias(*param_1 + 1,param_1[1] + 2,(Menu *)param_1[4]);
  }
  awayteam_update_span_bounds(*param_1 + 1,param_1[1] + 2,param_1[2] + 1,param_1[3] + 2);
  return;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x14de9c.
 *  @note DOS VA 0x92f63, 134 bytes.
 *  @note Merged from the DOS and Mac builds (control flow 94% identical). Mac call -> DOS call: compat_mac_19a068 -> awayteam_update_span_bounds, inflate_1874fc -> screen_draw_text_alias.
 */
void scanner_92f63(int *param_1,Menu *param_2,undefined4 param_3)

{
  cpputils_fill_rect(*param_1 + 1,param_1[1] + 1,param_1[2],param_1[3],param_3);
  if (param_2 != (Menu *)0x0) {
    screen_draw_text_alias(*param_1 + 1,param_1[1] + 2,param_2);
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
  uVar1 = 0;
  if (*(int *)&g_Combat_211380->field_0x4 != 0) {
    local_1c = *(int *)&g_Combat_211380->field_0x4 + 300;
  }
  if (*(int *)&g_Combat_211380->field_0xc != 0) {
    local_18 = *(undefined4 *)&g_Combat_211380->field_0xc;
  }
  uVar1 = texture_8aac1(local_18,local_1c);
  if (g_scanner_last_value != uVar1) {
    mono_print("<%d>\n",uVar1);
  }
  g_scanner_last_value = uVar1;
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x3c) = 2;
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x7c) = 2;
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0xbc) = 2;
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0xfc) = 2;
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x13c) = 2;
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x17c) = 2;
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x1bc) = 2;
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x1fc) = 2;
  switch(uVar1) {
  case 0:
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x3c) = 0;
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0xbc) = 0;
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x1bc) = 0;
    break;
  case 1:
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x7c) = 0;
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0xbc) = 0;
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x1bc) = 0;
    break;
  case 2:
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x13c) = 0;
    break;
  case 3:
  case 5:
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x7c) = 0;
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0xfc) = 0;
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x1fc) = 0;
    break;
  case 4:
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x17c) = 0;
    break;
  case 6:
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x3c) = 0;
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0xfc) = 0;
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x1fc) = 0;
    break;
  case 7:
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x7c) = 0;
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0xfc) = 0;
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x1fc) = 0;
    break;
  }
  return uVar1;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x932db, 242 bytes. */
void scanner_932db(void)

{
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
      while ( true ) {
        local_18 = (byte *)(runtime_bfbd0(local_1c,"\\n"));
        if (local_18 == (byte *)0x0) {
          break;
        }
        byte * pbVar1 = local_18 + 1;
        *local_18 = 0;
        local_18 = local_18 + 2;
        *pbVar1 = 0;
        if (*local_1c) {
          scanner_92bc8(*(undefined4 *)(local_20 + 0x1c),local_1c);
        }
        while (*local_18 == 0x20) {
          *local_18 = 0;
          local_18 = local_18 + 1;
        }
        local_1c = local_18;
      }
      if (*local_1c) {
        scanner_92bc8(*(undefined4 *)(local_20 + 0x1c),local_1c);
      }
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x933cd, 351 bytes. */
void scanner_bearing_to_ship(int param_1,int param_2,int *param_3,int *param_4)

{
  float r2[3];
  float r1[3];
  float m[12];
  float b[3];
  float a[3];
  float *pos2;
  float *pos1;

  pos1 = (float *)(param_1 + 300);
  pos2 = (float *)(param_2 + 300);
  a[0] = pos2[0] - pos1[0];
  a[1] = pos1[2] - pos2[2];
  a[2] = pos2[1] - pos1[1];
  b[0] = a[2];
  b[1] = 0.0;
  b[2] = -a[0];
  runtime_b83b8(*(undefined4 *)((char *)pos1 + 0x24),*(undefined4 *)((char *)pos1 + 0x28),*(undefined4 *)((char *)pos1 + 0x2c),m);
  runtime_b84b8(r1,a,m);
  runtime_b84b8(r2,b,m);
  a[0] = r1[0];
  a[2] = r1[2];
  a[1] = 0.0;
  *param_3 = runtime_b80bc(r1[0],r1[2]);
  if (0x2000 < *param_3) {
    *param_3 = *param_3 + -0x4000;
  }
  if (*param_3 < 0) {
    *param_3 = *param_3 + 0x4000;
  }
  *param_4 = runtime_b80bc(-r1[1],runtime_b8228(a));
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
uint scanner_grid_cell_class(undefined4 param_1,int param_2)

{
  int idx;

  idx = texture_8aac1(param_1,param_2 + 300);
  if ((idx < 0) || (7 < idx)) {
    return 0;
  }
  switch (idx) {
  case 0:
  case 1:
  case 2:
    return idx;
  case 3:
    return 2;
  case 4:
  case 5:
    return 3;
  case 6:
    return 4;
  case 7:
    return 5;
  }
  return 0;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x935f0, 82 bytes. */
undefined4 scanner_grid_cell_value(undefined4 param_1,int param_2)

{
  int idx;

  idx = texture_8aac1(param_1,param_2 + 300);
  if ((idx < 0) || (7 < idx)) {
    return 0;
  }
  return *(undefined4 *)(&g_scanner_grid_cells + idx * 4);
}
