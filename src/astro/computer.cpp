/** @file computer.cpp */

#define NOPROTO_computer_54d8c
#define NOPROTO_computer_54eea
#define NOPROTO_computer_54f1d
#define NOPROTO_computer_54f7d
#define NOPROTO_computer_556ba
#define NOPROTO_computer_54dbf
#define NOPROTO_computer_54fe3
#define NOPROTO_computer_5508e
#define NOPROTO_computer_select_database_entry
#define NOPROTO_computer_55656
#define NOPROTO_computer_5707d
#define NOPROTO_computer_set_entry_hidden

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

/** Main screen window record pumped by newwins_run_window_events (boot legal screen, energize effect, ...). [inf] Was Ghidra DAT_0018aa44 (DOS 0x18aa44). */
#define g_main_window (DAT_0018aa44)

/** Sprite list/manager passed to sprite_update_all. [inf] Was Ghidra DAT_0020fa10 (DOS 0x20fa10). */
#define g_sprite_list (DAT_0020fa10)

/** Current ship object compared against in the damage_* routines. [asm] Was Ghidra DAT_001896a8 (DOS 0x1896a8). */
#define g_player_ship (DAT_001896a8)

/** Value copied into the space environment record at +4 of its sub-record (index 0x29). [inf] Was Ghidra DAT_00210924 (DOS 0x210924). */
#define g_space_env_a (DAT_00210924)

/** Value copied into the sub-record at +8. [inf] Was Ghidra DAT_00210930 (DOS 0x210930). */
#define g_space_env_b (DAT_00210930)

/** Value copied into the sub-record at +0xc. [inf] Was Ghidra DAT_0021092c (DOS 0x21092c). */
#define g_space_env_c (DAT_0021092c)

/** Menu entry record currently highlighted on the computer screen (flag byte +0x14). [inf] Was Ghidra DAT_002107dc (DOS 0x2107dc). */
#define g_computer_hilite_entry (DAT_002107dc)

/** Set to 1 once computer_556ba has initialised the screen. [inf] Was Ghidra DAT_002107b8 (DOS 0x2107b8). */
#define g_computer_init_done (DAT_002107b8)

/** Table of ushort-indexed entry ids (high word of each dword) hidden/shown by computer_set_entry_hidden. [inf] Was Ghidra DAT_0015a1f6 (DOS 0x15a1f6). */
#define g_computer_entry_ids (DAT_0015a1f6)

/** Computer index table, stride 0xc: field +4 (id lookup). [inf] Was Ghidra DAT_0015a290 (DOS 0x15a290). */
#define g_computer_index_table_b (DAT_0015a290)

/** Computer index table, stride 0xc: field +0 (value lookup). [inf] Was Ghidra DAT_0015a28c (DOS 0x15a28c). */
#define g_computer_index_table_a (DAT_0015a28c)

/** Rectangle field written by computer_54dbf (starts at 0x210340; this is +2). [inf] Was Ghidra DAT_00210342 (DOS 0x210342). */
#define g_computer_rect_x0 (DAT_00210342)

/** Rectangle field written by computer_54dbf. [inf] Was Ghidra DAT_00210346 (DOS 0x210346). */
#define g_computer_rect_y0 (DAT_00210346)

/** Rectangle field written by computer_54dbf (word pair at +0 and +2). [inf] Was Ghidra DAT_00210348 (DOS 0x210348). */
#define g_computer_rect_x1 (DAT_00210348)

/** Rectangle field written by computer_54dbf. [inf] Was Ghidra DAT_0021034c (DOS 0x21034c). */
#define g_computer_rect_y1 (DAT_0021034c)

/** Non-zero once the computer rectangle has been set. [inf] Was Ghidra DAT_00210350 (DOS 0x210350). */
#define g_computer_rect_valid (DAT_00210350)

/** Menu button record A (flags at +0x14/+0x15) toggled by the computer screen. [inf] Was Ghidra DAT_002107e8 (DOS 0x2107e8). */
#define g_computer_button_a (DAT_002107e8)

/** Menu button record B. [inf] Was Ghidra DAT_002107ec (DOS 0x2107ec). */
#define g_computer_button_b (DAT_002107ec)

/** Menu button record C (set in computer_5524d/56172). [inf] Was Ghidra DAT_002107e0 (DOS 0x2107e0). */
#define g_computer_button_c (DAT_002107e0)

/** Menu button record D. [inf] Was Ghidra DAT_002107e4 (DOS 0x2107e4). */
#define g_computer_button_d (DAT_002107e4)

/** Rectangle record passed to awayteam_35064 in computer_56172. [inf] Was Ghidra DAT_0015a1e8 (DOS 0x15a1e8). */
#define g_computer_rect_table (DAT_0015a1e8)
undefined4 computer_54d8c(void);
undefined4 computer_54eea(void);
undefined4 computer_54f1d(void);
undefined4 computer_54f7d(void);
undefined4 computer_556ba(void);

int crt_rand(...);
int runtime_b0dcd(...);
int runtime_b1123(...);
int runtime_b1b79(...);
int runtime_b2daa(...);
int runtime_b55b8(...);
undefined4 computer_54dbf(void);
undefined4 computer_54fe3(void);
undefined4 computer_5508e(void);
undefined4 computer_select_database_entry(int param_1,int param_2);
undefined4 computer_55656(void);
void computer_5707d(int param_1,undefined4 param_2,undefined4 param_3);
void computer_set_entry_hidden(int computer,undefined4 entry_id,char hidden);

/** @brief (not yet identified)
 *  @note DOS VA 0x54d35, 87 bytes. */
int computer_54d35(int param_1)

{
  undefined1 local_18 [4];
  Menu *local_14;
  
  local_14 = (Menu *)resmgr_2160c("COMPSTAT",(SCRIPT *)local_18);
  memcpy((void *)(param_1 + 300),local_14,0x21c);
  resmgr_free(local_14);
  return param_1;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x54d8c, 51 bytes. */
undefined4 computer_54d8c(void)

{
  
  sounds_play_sample(*(undefined4 *)(DAT_002107d8 + 0x20),adminmnu_get_dat_102ac4());
  return 1;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x54eea, 51 bytes. */
undefined4 computer_54eea(void)

{
  
  sounds_play_sample(*(undefined4 *)(DAT_002107d8 + 0x20),adminmnu_get_dat_102ac4());
  return 3;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x54f1d, 96 bytes. */
undefined4 computer_54f1d(void)

{
  
  if (0 < *(int *)(DAT_002107d8 + 8) >> 0x10) {
    *(short *)(DAT_002107d8 + 10) -= 1;
  }
  computer_570df(DAT_002107d8);
  sounds_play_sample(g_space_env_c,adminmnu_get_dat_102ac4());
  *(byte *)(g_computer_hilite_entry + 0x14) |= 4;
  return 0xfffffffc;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x54f7d, 102 bytes. */
undefined4 computer_54f7d(void)

{
  
  if (*(short *)(DAT_002107d8 + 10) < *(short *)(DAT_002107d8 + 0xc)) {
    *(short *)(DAT_002107d8 + 10) += 1;
  }
  computer_570df(DAT_002107d8);
  sounds_play_sample(g_space_env_c,adminmnu_get_dat_102ac4());
  *(byte *)(g_computer_hilite_entry + 0x14) |= 4;
  return 0xfffffffc;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x556ba, 105 bytes. */
undefined4 computer_556ba(void)

{
  if (g_computer_init_done == 0) {
    g_computer_init_done = 1;
    computer_5785a(DAT_002107d8);
    awayteam_3bc19(1);
    if (g_player_ship != 0) {
      gl_update_ship_power(g_player_ship);
    }
    g_computer_init_done = 0;
  }
  return 0xffffffff;
}

void computer_55bf5(Menu *self)

{
  if (self->field25_0x44 != (void *)0x0) {
    util_free(self->field25_0x44);
  }
  if (self->field15_0x28 != (undefined4 *)0x0) {
    resmgr_free((Menu *)self->field15_0x28);
    self->field15_0x28 = (undefined4 *)0x0;
  }
  return;
}

/** @brief Reveal the database entry selected by a script index.
 *  @note DOS VA 0x572c9, 47 bytes. */
void computer_show_indexed_entry(undefined4 computer,int script_index)
{
  computer_set_entry_hidden(computer,*(int *)(&g_computer_entry_ids + script_index * 2) >> 0x10,0);
}

/** @brief Hide the database entry selected by a script index.
 *  @note DOS VA 0x572f8, 50 bytes. */
void computer_hide_indexed_entry(undefined4 computer,int script_index)
{
  computer_set_entry_hidden(computer,*(int *)(&g_computer_entry_ids + script_index * 2) >> 0x10,1);
}

/** @brief Record a script-selected reading and release its temporary sprite.
 *  @note DOS VA 0x5732a, 87 bytes. */
void computer_record_indexed_reading(undefined4 computer,int script_index)
{
  undefined4 reading_id;
  void *reading_sprite;
  
  reading_id = computer_54c82(*(int *)(&g_computer_entry_ids + script_index * 2) >> 0x10);
  reading_sprite = computer_5760f(computer,reading_id);
  sprite_free(reading_sprite,"..\\astro\\computer.cpp",0x67f);
}

/** @brief (inferred [inf]) contains the string "[dec] trivial body: sound_free_sample((Menu *)self->field12_0x1c)"
 *  @relates Menu
 *  @note Mac TrekGame.ppc: 0x1151e8.
 *  @note DOS VA 0x575b9, 31 bytes. */
void computer_sound_free_sample_wrapper(Menu *self)

{
  sound_free_sample((Menu *)self->field12_0x1c);
  return;
}

extern char * PTR_s_fe090081_vac_0015a42c;
extern char * PTR_s_fe090082_vac_0015a430;
extern char * PTR_s_fe090098_vac_0015a438;
extern char * PTR_s_fe0900aa_vac_0015a434;
void computer_5785a(int param_1)

{
  if (*(signed char *)(param_1 + 0x350) == (signed char)'\0') {
    *(undefined1 *)(param_1 + 0x350) = 1;
    if (*(int *)(param_1 + 0x354) != 0) {
      voice_play(PTR_s_fe090081_vac_0015a42c,1);
    }
    cpputils_14a78(0x3c);
    if (*(int *)(param_1 + 0x354) == 100) {
      voice_play(PTR_s_fe090082_vac_0015a430,1);
    }
    else if (*(int *)(param_1 + 0x354) == 0) {
      voice_play(PTR_s_fe090098_vac_0015a438,1);
    }
    else {
      voice_play(PTR_s_fe0900aa_vac_0015a434,1);
    }
    sounds_load_ambient_track("compute.rac",1,0x19740,0x3fff);
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x57915, 87 bytes. */
int computer_57915(undefined4 param_1,short *param_2)

{
  int local_18;
  int local_14;
  
  local_14 = 0;
  for (local_18 = 0; local_18 < *param_2; local_18++) {
    if ((*(unsigned *)(*(int *)(param_2 + local_18 * 2 + 10) + 2) & 1) == 0) {
      local_14++;
    }
  }
  return local_14;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x54ba8, 109 bytes. */
undefined4 computer_54ba8(int param_1)

{
  int local_14;
  
  local_14 = 0;
  while( true ) {
    if (0x22 < local_14) {
      sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
      return 0xffffffff;
    }
    if (*(int *)("*N" + local_14 * 0xc) == param_1) break;
    local_14 = local_14 + 1;
  }
  return *(undefined4 *)(&g_computer_index_table_b + local_14 * 0xc);
}

/** @brief (not yet identified)
 *  @note DOS VA 0x54c15, 109 bytes. */
undefined4 computer_54c15(int param_1)

{
  int local_14;
  
  local_14 = 0;
  while( true ) {
    if (0x22 < local_14) {
      sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
      return 0xffffffff;
    }
    if (*(int *)("*N" + local_14 * 0xc) == param_1) break;
    local_14 = local_14 + 1;
  }
  return *(undefined4 *)(&g_computer_index_table_a + local_14 * 0xc);
}

/** @brief (not yet identified)
 *  @note DOS VA 0x54c82, 109 bytes. */
undefined4 computer_54c82(int param_1)

{
  int local_14;
  
  local_14 = 0;
  while( true ) {
    if (0x22 < local_14) {
      sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
      return 0xffffffff;
    }
    if (*(int *)(&g_computer_index_table_b + local_14 * 0xc) == param_1) break;
    local_14 = local_14 + 1;
  }
  return *(undefined4 *)("*N" + local_14 * 0xc);
}

/** @brief Is self number in the readings table?
 *  @see docs/engine/vm-functions.md
 *  @note DOS VA 0x54cef, 70 bytes. */
undefined1 computer_54cef(undefined4 param_1,int param_2)

{
  int local_18;
  
  local_18 = 0;
  while( true ) {
    if (0x22 < local_18) {
      return 0;
    }
    if (*(int *)("*N" + local_18 * 0xc) == param_2) break;
    local_18 = local_18 + 1;
  }
  return 1;
}

#define DAT_002107d8 (*(int **)&DAT_002107d8)
/** @brief (not yet identified)
 *  @note DOS VA 0x54dbf, 299 bytes. */
undefined4 computer_54dbf(void)

{
  int local_2c;
  int local_28;
  int local_24;
  int local_20;
  int local_1c;
  char *local_18;
  int local_14;
  
  sounds_play_sample(DAT_002107d8[8],adminmnu_get_dat_102ac4());
  if ((*(unsigned *)(*DAT_002107d8 + 2) & 4) != 0) {
    local_18 = *(char **)(*DAT_002107d8 + 0x10);
    local_2c = runtime_b55b8(local_18);
    for (; *local_18 != ' '; local_18 = local_18 + 1) {
    }
    local_18 = local_18 + 1;
    local_28 = runtime_b55b8(local_18);
    for (; *local_18 != ' '; local_18 = local_18 + 1) {
    }
    local_18 = local_18 + 1;
    local_24 = runtime_b55b8(local_18);
    for (; *local_18 != ' '; local_18 = local_18 + 1) {
    }
    local_18 = local_18 + 1;
    local_20 = runtime_b55b8(local_18);
    for (; *local_18 != ' '; local_18 = local_18 + 1) {
    }
    local_1c = runtime_b55b8(local_18 + 1);
    (*(undefined2 *)((char *)&g_computer_rect_x0 + 2)) = (undefined2)local_2c;
    g_computer_rect_y0 = (undefined2)local_28;
    (*(undefined2 *)((char *)&g_computer_rect_x1 + 0)) = (undefined2)local_24;
    (*(undefined2 *)((char *)&g_computer_rect_x1 + 2)) = (undefined2)local_20;
    g_computer_rect_y1 = (undefined2)local_1c;
    g_computer_rect_valid = 1;
  }
  return 2;
}
#undef DAT_002107d8

#define DAT_002107d8 (*(Menu **)&DAT_002107d8)
/** @brief (not yet identified)
 *  @note DOS VA 0x54fe3, 171 bytes. */
undefined4 computer_54fe3(void)

{
  undefined4 uVar1;
  
  uVar1 = adminmnu_get_dat_102ac4();
  sounds_play_sample(g_space_env_c,uVar1);
  if (*(int *)((int)&DAT_002107d8->field7_0xc + 2) >> 0x10 >= 1) {
    DAT_002107d8->field8_0x10 -= 1;
    (*(undefined1 *)((char *)&uVar1 + 0)) = DAT_002107d8->field0_0x0;
    (*(undefined1 *)((char *)&uVar1 + 1)) = DAT_002107d8->field1_0x1;
    (*(undefined2 *)((char *)&uVar1 + 2)) = DAT_002107d8->field2_0x2;
    computer_567b9(DAT_002107d8,uVar1);
    if (*(int *)((int)&DAT_002107d8->field7_0xc + 2) >> 0x10 == 0) {
      *(ushort *)(g_computer_button_a + 0x14) |= 0x1004;
    }
    else {
      *(byte *)(g_computer_button_a + 0x15) &= 0xef;
      *(byte *)(g_computer_button_a + 0x14) |= 4;
    }
    *(byte *)(g_computer_button_b + 0x15) &= 0xef;
    *(byte *)(g_computer_button_b + 0x14) |= 4;
  }
  else {
    *(ushort *)(g_computer_button_a + 0x14) |= 0x1004;
  }
  return 0xfffffffc;
}
#undef DAT_002107d8

#define DAT_002107d8 (*(Menu **)&DAT_002107d8)
/** @brief (not yet identified)
 *  @note DOS VA 0x5508e, 209 bytes. */
undefined4 computer_5508e(void)

{
  undefined4 uVar3;
  
  uVar3 = adminmnu_get_dat_102ac4();
  sounds_play_sample(g_space_env_c,uVar3);
  if (((*(undefined4 *)&DAT_002107d8->field8_0x10) >> 0x10) - DAT_002107d8->field10_0x14 >= *(int *)((int)&DAT_002107d8->field7_0xc + 2) >> 0x10) {
    DAT_002107d8->field8_0x10 += 1;
    (*(undefined1 *)((char *)&uVar3 + 0)) = DAT_002107d8->field0_0x0;
    (*(undefined1 *)((char *)&uVar3 + 1)) = DAT_002107d8->field1_0x1;
    (*(undefined2 *)((char *)&uVar3 + 2)) = DAT_002107d8->field2_0x2;
    computer_567b9(DAT_002107d8,uVar3);
    if (((*(undefined4 *)&DAT_002107d8->field8_0x10) >> 0x10) - DAT_002107d8->field10_0x14 < *(int *)((int)&DAT_002107d8->field7_0xc + 2) >> 0x10) {
      *(ushort *)(g_computer_button_b + 0x14) |= 0x1004;
    }
    else {
      *(byte *)(g_computer_button_b + 0x15) &= 0xef;
      *(byte *)(g_computer_button_b + 0x14) |= 4;
    }
    *(byte *)(g_computer_button_a + 0x15) &= 0xef;
    *(byte *)(g_computer_button_a + 0x14) |= 4;
  }
  else {
    *(ushort *)(g_computer_button_b + 0x14) |= 0x1004;
  }
  return 0xfffffffc;
}
#undef DAT_002107d8

/** @brief Plays the selection sound, redraws the selected button, and selects its database entry.
 *  @note DOS VA 0x5515f, 238 bytes. */
undefined4 computer_select_database_entry(int button,int selection)

{
  
  sounds_play_sample(*(undefined4 *)(DAT_002107d8 + 0x1c),adminmnu_get_dat_102ac4());
  awayteam_329bc((*(int *)(button + 0x1e) >> 0x10) + ((*(int *)(button + 0x22) >> 0x10) - (*(int *)(button + 0x1e) >> 0x10)) / 2, (*(int *)(button + 0x20) >> 0x10) + ((*(int *)(button + 0x24) >> 0x10) - (*(int *)(button + 0x20) >> 0x10)) / 2,**(undefined4 **)(DAT_002107d8 + 4));
  awayteam_update_span_bounds (*(int *)(button + 0x1e) >> 0x10,*(int *)(button + 0x20) >> 0x10, *(int *)(button + 0x22) >> 0x10,*(int *)(button + 0x24) >> 0x10);
  computer_563b9(DAT_002107d8,*(int *)(selection + 10) >> 0x10);
  *(byte *)(g_computer_hilite_entry + 0x14) |= 4;
  return 0xfffffffe;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x5524d, 1033 bytes. */
void computer_5524d(undefined4 param_1)

{
  int local_8c;
  int *local_88;
  int *local_84;
  int *local_80;
  int *local_7c;
  int *local_78;
  int *local_74;
  undefined1 local_70 [12];
  int local_64;
  code *local_60;
  void *local_5c;
  void *local_58;
  int *local_54;
  int *local_50;
  int local_4c;
  void *local_48;
  void *local_44;
  void *local_40;
  void *local_3c;
  void *local_38;
  void *local_34;
  void *local_30;
  void *local_2c;
  void *local_28;
  void *local_24;
  void *local_20;
  void *local_1c;
  void *local_18;
  void *local_14;
  
  for (local_4c = 0; local_4c < 0xf; local_4c++) {
    local_5c = util_alloc_zeroed(0x38,"..\\astro\\computer.cpp",0x212);
    local_58 = local_5c;
    if (local_5c != (void *)0x0) {
      local_54 = newwins_1ae45(local_5c,param_1,0x12,local_4c * 0x17 + 0x38,0x9e, local_4c * 0x17 + 0x4d,0);
    }
    else {
      local_54 = (int *)0x0;
    }
    local_50 = local_54;
    local_70[0] = 3;
    local_64 = local_4c;
    local_60 = (code *)(computer_select_database_entry);
    newwins_add_item(local_54,local_70);
  }
  local_48 = util_alloc_zeroed(0x4c,"..\\astro\\computer.cpp",0x216);
  local_44 = local_48;
  if (local_48 != (void *)0x0) {
    local_74 = newwins_1c959(local_48,param_1,0x3d,0x19c,0x76,0x1b8, *(undefined4 *)(*(int *)(DAT_002107d8 + 4) + 8), *(undefined4 *)(*(int *)(DAT_002107d8 + 4) + 0xc), *(undefined4 *)(*(int *)(DAT_002107d8 + 4) + 0x30),computer_54f1d);
  }
  else {
    local_74 = (int *)0x0;
  }
  g_computer_button_c = (undefined4)(local_74);
  local_40 = util_alloc_zeroed(0x4c,"..\\astro\\computer.cpp",0x219);
  local_3c = local_40;
  if (local_40 != (void *)0x0) {
    local_78 = newwins_1c959(local_40,param_1,0x3d,0x1b8,0x76,0x1d4, *(undefined4 *)(*(int *)(DAT_002107d8 + 4) + 0x10), *(undefined4 *)(*(int *)(DAT_002107d8 + 4) + 0x14), *(undefined4 *)(*(int *)(DAT_002107d8 + 4) + 0x34),computer_54f7d);
  }
  else {
    local_78 = (int *)0x0;
  }
  g_computer_button_d = (undefined4)(local_78);
  local_38 = util_alloc_zeroed(0x4c,"..\\astro\\computer.cpp",0x21c);
  local_34 = local_38;
  if (local_38 != (void *)0x0) {
    local_7c = newwins_1c959(local_38,param_1,0xd9,0x19c,0x112,0x1b8, *(undefined4 *)(*(int *)(DAT_002107d8 + 4) + 8), *(undefined4 *)(*(int *)(DAT_002107d8 + 4) + 0xc), *(undefined4 *)(*(int *)(DAT_002107d8 + 4) + 0x30),computer_54fe3);
  }
  else {
    local_7c = (int *)0x0;
  }
  g_computer_button_a = (undefined4)(local_7c);
  local_30 = util_alloc_zeroed(0x4c,"..\\astro\\computer.cpp",0x21f);
  local_2c = local_30;
  if (local_30 != (void *)0x0) {
    local_80 = newwins_1c959(local_30,param_1,0xd9,0x1b8,0x112,0x1d4, *(undefined4 *)(*(int *)(DAT_002107d8 + 4) + 0x10), *(undefined4 *)(*(int *)(DAT_002107d8 + 4) + 0x14), *(undefined4 *)(*(int *)(DAT_002107d8 + 4) + 0x34),computer_5508e);
  }
  else {
    local_80 = (int *)0x0;
  }
  g_computer_button_b = (undefined4)(local_80);
  local_28 = util_alloc_zeroed(0x4c,"..\\astro\\computer.cpp",0x223);
  local_24 = local_28;
  if (local_28 != (void *)0x0) {
    local_84 = newwins_1c959(local_28,param_1,0x1ea,0x172,0x25a,400, *(undefined4 *)(*(int *)(DAT_002107d8 + 4) + 0x18), *(undefined4 *)(*(int *)(DAT_002107d8 + 4) + 0x1c),0,computer_54d8c);
  }
  else {
    local_84 = (int *)0x0;
  }
  local_50 = local_84;
  local_20 = util_alloc_zeroed(0x4c,"..\\astro\\computer.cpp",0x224);
  local_1c = local_20;
  if (local_20 != (void *)0x0) {
    local_88 = newwins_1c959(local_20,param_1,0x1ea,0x192,0x25a,0x1b0, *(undefined4 *)(*(int *)(DAT_002107d8 + 4) + 0x20), *(undefined4 *)(*(int *)(DAT_002107d8 + 4) + 0x24),0,computer_54dbf);
  }
  else {
    local_88 = (int *)0x0;
  }
  local_50 = local_88;
  local_18 = util_alloc_zeroed(0x4c,"..\\astro\\computer.cpp",0x226);
  if (local_18 != (void *)0x0) {
    local_14 = local_18;
    newwins_1c959(local_18,param_1,0x1ea,0x1b2,0x25a,0x1d0, *(undefined4 *)(*(int *)(DAT_002107d8 + 4) + 0x28), *(undefined4 *)(*(int *)(DAT_002107d8 + 4) + 0x2c),0,computer_54eea);
  }
  return;
}

#define DAT_002107d8 (*(Menu **)&DAT_002107d8)
/** @brief (not yet identified)
 *  @note DOS VA 0x55656, 100 bytes. */
undefined4 computer_55656(void)

{
  int iVar1;
  undefined4 uVar2;
  
  computer_56172(DAT_002107d8);
  (*(undefined1 *)((char *)&iVar1 + 0)) = DAT_002107d8->field0_0x0;
  (*(undefined1 *)((char *)&iVar1 + 1)) = DAT_002107d8->field1_0x1;
  (*(undefined2 *)((char *)&iVar1 + 2)) = DAT_002107d8->field2_0x2;
  if (iVar1 != 0) {
    (*(undefined1 *)((char *)&uVar2 + 0)) = DAT_002107d8->field0_0x0;
    (*(undefined1 *)((char *)&uVar2 + 1)) = DAT_002107d8->field1_0x1;
    (*(undefined2 *)((char *)&uVar2 + 2)) = DAT_002107d8->field2_0x2;
    computer_567b9(DAT_002107d8,uVar2);
  }
  awayteam_update_span_bounds(0,0,g_screen_width + -1,g_screen_height + -1);
  return 0xffffffff;
}
#undef DAT_002107d8

undefined4 computer_55723(Menu *self,undefined4 param_2,undefined4 param_3)

{
  Menu *this_00;
  int local_54;
  undefined1 local_50 [12];
  undefined4 local_44;
  code *local_40;
  int local_3c;
  undefined4 local_38;
  int local_34;
  void *local_30;
  void *local_2c;
  int local_28;
  int *local_24;
  int *local_20;
  int local_1c;
  int local_18;
  undefined4 local_14;
  
  local_30 = util_alloc_zeroed(0x38,"..\\astro\\computer.cpp",0x25b);
  local_2c = local_30;
  if (local_30 != (void *)0x0) {
    local_20 = newwins_1ae45(local_30,&g_main_window,0,0,g_screen_width + -1,g_screen_height + -1,0);
  }
  else {
    local_20 = (int *)0x0;
  }
  g_computer_hilite_entry = (undefined4)(local_20);
  local_50[0] = 8;
  local_44 = 0;
  local_40 = (code *)(computer_55656);
  newwins_add_item(local_20,local_50);
  computer_loadcomputerbitmaps_bmtable(self);
  cpputils_1499c("compupnl.ast",3);
  awayteam_update_span_bounds(0,0,g_screen_width + -1,g_screen_height + -1);
  self->field728_0x354 = damage_6f508(0);
  computer_57574(self);
  computer_55b4f(self);
  computer_57381(self);
  computer_5524d(g_computer_hilite_entry);
  computer_56011(self,param_2,param_3);
  local_50[0] = 10;
  local_44 = 0;
  local_40 = (code *)(computer_556ba);
  local_38 = newwins_add_item(g_computer_hilite_entry,local_50);
  computer_567b9(self,self->field107_0xb4);
  self->field724_0x350 = 0;
  local_34 = g_game_clock;
  local_3c = newwins_run_window_events(g_computer_hilite_entry,2);
  local_28 = g_game_clock - local_34;
  g_game_clock = local_34;
  sprite_2754c(&g_sprite_list,local_28);
  newwins_remove_item(g_computer_hilite_entry,local_38);
  self->field0_0x0 = '\0';
  self->field1_0x1 = '\0';
  self->field2_0x2 = 0;
  computer_55bf5(self);
  computer_55ace(self);
  computer_sound_free_sample_wrapper(self);
  sounds_set_channel_mode(2,3);
  sounds_22ce4(0);
  local_24 = (int *)(g_computer_hilite_entry);
  if (g_computer_hilite_entry != 0) {
    this_00 = (Menu *)newwins_1af91(g_computer_hilite_entry,0);
    util_free(this_00);
  }
  switch(local_3c) {
  case 1:
    local_14 = 0;
    break;
  case 2:
    if (g_computer_rect_valid != 0) {
      local_14 = 0x104;
    }
    else {
      local_14 = 4;
    }
    break;
  case 3:
    local_14 = 7;
    break;
  case 4:
    local_14 = 0x102;
    break;
  default:
    local_14 = 0;
  }
  return local_14;
}

#ifndef HAVE_NEW_resmgr_21aa9_10
#define HAVE_NEW_resmgr_21aa9_10 1
struct NEW_resmgr_21aa9_10 { char pad[16]; NEW_resmgr_21aa9_10(...); };
#endif
void computer_loadcomputerbitmaps_bmtable(Menu *self)

{
  short sVar1;
  void *pvVar3;
  int local_18;
  
  local_18 = (int)new("..\\astro\\computer.cpp",0x2ba) NEW_resmgr_21aa9_10("compute1.pic");
  self->field106_0xb0 = local_18;
  *(undefined2 *)((int)&self->field5_0x6 + 2) = phasanim_42d80(self->field106_0xb0);
  pvVar3 = util_alloc_zeroed_b((self->field5_0x6 >> 0x10) << 2,"..\\astro\\computer.cpp",0x2bf);
  *(void **)&self->field_0x4 = pvVar3;
  if (*(int *)&self->field_0x4 == 0) {
    sttng_fatal_error(6,"LOADCOMPUTERBITMAPS() - BMTABLE",config_error_exit_code());
  }
  for (sVar1 = 0; sVar1 < *(short *)((int)&self->field5_0x6 + 2); sVar1++) {
    *(int *)(*(int *)&self->field_0x4 + sVar1 * 4) = resmgr_entry_ptr(self->field106_0xb0,(int)sVar1);
  }
  return;
}

void computer_55ace(Menu *self)

{
  Menu *this_00;
  
  if (self->field106_0xb0 != 0) {
    if (self->field106_0xb0 != 0) {
      this_00 = (Menu *)resmgr_free_entry_data(self->field106_0xb0,0);
      util_free(this_00);
    }
    self->field106_0xb0 = 0;
  }
  if (*(int *)&self->field_0x4 != 0) {
    util_free(*(Menu **)&self->field_0x4);
    *(undefined4 *)&self->field_0x4 = 0;
  }
  return;
}

void computer_55b4f(Menu *self)

{
  void *pvVar2;
  undefined1 local_14 [4];
  
  self->field15_0x28 = (undefined4 *)resmgr_2160c("computer.db",(SCRIPT *)local_14);
  pvVar2 = util_alloc_zeroed_b(0x2000,"..\\astro\\computer.cpp",0x2ed);
  self->field25_0x44 = pvVar2;
  if (self->field25_0x44 == (void *)0x0) {
    sttng_fatal_error(6,"ALLOCATELINES()",config_error_exit_code());
  }
  self->field22_0x38 = *self->field15_0x28;
  self->field23_0x3c = self->field15_0x28 + 1;
  self->field16_0x2c = (short *)(self->field15_0x28 + self->field22_0x38 + 2);
  return;
}

/** Row formatting options from the computer database record. */
struct ComputerHeadingStyle {
  char reserved_00[4];
  char selected;
  char reserved_05;
  char compact_font;
};

/** Layout and casing data for a rendered database heading. */
struct ComputerHeadingFrame {
  /* The underline and clipping calculations reuse the finished text cursor slot. */
  union {
    unsigned char *cursor;
    int underline_bottom;
    int text_width;
  };
  int left;
  unsigned char heading[128];
};

/** Render and clip an uppercase database heading with the selected DOS font.
 *  @note DOS VA 0x55c3e, 979 bytes. */
void computer_draw_database_heading(int panel, int row, char *text, ComputerHeadingStyle *style)
{
  ComputerHeadingFrame frame;

  awayteam_save_draw_state();
  strcpy((char *)frame.heading, text);
  if (!style->compact_font) {
    *(short *)(panel + 0x30) = row * 5 + 0x19;
    frame.left = *(int *)(panel + 0x2e) >> 16;
    awayteam_select_font(2);
  }
  else {
    frame.left = (*(int *)(panel + 0x2e) >> 16) + 5;
    awayteam_select_font(3);
  }

  /* The DOS font has dedicated uppercase glyphs for only some accented letters. */
  frame.cursor = frame.heading;
  while (*frame.cursor) {
    if ((unsigned int)*frame.cursor & 0x80u) {
      switch (*frame.cursor) {
      case 0x82: *frame.cursor++ = 0x45; break;
      case 0x8a: *frame.cursor++ = 0x45; break;
      case 0x88: *frame.cursor++ = 0x45; break;
      case 0x85: *frame.cursor++ = 0x41; break;
      case 0x83: *frame.cursor++ = 0x41; break;
      case 0x8c: *frame.cursor++ = 0x49; break;
      case 0x81: *frame.cursor++ = 0x9a; break;
      case 0x8b: *frame.cursor++ = 0x49; break;
      case 0x87: *frame.cursor++ = 0x80; break;
      case 0x93: *frame.cursor++ = 0x4f; break;
      case 0x96: *frame.cursor++ = 0x55; break;
      case 0x97: *frame.cursor++ = 0x55; break;
      case 0x84: *frame.cursor++ = 0x8e; break;
      case 0x94: *frame.cursor++ = 0x99; break;
      default: frame.cursor++; break;
      }
    }
    else {
      *frame.cursor = (unsigned char)toupper((signed char)*frame.cursor);
      ++frame.cursor;
    }
  }
  if (style->selected && style->compact_font) {
    frame.underline_bottom = (short)row * 23 + 0x44;
    awayteam_clip_rect_contains(0xa1, frame.underline_bottom, 0xa4, frame.underline_bottom - 3, 0xff);
    awayteam_clip_rect_contains(0xa1, frame.underline_bottom - 6, 0xa4, frame.underline_bottom - 3, 0xff);
  }
  frame.text_width = (0xa1 - frame.left) - 2;
  fvfaudio_16824((Menu *)frame.heading, frame.text_width);
  awayteam_33e06(frame.left, (short)row * 23 + 0x3d, (Menu *)frame.heading);
  awayteam_restore_draw_state();
}

/** @brief (not yet identified)
 *  @relates Menu
 *  @note DOS VA 0x56011, 353 bytes. */
void computer_56011(Menu *self,undefined4 param_2,undefined4 param_3)

{
  short *psVar1;
  undefined1 *puVar2;
  short sVar3;
  short sVar4;
  
  self->field19_0x34 = 0;
  self->field6_0xa = 0;
  *(undefined2 *)&self->field7_0xc = 0;
  psVar1 = self->field16_0x2c;
  self->field107_0xb4 = psVar1;
  self->field108_0xb8 = 1;
  self->field109_0xb9 = 1;
  self->field110_0xba = 0;
  for (sVar3 = 1; sVar3 < 0xf; sVar3++) {
    (&self->field107_0xb4)[sVar3 * 2] = (short *)0x0;
    (&self->field108_0xb8)[sVar3 * 8] = 0;
    (&self->field109_0xb9)[sVar3 * 8] = 0;
    (&self->field110_0xba)[sVar3 * 8] = 0;
  }
  sVar4 = 1;
  for (sVar3 = 0; sVar3 < *psVar1; sVar3++) {
    puVar2 = *(undefined1 **)(psVar1 + sVar3 * 2 + 10);
    if ((puVar2[2] & 1) == 0) {
      (&self->field107_0xb4)[sVar4 * 2] = *(short **)(psVar1 + sVar3 * 2 + 10);
      (&self->field108_0xb8)[sVar4 * 8] = *puVar2;
      (&self->field109_0xb9)[sVar4 * 8] = 1;
      (&self->field110_0xba)[sVar4 * 8] = 1;
      sVar4++;
    }
  }
  *(byte *)(g_computer_hilite_entry + 0x14) |= 4;
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x56172, 583 bytes. */
void computer_56172(int param_1)

{
  undefined4 local_1c;
  int *piVar2;
  short sVar1;
  
  cpputils_fill_rect(0xe,0x2e,0xa7,0x34,0x80);
  awayteam_update_span_bounds(0xe,0x2e,0xa7,0x34);
  awayteam_35064(&g_computer_rect_table);
  for (sVar1 = 0; sVar1 < 0xf; sVar1++) {
    cpputils_fill_rect(0xf,sVar1 * 0x17 + 0x37,0xa7,sVar1 * 0x17 + 0x4c,0x80);
    awayteam_update_span_bounds(0xf,sVar1 * 0x17 + 0x37,0xa7,sVar1 * 0x17 + 0x4c);
    piVar2 = (int *)(param_1 + 0xb4 + sVar1 * 8);
    if (*(signed char *)((char *)piVar2 + 5) != (signed char)'\0') {
      if ((*(unsigned *)(*piVar2 + 2) & 0xc) == 0) {
        local_1c = *(undefined4 *)(*piVar2 + 4);
      }
      else {
        local_1c = *(undefined4 *)(*piVar2 + 4);
      }
      computer_draw_database_heading(param_1, (int)sVar1, (char *)local_1c, (ComputerHeadingStyle *)piVar2);
    }
  }
  if (*(int *)(DAT_002107d8 + 8) >> 0x10 == 0) {
    *(ushort *)(g_computer_button_c + 0x14) |= 0x1004;
  }
  else {
    *(byte *)(g_computer_button_c + 0x15) &= 0xef;
    *(byte *)(g_computer_button_c + 0x14) |= 4;
  }
  if (*(short *)(DAT_002107d8 + 10) < *(short *)(DAT_002107d8 + 0xc)) {
    *(byte *)(g_computer_button_d + 0x15) &= 0xef;
    *(byte *)(g_computer_button_d + 0x14) |= 4;
  }
  else {
    *(ushort *)(g_computer_button_d + 0x14) |= 0x1004;
  }
  if (*(int *)(param_1 + 0x32) >> 0x10 != -1) {
    computer_5707d(param_1,*(int *)(param_1 + 0x32) >> 0x10,1);
    if (*(int *)(DAT_002107d8 + 0xe) >> 0x10 == 0) {
      *(ushort *)(g_computer_button_a + 0x14) |= 0x1004;
    }
    else {
      *(byte *)(g_computer_button_a + 0x15) &= 0xef;
      *(byte *)(g_computer_button_a + 0x14) |= 4;
    }
    if ((*(int *)(DAT_002107d8 + 0x10) >> 0x10) - *(int *)(DAT_002107d8 + 0x14) >= *(int *)(DAT_002107d8 + 0xe) >> 0x10) {
      *(byte *)(g_computer_button_b + 0x15) &= 0xef;
      *(byte *)(g_computer_button_b + 0x14) |= 4;
    }
    else {
      *(ushort *)(g_computer_button_b + 0x14) |= 0x1004;
    }
  }
  else {
    *(ushort *)(g_computer_button_a + 0x14) |= 0x1004;
    *(ushort *)(g_computer_button_b + 0x14) |= 0x1004;
  }
  awayteam_update_span_bounds(0xf,0x37,0xa7,0x18e);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x563b9, 1024 bytes. */
void computer_563b9(Menu *param_1,undefined4 param_2)

{
  short *psVar2;
  undefined1 *puVar3;
  int iVar4;
  short sVar5;
  int iVar6;
  int local_20;
  int local_18;
  
  if (!!((&param_1->field109_0xb9)[(short)param_2 * 8])) {
    if ((*(undefined4 *)&param_1->field18_0x32) >> 0x10 != -1) {
      computer_5707d((int)(param_1),(undefined4)((*(undefined4 *)&param_1->field18_0x32) >> 0x10),0);
      param_1->field19_0x34 = 0xffff;
    }
    if (!((&param_1->field110_0xba)[(short)param_2 * 8])) {
      param_1->field19_0x34 = (short)param_2;
      param_1->field6_0xa = 0;
      iVar6 = (int)(short)param_2;
      while (local_18 = iVar6 + 1, local_18 < 0xf) {
        *(undefined4 *)(&param_1->field_0xbc + iVar6 * 8) = 0;
        (&param_1->field_0xc0)[iVar6 * 8] = 0;
        (&param_1->field_0xc1)[iVar6 * 8] = 0;
        (&param_1->field_0xc2)[iVar6 * 8] = 0;
        iVar6 = local_18;
      }
      psVar2 = (&param_1->field107_0xb4)[(short)param_2 * 2];
      local_20 = (short)param_2 + 1;
      if (computer_57915(param_1,psVar2) + local_20 + -1 < 0xf) {
        *(undefined2 *)&param_1->field7_0xc = 0;
      }
      else {
        *(short *)&param_1->field7_0xc = (short)local_20 + (short)computer_57915(param_1,psVar2) + -0xf;
      }
      for (local_18 = 0; local_18 < *psVar2; local_18++) {
        if ((local_20 < 0xf)) {
          puVar3 = *(undefined1 **)(psVar2 + local_18 * 2 + 10);
          if (((puVar3[2] & 1) == 0)) {
            (&param_1->field107_0xb4)[local_20 * 2] = *(short **)(psVar2 + local_18 * 2 + 10);
            (&param_1->field109_0xb9)[local_20 * 8] = 1;
            (&param_1->field108_0xb8)[local_20 * 8] = *puVar3;
            (&param_1->field110_0xba)[local_20 * 8] = 1;
            local_20++;
                  }
        }
      }
    }
    else if (!!((&param_1->field108_0xb8)[(short)param_2 * 8])) {
      param_1->field6_0xa = 0;
      psVar2 = (&param_1->field107_0xb4)[(short)param_2 * 2];
      while (!!((&param_1->field110_0xba)[(short)param_2 * 8])) {
        (*(undefined2 *)((char *)&param_2 + 0)) = (short)param_2 + -1;
      }
      iVar6 = (int)(short)param_2;
      while (local_18 = iVar6 + 1, local_18 < 0xf) {
        *(undefined4 *)(&param_1->field_0xbc + iVar6 * 8) = 0;
        (&param_1->field_0xc0)[iVar6 * 8] = 0;
        (&param_1->field_0xc1)[iVar6 * 8] = 0;
        (&param_1->field_0xc2)[iVar6 * 8] = 0;
        iVar6 = local_18;
      }
      sVar5 = (short)param_2 + 1;
      param_1->field19_0x34 = sVar5;
      (&param_1->field107_0xb4)[sVar5 * 2] = psVar2;
      (&param_1->field108_0xb8)[sVar5 * 8] = 1;
      (&param_1->field109_0xb9)[sVar5 * 8] = 1;
      (&param_1->field110_0xba)[sVar5 * 8] = 0;
      psVar2 = (&param_1->field107_0xb4)[sVar5 * 2];
      local_20 = sVar5 + 1;
      if (computer_57915(param_1,psVar2) + local_20 + -1 < 0xf) {
        *(undefined2 *)&param_1->field7_0xc = 0;
      }
      else {
        *(short *)&param_1->field7_0xc = (short)local_20 + (short)computer_57915(param_1,psVar2) + -0xf;
      }
      for (local_18 = 0; local_18 < *psVar2; local_18++) {
        if ((local_20 < 0xf)) {
          puVar3 = *(undefined1 **)(psVar2 + local_18 * 2 + 10);
          if (((puVar3[2] & 1) == 0)) {
            (&param_1->field107_0xb4)[local_20 * 2] = *(short **)(psVar2 + local_18 * 2 + 10);
            (&param_1->field109_0xb9)[local_20 * 8] = 1;
            (&param_1->field108_0xb8)[local_20 * 8] = *puVar3;
            (&param_1->field110_0xba)[local_20 * 8] = 1;
            local_20++;
                  }
        }
      }
    }
    else {
      param_1->field19_0x34 = (short)param_2;
    }
    iVar4 = *(undefined4 *)&param_1->field18_0x32;
    if (*(int *)((&param_1->field107_0xb4)[(iVar4 >> 0x10) * 2] + 4) != 0) {
      computer_567b9(param_1,(&param_1->field107_0xb4)[(iVar4 >> 0x10) * 2]);
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @relates Menu
 *  @note DOS VA 0x567b9, 749 bytes. */
void computer_567b9(Menu *self,int param_2)

{
  int iVar1;
  short sVar2;
  short sVar5;
  short *psVar6;
  short local_134;
  undefined1 local_120 [260];
  int local_1c;
  int local_18;
  int local_14;
  
  awayteam_save_draw_state();
  awayteam_select_font(2);
  (*(undefined1 *)((char *)&iVar1 + 0)) = self->field0_0x0;
  (*(undefined1 *)((char *)&iVar1 + 1)) = self->field1_0x1;
  (*(undefined2 *)((char *)&iVar1 + 2)) = self->field2_0x2;
  if (param_2 != iVar1) {
    self->field0_0x0 = (undefined1)param_2;
    self->field1_0x1 = (*(undefined1 *)((char *)&param_2 + 1));
    self->field2_0x2 = (short)(param_2 >> 0x10);
    computer_index_page_lines((ComputerPageLines *)self, (const ComputerTextSource *)param_2);
  }
  cpputils_fill_rect(0xc4,0x37,0x27f,0x164,0x80);
  awayteam_update_span_bounds(0xc4,0x37,0x27f,0x164);
  local_18 = 0;
  for (local_14 = 0x3e;
      (sVar5 = (short)local_18, sVar5 < self->field18_0x32 && ((short)local_14 < 0x156));
      local_14 = local_14 + 0x11) {
    (*(undefined4 *)((char *)&local_120 + 256)) = *(undefined4 *)((int)self->field25_0x44 + sVar5 * 8 + 4);
    sVar5 = *(short *)((int)self->field25_0x44 + sVar5 * 8);
    local_1c = (int)(sVar5);
    runtime_b2daa(local_120,(*(undefined4 *)((char *)&local_120 + 256)),(int)sVar5);
    local_120[(short)local_1c] = 0;
    astgrid_draw_centered_text(0x19f,(int)(short)local_14,(Menu *)local_120);
    local_18++;
  }
  if ((*(unsigned *)(param_2 + 2) & 2) != 0) {
    local_14 = local_14 + 10;
    psVar6 = *(short **)(param_2 + 0x10);
    sVar5 = *psVar6;
    sVar2 = psVar6[1];
    local_134 = 0x19f - sVar5 / 2;
    awayteam_32b99((int)local_134,(int)(short)local_14,psVar6);
    awayteam_update_span_bounds ((int)local_134,(int)(short)local_14,(int)sVar5 + (int)local_134, (int)sVar2 + (int)(short)local_14);
    local_14 = local_14 + (int)(sVar2) + 10;
    *(int *)(DAT_002107d8 + 0x14) = 0x10 - (sVar2 + 8) / 0x11;
  }
  else {
    *(undefined4 *)(DAT_002107d8 + 0x14) = 0x10;
    local_14 = local_14 + 0x11;
  }
  local_18 = (int)(self->field8_0x10);
  for (; (sVar5 = (short)local_18, sVar5 < self->field9_0x12 && ((short)local_14 < 0x156));
      local_14 = local_14 + 0x11) {
    (*(undefined4 *)((char *)&local_120 + 256)) = *(undefined4 *)((int)self->field25_0x44 + ((int)sVar5 + ((*(undefined4 *)&self->field17_0x30) >> 0x10)) * 8 + 4);
    sVar5 = *(short *)((int)self->field25_0x44 + (((*(undefined4 *)&self->field17_0x30) >> 0x10) + (int)sVar5) * 8);
    local_1c = (int)(sVar5);
    runtime_b2daa(local_120,(*(undefined4 *)((char *)&local_120 + 256)),(int)sVar5);
    local_120[(short)local_1c] = 0;
    awayteam_33e06(200,(int)(short)local_14,(Menu *)local_120);
    local_18++;
  }
  awayteam_restore_draw_state();
  awayteam_update_span_bounds(0xc0,0x37,0x280,0x166);
  return;
}

/** The two source paragraphs in a tricorder database text entry. */
struct ComputerTextSource {
  char reserved_00[8];
  char *heading;
  char *description;
};

/** A bounded slice of the database entry text used by the page renderer. */
struct ComputerPageLine {
  short length;
  short reserved;
  const char *text;
};

/** Scroll position, section sizes, and line index for a computer page. */
struct ComputerPageLines {
  char reserved_00[0x10];
  union {
    int body_state;
    struct {
      short scroll;
      short body_count;
    } body;
  };
  char reserved_14[0x1c];
  union {
    int heading_state;
    struct {
      short reserved;
      short heading_count;
    } heading;
  };
  char reserved_34[0x10];
  ComputerPageLine *lines;
};

/** Index the heading and body lines without copying the entry text.
 *  @note DOS VA 0x56aa6, 680 bytes. */
void computer_index_page_lines(ComputerPageLines *page, const ComputerTextSource *source)
{
  const char *description;
  const char *line;
  const char *scan;
  const char *heading;
  int remaining;
  int length;

  page->body.scroll = 0;
  page->body.body_count = 0;
  page->heading.heading_count = 0;
  heading = source->heading;
  line = heading;
  remaining = strlen(heading);
  line = heading;
  while (remaining != 0 && page->heading.heading_count < (short)0x400) {
    while ((signed char)*line == ' ' || (signed char)*line == '\r') {
      line++;
      remaining--;
    }
    scan = line;
    length = 0;
    if (*scan) {
      do {
        length++;
        scan++;
      } while ((signed char)*scan != '\r' && (short)length < 0x35 && (signed char)*scan != 0);
    }
    if ((short)length == 0x35) {
      while ((signed char)*scan != ' ' && (signed char)*scan != 0 && length > 1) {
        scan--;
        length--;
      }
    }
    page->lines[page->heading_state >> 16].length = (short)length;
    page->lines[page->heading.heading_count++].text = line;
    line += (short)length;
    remaining -= (short)length;
  }

  description = source->description;
  line = description;
  remaining = strlen(description);
  line = description;
  while (remaining != 0 && ((page->body_state >> 16) + (page->heading_state >> 16)) < 0x400) {
    if ((signed char)*line != '\r') {
      while ((signed char)*line == ' ') {
        line++;
        remaining--;
      }
      if (remaining == 0) {
        break;
      }
      scan = line;
      length = 0;
      do {
        length++;
        scan++;
      } while ((signed char)*scan != '\r' && (short)length < 0x35 && (signed char)*scan != 0);
      if ((short)length == 0x35) {
        while ((signed char)*scan != ' ' && (signed char)*scan != 0 && length > 1) {
          scan--;
          length--;
        }
      }
    }
    else {
      if ((signed char)line[1] == '\r') {
        length = 2;
      }
      else {
        length = 1;
      }
    }
    page->lines[(page->heading_state >> 16) + (page->body_state >> 16)].length = (short)length;
    page->lines[page->body.body_count++ + (page->heading_state >> 16)].text = line;
    line += (short)length;
    remaining -= (short)length;
  }
}

/** Temporary lines and wrapping state for the tricorder text display. */
struct ComputerTextFrame {
  char unbroken_word;
  char alignment_pad[3];
  char *lines[320];
  char line[256];
  char *line_start;
  char *line_end;
  char *heading;
  int remaining_chars;
  char dos_return_slot[4];  /**< Original frame space for the temporary return value. */
};

/** Wrap an entry into the null-terminated line array read by the tricorder.
 *  @note DOS VA 0x56d4e, 815 bytes. */
void *computer_wrap_tricorder_text(int panel, const ComputerTextSource *source, int pixel_width)
{
  ComputerTextFrame frame;
  char *description;
  int line_count;
  void *result;
  int line_chars;

  /* Reserve space for the terminator in the fixed-width line buffer. */
  if (pixel_width > (int)(sizeof(frame.line) - 1) * 8) {
    pixel_width = (sizeof(frame.line) - 1) * 8;
  }
  line_count = 0;
  frame.heading = source->heading;
  frame.line_start = frame.heading;
  frame.remaining_chars = strlen(frame.heading);
  frame.line_start = frame.heading;
  while (line_count < 319 && frame.remaining_chars != 0) {
    while (*frame.line_start == ' ' || (signed char)*frame.line_start == '\r') {
      frame.line_start++;
      frame.remaining_chars--;
    }
    frame.line_end = frame.line_start;
    line_chars = 0;
    if (*frame.line_end) {
      do {
        line_chars++;
        frame.line_end++;
      } while ((signed char)*frame.line_end != '\r' && (short)line_chars < pixel_width / 8 &&
               (signed char)*frame.line_end != 0);
    }
    if ((short)line_chars == pixel_width / 8) {
      while (*frame.line_end != ' ' && (signed char)*frame.line_end != 0 && line_chars > 1) {
        frame.line_end--;
        line_chars--;
      }
    }
    runtime_b2daa(frame.line, frame.line_start, (int)(short)line_chars);
    frame.line[(short)line_chars] = 0;
    frame.lines[line_count++] = util_27a08(frame.line);
    frame.line_start += (short)line_chars;
    frame.remaining_chars -= (short)line_chars;
  }

  description = source->description;
  frame.line_start = description;
  frame.remaining_chars = strlen(description);
  frame.line_start = description;
  while (line_count < 319 && frame.remaining_chars != 0 && ((*(int *)(panel + 0x10) >> 16) + (*(int *)(panel + 0x30) >> 16)) < 0x400) {
    if ((signed char)*frame.line_start != '\r') {
      while (*frame.line_start == ' ') {
        frame.line_start++;
        frame.remaining_chars--;
      }
      if (!frame.remaining_chars) {
        break;
      }
      frame.line_end = frame.line_start;
      line_chars = 0;
      frame.unbroken_word = 1;
      do {
        line_chars++;
        frame.line_end++;
        if (*frame.line_end == ' ') {
          frame.unbroken_word = 0;
        }
      } while ((signed char)*frame.line_end != '\r' && (short)line_chars < pixel_width / 8 &&
               (signed char)*frame.line_end != 0);
      if ((short)line_chars == pixel_width / 8) {
        while (*frame.line_end != ' ' && (signed char)*frame.line_end != 0 && !frame.unbroken_word) {
          frame.line_end--;
          line_chars--;
        }
      }
    }
    else {
      if ((signed char)frame.line_start[1] == '\r') {
        line_chars = 2;
      }
      else {
        line_chars = 1;
      }
    }
    runtime_b2daa(frame.line, frame.line_start, (int)(short)line_chars);
    frame.line[(short)line_chars] = 0;
    frame.lines[line_count++] = util_27a08(frame.line);
    frame.line_start += (short)line_chars;
    frame.remaining_chars -= (short)line_chars;
  }
  frame.lines[line_count++] = 0;
  result = util_alloc_zeroed_b(line_count * 4, "..\\astro\\computer.cpp", 0x5f4);
  memcpy(result, frame.lines, line_count * 4);
  return result;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x5707d, 98 bytes. */
void computer_5707d(int param_1,undefined4 param_2,undefined4 param_3)

{
  if ((signed char)param_3 != '\0') {
    awayteam_329bc(0x58,(short)param_2 * 0x17 + 0x42,*(undefined4 *)(*(int *)(param_1 + 4) + 4));
  }
  else {
    awayteam_329bc(0x58,(short)param_2 * 0x17 + 0x42,**(undefined4 **)(param_1 + 4));
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x570df, 410 bytes. */
void computer_570df(int param_1)

{
  int local_28;
  short *local_24;
  undefined1 *local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  if ((*(int *)(param_1 + 0x32) >> 0x10 != -1) && (*(signed char *)((*(int *)(param_1 + 0x32) >> 0x10) * 8 + param_1 + 0xba) != (signed char)'\0')) {
    computer_5707d(param_1,*(int *)(param_1 + 0x32) >> 0x10,0);
    *(undefined2 *)(param_1 + 0x34) = 0xffff;
  }
  local_14 = 0xe;
  while (*(signed char *)(local_14 * 8 + param_1 + 0xba) != (signed char)'\0') {
    local_14--;
  }
  local_28 = (int)local_14;
  while (local_28 = local_28 + 1, local_28 < 0xf) {
    *(undefined4 *)(local_28 * 8 + param_1 + 0xb4) = 0;
    *(undefined1 *)(local_28 * 8 + param_1 + 0xb8) = 0;
    *(undefined1 *)(local_28 * 8 + param_1 + 0xb9) = 0;
    *(undefined1 *)(local_28 * 8 + param_1 + 0xba) = 0;
  }
  local_24 = *(short **)(local_14 * 8 + param_1 + 0xb4);
  local_18 = *(short *)(param_1 + 10);
  local_1c = local_14 + 1;
  for (local_28 = 0; local_28 < *local_24; local_28++) {
    if ((local_1c < 0xf)) {
      local_20 = *(undefined1 **)(local_24 + local_18 * 2 + 10);
      if (((local_20[2] & 1) == 0)) {
        *(undefined4 *)(local_1c * 8 + param_1 + 0xb4) = *(undefined4 *)(local_24 + local_18 * 2 + 10);
        *(undefined1 *)(local_1c * 8 + param_1 + 0xb9) = 1;
        *(undefined1 *)(local_1c * 8 + param_1 + 0xb8) = *local_20;
        *(undefined1 *)(local_1c * 8 + param_1 + 0xba) = 1;
        local_1c++;
          }
    }
    local_18++;
  }
  return;
}

/** @brief Update one entry's bit in the computer database visibility bitset.
 *  @note DOS VA 0x57279, 80 bytes. */
void computer_set_entry_hidden(int computer,undefined4 entry_id,char hidden)
{
  byte entry_mask;
  byte *visibility_byte;
  
  visibility_byte = (byte *)(computer + 300 + ((int)(short)entry_id >> 3));
  entry_mask = '\x01' << ((byte)entry_id & 7);
  if ((signed char)hidden != '\0') {
    *visibility_byte = *visibility_byte | entry_mask;
  }
  else {
    *visibility_byte = *visibility_byte & ~entry_mask;
  }
}

/** @brief (not yet identified)
 *  @relates Menu
 *  @note DOS VA 0x57381, 365 bytes. */
void computer_57381(Menu *self)

{
  signed char local_20;
  int *local_2c;
  short *psVar4;
  short sVar2;
  short sVar1;
  
  runtime_b1b79(0x139);
  for (sVar1 = 0; (int)sVar1 < self->field22_0x38; sVar1++) {
    local_20 = (byte)sVar1;
    psVar4 = (short *)(self->field23_0x3c[sVar1] + (int)self->field16_0x2c);
    if (((&self->field_0x12c)[(int)sVar1 >> 3] & '\x01' << (local_20 & 7)) != 0) {
      *(byte *)(psVar4 + 1) |= 1;
    }
    else {
      if (self->field728_0x354 == 100) {
        *(byte *)(psVar4 + 1) &= 0xfe;
      }
      else {
        if ((int)crt_rand() % 100 >= self->field728_0x354) {
          *(byte *)(psVar4 + 1) |= 1;
        }
        else {
          *(byte *)(psVar4 + 1) &= 0xfe;
        }
      }
    }
    if (*(int *)(psVar4 + 2) != 0) {
      *(int *)(psVar4 + 2) = *(int *)(psVar4 + 2) + (int)self->field16_0x2c;
    }
    if (*(int *)(psVar4 + 4) != 0) {
      *(int *)(psVar4 + 4) = *(int *)(psVar4 + 4) + (int)self->field16_0x2c;
    }
    if (*(int *)(psVar4 + 6) != 0) {
      *(int *)(psVar4 + 6) = *(int *)(psVar4 + 6) + (int)self->field16_0x2c;
    }
    if (*(int *)(psVar4 + 8) != 0) {
      *(int *)(psVar4 + 8) = *(int *)(psVar4 + 8) + (int)self->field16_0x2c;
    }
    local_2c = (int *)(psVar4 + 10);
    for (sVar2 = 0; sVar2 < *psVar4; sVar2++) {
      *local_2c = *local_2c + (int)self->field16_0x2c;
      local_2c++;
    }
  }
  return;
}

int saveio_compstat(undefined4 param_1,int param_2)

{
  int local_14;
  
  local_14 = -1;
  if (param_2 == 0) {
    if (runtime_b1123(DAT_002107d8 + 300,0x21c,1,param_1) == 1) {
      local_14 = 0x21c;
    }
  }
  else if ((param_2 == 0x21c) && (runtime_b0dcd(DAT_002107d8 + 300,0x21c,1,param_1) == 1)) {
    local_14 = param_2;
  }
  return local_14;
}

void computer_57574(Menu *self)

{
  
  self->field11_0x18 = g_space_env_a;
  self->field12_0x1c = (undefined *)sound_load_sample("level2.mac",0,0);
  self->field13_0x20 = g_space_env_b;
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x575d8, 55 bytes. */
struct Comp575d8 { char pad[0x2c]; int base; char pad2[0xc]; int *tbl; };
int computer_575d8(Comp575d8 *self, int idx)
{
  int t;
  t = self->base + self->tbl[idx];
  return t;
}

#ifndef HAVE_BLK_8
#define HAVE_BLK_8 1
struct BLK_8 { unsigned long d[2]; };
#endif
/** @brief Records a reading (once; newest first at db +0x22c), unhides its folder and entry, and loads the entry
 *  @see docs/engine/vm-functions.md
 *  @note DOS VA 0x5760f, 587 bytes. */
void * computer_5760f(int param_1,int param_2)

{
  undefined4 uVar1;
  int iVar2;
  int iVar3;
  void *local_38;
  int local_34;
  int local_30;
  int local_2c;
  int local_28;
  undefined4 local_24;
  int local_20;
  size_t local_1c;
  void *local_18;
  signed char local_14;
  
  if (param_2 == -1) {
    local_38 = (void *)0x0;
  }
  else {
    local_14 = '\0';
    for (local_20 = 0; local_20 < *(int *)(param_1 + 0x22c); local_20++) {
      if (*(int *)(local_20 * 8 + param_1 + 0x234) == param_2) {
        local_14 = '\x01';
      }
    }
    local_28 = computer_54ba8(param_2);
    local_24 = computer_54c15(param_2);
    if (local_28 == -1) {
      uVar1 = config_error_exit_code();
      sttng_fatal_error(1,"Internal Error\n",uVar1);
    }
    if (!(local_14)) {
      computer_set_entry_hidden(param_1,(int)(short)local_28,0);
      computer_set_entry_hidden(param_1,(int)(short)local_24,0);
      *(int *)(param_1 + 0x22c) = *(int *)(param_1 + 0x22c) + 1;
      for (local_20 = *(int *)(param_1 + 0x22c) + -2; -1 < local_20; local_20--) {
        iVar2 = local_20 * 8 + param_1;
        iVar3 = local_20 * 8 + param_1;
        *(BLK_8 *)(iVar3 + 0x238) = *(BLK_8 *)(iVar2 + 0x230);
      }
      *(int *)(param_1 + 0x234) = param_2;
    }
    local_2c = resmgr_21699("computer.db",&local_1c);
    resmgr_216d2(local_2c,param_1 + 0x38,4);
    resmgr_2170f(local_2c,local_28 * 4 + 4,0);
    resmgr_216d2(local_2c,&local_34,4);
    resmgr_216d2(local_2c,&local_30,4);
    local_1c = local_30 - local_34;
    local_18 = _ncalloc(local_1c,"CMPENTRY","..\\astro\\computer.cpp",0x738);
    resmgr_2170f(local_2c,(*(int *)(param_1 + 0x38) + 1) * 4 + 4 + local_34,0);
    resmgr_216d2(local_2c,local_18,local_1c);
    resmgr_2173a(local_2c);
    if (*(int *)((char *)local_18 + 4) != 0) {
      *(int *)((char *)local_18 + 4) = (int)local_18 + (*(int *)((char *)local_18 + 4) - local_34);
    }
    if (*(int *)((char *)local_18 + 8) != 0) {
      *(int *)((char *)local_18 + 8) = (int)local_18 + (*(int *)((char *)local_18 + 8) - local_34);
    }
    if (*(int *)((char *)local_18 + 0xc) != 0) {
      *(int *)((char *)local_18 + 0xc) = (int)local_18 + (*(int *)((char *)local_18 + 0xc) - local_34);
    }
    if (*(int *)((char *)local_18 + 0x10) != 0) {
      *(int *)((char *)local_18 + 0x10) = (int)local_18 + (*(int *)((char *)local_18 + 0x10) - local_34);
    }
    local_38 = local_18;
  }
  return local_38;
}
