/** @file awaycurs.cpp */

#define NOPROTO_awaycurs_get_dat_20fdcc
#define NOPROTO_awaycurs_idle_chatter
#define NOPROTO_awaycurs_3d61a
#define NOPROTO_awaycurs_3d483

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
/* rand() (DOS 0xb1b57, clib3s.lib) is declared extern "C" in <stdlib.h>. */
undefined4 awaycurs_get_dat_20fdcc(void);
void awaycurs_idle_chatter(void);
void awaycurs_3d61a(void);

int runtime_b1809(...);
int runtime_b186c(...);
int runtime_b55b8(...);
int runtime_b595a(...);
void awaycurs_3d483(void);

void awaycurs_bad_timer_val(uint param_1,uint param_2)

{
  int local_20;
  int local_1c;
  uint local_18;
  undefined1 local_14 [4];
  
  local_18 = 0xffffffff;
  if ((param_1 == 0xffffffff) && (param_2 == 0xffffffff)) {
    return;
  }
  if (param_1 < 0xfffffffe) {
    DAT_0020fdcc = param_1;
  }
  else if (param_1 != 0xffffffff) {
    DAT_0020fdcc = 0xffffffff;
  }
  if (0xfffffffd < param_2) {
    if (param_2 != 0xffffffff) {
      DAT_0020fdd0 = 0;
      return;
    }
    awaycurs_3cfa9(0xffffffff,*(undefined4 *)&g_vmstate->field_0xe4,local_14,&local_18);
    if (local_18 == 0xffffffff) {
      mono_print("Bad timer val in advice timer for %d\n",param_1);
      return;
    }
    param_2 = local_18;
  }
  if ((*(int *)&g_vmstate->field_0xe4 == 0) && (g_difficulty == 1)) {
    param_2 = param_2 << 1;
  }
  DAT_0020fdd4 = g_game_clock + param_2 * 0x123;
  DAT_0020fdd0 = param_2;
  return;
}

/** @brief (inferred [inf]) contains the string "[dec] trivial body: return DAT_0020fdcc"
 *  @note DOS VA 0x3cdd5, 30 bytes. */
undefined4 awaycurs_get_dat_20fdcc(void)

{
  return DAT_0020fdcc;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3cdf3, 99 bytes. */
char * awaycurs_3cdf3(char *param_1,int param_2)

{
  char *local_18;
  int local_14;
  
  for (; (*param_1 != '\n' && (*param_1 != '\0')); param_1 = param_1 + 1) {
    if (*param_1 == param_2) {
      return param_1;
    }
  }
  if (*param_1 == param_2) {
    local_18 = param_1;
  }
  else {
    local_18 = (char *)0x0;
  }
  return local_18;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3ce56, 68 bytes. */
uint awaycurs_3ce56(uint *param_1,uint param_2)

{
  char *pcVar1;
  
  do {
    pcVar1 = (char *)*param_1;
    *param_1 = *param_1 + 1;
    if (*pcVar1 == '\n') {
      return *param_1;
    }
  } while (*param_1 < param_2);
  return 0;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3ce9a, 271 bytes. */
undefined4 awaycurs_3ce9a(undefined4 param_1,int param_2,undefined4 param_3)

{
  undefined4 local_14;
  
  local_14 = param_1;
  do {
    if (runtime_b55b8(local_14) == param_2) {
      if (awaycurs_3ce56(&local_14,param_3) == 0) {
        return 0;
      }
      return local_14;
    }
    if (awaycurs_3ce56(&local_14,param_3) == 0) {
      return 0;
    }
    while (awaycurs_3cdf3(local_14,0x23) == (char *)0x0) {
      if (runtime_b186c(local_14,"EOF",3) == 0) {
        return 0;
      }
      if (awaycurs_3ce56(&local_14,param_3) == 0) {
        return 0;
      }
    }
    if (awaycurs_3ce56(&local_14,param_3) == 0) {
      return 0;
    }
  } while (runtime_b186c(local_14,"EOF",3) != 0);
  return 0;
}

extern char * PTR_s_ANYONE_00159838;
/** @brief (not yet identified)
 *  @note DOS VA 0x3cfa9, 589 bytes. */
char * awaycurs_3cfa9(int param_1,int param_2,undefined4 *param_3,int *param_4)

{
  char *local_2c;
  uint local_28;
  int local_24;
  char *local_20;
  int local_1c;
  uint local_18;
  uint local_14;
  
  if (DAT_0020fdcc == -1) {
    return (char *)0x0;
  }
  local_1c = *(int *)&g_vmstate->field_0xe0 + *(int *)&g_vmstate->field_0xdc;
  local_20 = (char *)awaycurs_3ce9a(*(undefined4 *)&g_vmstate->field_0xdc,DAT_0020fdcc,local_1c);
  if (local_20 != (char *)0x0) {
    *param_4 = runtime_b55b8(local_20);
    local_28 = (uint)(param_2 == 2);
    local_14 = local_28;
    if (awaycurs_3ce56(&local_20,local_1c) != 0) {
      local_18 = 0;
      while (local_18 != local_14) {
        while (awaycurs_3cdf3(local_20,0x7e) == (char *)0x0) {
          if ((runtime_b186c(local_20,"EOF",3) == 0) || (awaycurs_3ce56(&local_20,local_1c) == 0)) {
            return (char *)0x0;
          }
        }
        local_18++;
        if (awaycurs_3ce56(&local_20,local_1c) == 0) {
          return (char *)0x0;
        }
      }
      local_2c = awaycurs_3cdf3(local_20,0x2c);
      if (local_2c == (char *)0x0) {
        return (char *)0x0;
      }
      while ((*local_20 != '#' && (*local_20 != '~'))) {
        for (local_18 = 0; local_18 < 10; local_18++) {
          if (runtime_b1809(local_20,(&PTR_s_ANYONE_00159838)[local_18 * 2],strlen((&PTR_s_ANYONE_00159838)[local_18 * 2])) == 0) {
            if (*(int *)(&DAT_0015983c + local_18 * 8) == param_1) {
              do {
                local_2c++;
              } while (*local_2c == ' ');
              *param_3 = (undefined4)(awaycurs_3cdf3(local_20,10) + (-1 - (int)local_2c));
              return local_2c;
            }
            break;
          }
        }
        if ((awaycurs_3ce56(&local_20,local_1c) == 0) || (local_2c = awaycurs_3cdf3(local_20,0x2c), local_2c == (char *)0x0)) {
          return (char *)0x0;
        }
      }
    }
  }
  return (char *)0x0;
}

#define g_away_cursor_mode     DAT_0020fdcc /**< DOS 0x20fdcc: current away-team cursor mode (-1 = inactive) */
#define g_chatter_interval_sec DAT_0020fdd0 /**< DOS 0x20fdd0: idle chatter interval in seconds (0 = disabled) */
#define g_next_chatter_tick    DAT_0020fdd4 /**< DOS 0x20fdd4: next g_game_clock tick to trigger idle chatter */

enum { AWAYCURS_TICKS_PER_SECOND = 0x123 };
/** @brief Periodic idle chatter trigger for away-team members: when the idle timer expires,
 *  picks a random away-team member who has an eligible idle remark and speaks it via talk_string().
 *  @note [asm] DOS VA 0x3d1f6, 379 bytes. */
void awaycurs_idle_chatter(void)

{
  signed char party_ids[16];
  int unused_zero;
  int screen_x;
  int party_count;
  undefined4 *crew_node;
  int chosen_idx;
  uint current_tick;
  undefined1 *crew_obj;
  int remaining;
  int screen_y;

  if (g_chatter_interval_sec == 0 || g_away_cursor_mode == -1) {
    return;
  }
  current_tick = g_game_clock;
  if (current_tick < g_next_chatter_tick) {
    return;
  }
  unused_zero = 0;
  party_count = 0;
  for (crew_node = *(undefined4 **)((char *)g_vmstate + 0x7c); crew_node != (undefined4 *)0x0; crew_node = (undefined4 *)crew_node[2], party_count++) {
    crew_obj = (undefined1 *)*crew_node;
    party_ids[party_count] = (signed char)*crew_obj;
  }
  for (remaining = party_count - 1; remaining >= 0; --remaining) {
    chosen_idx = rand() % (remaining + 1);
    if (awaycurs_3cfa9(party_ids[chosen_idx], *(undefined4 *)((char *)g_vmstate + 0xe4), &screen_x, &screen_y) != 0) {
      break;
    }
    party_ids[chosen_idx] = party_ids[remaining];
  }
  if ((remaining >= 0) & (party_count == 4)) {
    crew_obj = (undefined1 *)object_find(party_ids[chosen_idx]);
    if (crew_obj != (undefined1 *)0x0) {
      talk_string(*(undefined4 *)((char *)g_vmstate + 0x24), crew_obj, party_ids[chosen_idx], "!0", -1, -1, -1);
    }
  }
  g_next_chatter_tick = g_game_clock + g_chatter_interval_sec * AWAYCURS_TICKS_PER_SECOND;
}

void awaycurs_3d380(int *param_1)

{
  mouse_hide();
  if (PTR_DAT_001583b8 != &DAT_001583e8) {
    awayteam_dpmi_int31((Menu *)PTR_DAT_001583b8,DAT_0020fea4);
  }
  DAT_001583a8 = (int)(short)*param_1;
  DAT_001583ac = *param_1 >> 0x10;
  DAT_001583b0 = *(int *)((char *)param_1 + 2) >> 0x10;
  DAT_001583b4 = param_1[1] >> 0x10;
  PTR_DAT_001583b8 = (undefined *)param_1[2];
  DAT_0020fea4 = DAT_001583a8 * DAT_001583ac * 2;
  if ((Menu *)PTR_DAT_001583b8 != (Menu *)&DAT_001583e8) {
    awayteam_359be((Menu *)PTR_DAT_001583b8,DAT_0020fea4);
  }
  mouse_show();
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3d42f, 84 bytes. */
void awaycurs_3d42f(undefined2 *param_1)

{
  *param_1 = (undefined2)DAT_001583a8;
  param_1[1] = (undefined2)DAT_001583ac;
  param_1[2] = DAT_001583b0;
  param_1[3] = DAT_001583b4;
  *(undefined **)(param_1 + 4) = (undefined *)(PTR_DAT_001583b8);
  return;
}

void awaycurs_3d483(void)

{
  int local_24;
  undefined1 local_20 [4];
  void *local_1c;
  Menu *local_18;
  Menu *local_14;
  
  DAT_0020fe9c = (undefined4)(_ncalloc(0xc7c8,0xf463c));
  if (DAT_0020fe9c != 0) {
    local_1c = (void *)(DAT_0020fe9c);
    local_18 = (Menu *)resmgr_2160c("cursor.dat",(SCRIPT *)local_20);
    local_14 = local_18;
    for (local_24 = 0; local_24 < 0xc; local_24++) {
      *(void **)(&DAT_00159890 + local_24 * 0xc) = local_1c;
      awayteam_33cdc(local_14,*(undefined4 *)(&DAT_00159890 + local_24 * 0xc));
      local_14 = (Menu *)((int)&local_14->field728_0x354 + 3);
      local_1c = (void *)((int)local_1c + 0x6a6);
    }
    resmgr_free(local_18);
    local_18 = (Menu *)resmgr_2160c("waitcurs.dat",(SCRIPT *)local_20);
    local_14 = local_18;
    for (local_24 = 0; local_24 < 0xf; local_24++) {
      *(void **)(&DAT_0020fdf0 + local_24 * 0xc) = local_1c;
      *(undefined2 *)(&DAT_0020fde8 + local_24 * 0xc) = 0x20;
      *(undefined2 *)(&DAT_0020fdea + local_24 * 0xc) = 0x20;
      *(undefined2 *)(&DAT_0020fdec + local_24 * 0xc) = 0x10;
      *(undefined2 *)(&DAT_0020fdee + local_24 * 0xc) = 0x10;
      awayteam_33cdc(local_14,*(undefined4 *)(&DAT_0020fdf0 + local_24 * 0xc));
      local_14 = (Menu *)&local_14[1].field_0xac;
      local_1c = (void *)((int)local_1c + 0x800);
    }
    resmgr_free(local_18);
    DAT_0020feb0 = (undefined2)DAT_001583a8;
    DAT_0020feb2 = (undefined2)DAT_001583ac;
    DAT_0020feb4 = DAT_001583b0;
    DAT_0020feb6 = DAT_001583b4;
    DAT_0020feb8 = (undefined4)(PTR_DAT_001583b8);
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3d61a, 119 bytes. */
void awaycurs_3d61a(void)

{
  if (DAT_0020fe9c != 0) {
    sprite_free(DAT_0020fe9c,"..\\objects\\awaycurs.cpp",0xae);
    DAT_0020fe9c = 0;
    if (DAT_0020fec4 != 0) {
      sprite_free(DAT_0020fec4,"..\\objects\\awaycurs.cpp",0xb3);
      DAT_0020fec4 = 0;
    }
    awaycurs_3d380(&DAT_0020feb0);
  }
  return;
}

void awaycurs_3d691(int param_1,int param_2)

{
  int local_1c;
  int local_18;
  int local_14;
  
  local_14 = param_1;
  if (param_1 < 1) {
    if (-2 < param_1) {
      if (param_1 < 0) {
        awaycurs_3d380(&DAT_0020feb0);
        return;
      }
      local_1c = 0;
    }
  }
  else if (param_1 <= 1) {
    local_1c = 6;
  }
  else if (param_1 < 3) {
    local_1c = 4;
  }
  else if (param_1 <= 3) {
    local_1c = 2;
    if (DAT_001597cc != -1) {
      return;
    }
  }
  else if ((7 < param_1) && (param_1 <= 0xb)) {
    local_1c = param_1;
  }
  if (param_2 != 0) {
    local_1c++;
  }
  if ((local_1c != DAT_0020fea0) || (PTR_DAT_001583b8 != *(undefined **)(&DAT_00159890 + local_1c * 0xc))) {
    DAT_0020fea0 = local_1c;
    awaycurs_3d380(&DAT_00159888 + local_1c * 0xc);
  }
  return;
}

int awaycurs_3d791(int param_1)

{
  int iVar1;
  
  if (param_1 > 0) {
    if (0x13 < DAT_0020fed4) {
      sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
    }
    *(int *)(&DAT_0020ffc8 + DAT_0020fed4 * 4) = DAT_0020feac;
    iVar1 = DAT_0020fed4;
    DAT_0020feac = 0;
    DAT_0020fed4 = DAT_0020fed4 + 1;
    awaycurs_3d42f(&DAT_0020fed8 + iVar1 * 0xc);
    if (DAT_0020feb8 != 0) {
      awaycurs_3d380(&DAT_0020feb0);
    }
  }
  else {
    if ((param_1 == 0) && (0 < DAT_0020fed4)) {
      DAT_0020fed4 = DAT_0020fed4 + -1;
      if (*(int *)(&DAT_0020fee0 + DAT_0020fed4 * 0xc) != 0) {
        awaycurs_3d380(&DAT_0020fed8 + DAT_0020fed4 * 0xc);
      }
      DAT_0020feac = *(int *)(&DAT_0020ffc8 + DAT_0020fed4 * 4);
      if ((DAT_0020feac != 0) && (!(DAT_0020fea8))) {
        DAT_0020feac = 0;
      }
    }
  }
  return DAT_0020fed4;
}

void awaycurs_3d89d(int param_1,undefined4 param_2)

{
  Menu *self;
  int local_28;
  uint local_24;
  int local_20;
  short *local_1c;
  int local_18;
  int local_14;
  
  if (DAT_0020fec4 != 0) {
    for (local_14 = 0; local_14 < DAT_0020fed4; local_14 = local_14 + 1) {
      if ((uint)*(int *)(&DAT_0020fee0 + local_14 * 0xc) == DAT_0020fec4) {
        *(undefined4 *)(&DAT_0020fee0 + local_14 * 0xc) = 0;
      }
    }
    sprite_free(DAT_0020fec4,"..\\objects\\awaycurs.cpp",0x12e);
    DAT_0020fec4 = (undefined4)((void *)0x0);
  }
  DAT_001597cc = param_2;
  if (param_1 == 0) {
    if (DAT_0020feb8 == 0) {
      awaycurs_3d42f(&DAT_0020feb0);
    }
    DAT_0020fed0 = (undefined4)((void *)0x0);
    awaycurs_3d380(&DAT_0020feb0);
    return;
  }
  if ((sprite_2763c(param_1) < 5) || (sprite_27618(param_1) < 5)) {
    sprite_2619f(param_1);
    if ((sprite_2763c(param_1) <= 5) || (sprite_27618(param_1) <= 5)) {
      sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
    }
  }
  local_1c = (short *)awaycurs_3dcb0(param_1);
  (*(undefined2 *)((char *)&DAT_0020febc + 0)) = (short)sprite_2763c(param_1);
  (*(undefined2 *)((char *)&DAT_0020febc + 2)) = (short)sprite_27618(param_1);
  if (*local_1c != 0) {
    local_20 = *local_1c;
  }
  else {
    local_20 = (short)(sprite_2763c(param_1) / 2);
  }
  DAT_0020fec0 = CONCAT22((*(undefined2 *)((char *)&DAT_0020fec0 + 2)),local_20);
  if (local_1c[1] != 0) {
    local_24 = (undefined2)((uint)*(undefined4 *)local_1c >> 0x10);
  }
  else {
    local_24 = (undefined2)(sprite_27618(param_1) / 2);
  }
  DAT_0020fec0 = CONCAT22(local_24,(undefined2)DAT_0020fec0);
  DAT_0020fec4 = (undefined4)(_ncalloc((int)(*(undefined2 *)((char *)&DAT_0020febc + 2)) * (int)(short)DAT_0020febc * 2,0xf46db));
  if (DAT_0020fec4 == 0) {
    sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
  }
  local_18 = awaycurs_3dc90(param_1);
  if (local_18 == 0) {
    sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
  }
  self = (Menu *)(util_alloc_zeroed_b((int)(short)DAT_0020febc * (int)(*(undefined2 *)((char *)&DAT_0020febc + 2)) + 0x14, "..\\objects\\awaycurs.cpp",0x147));
  awayteam_333ad((int)(short)DAT_0020febc,(int)(*(undefined2 *)((char *)&DAT_0020febc + 2)),local_18,self);
  awayteam_33cdc(self,DAT_0020fec4);
  awaycurs_3d380(&DAT_0020febc);
  DAT_0020fec8 = DAT_0020febc;
  DAT_0020fecc = DAT_0020fec0;
  DAT_0020fed0 = DAT_0020fec4;
  util_free(self);
  return;
}

void awaycurs_3db6a(undefined4 param_1)

{
  bool local_14;
  int local_18;
  
  if ((byte)param_1 == 0) {
    if (!!(DAT_0020fea8)) {
      awaycurs_3d380(&DAT_0020fdd8);
      DAT_0020fea8 = '\0';
    }
    DAT_0020feac = 0;
  }
  else if ((byte)param_1 < 2) {
    if (DAT_0020feac == 0) {
      DAT_0020feac = g_game_clock + 100;
    }
  }
  else if (((((byte)param_1 == 2) && (DAT_0020feac != 0)) && (DAT_0020feac < g_game_clock)) && (local_14 = awayteam_3575c(), local_14)) {
    if (!(DAT_0020fea8)) {
      awaycurs_3d42f(&DAT_0020fdd8);
      DAT_0020fea8 = '\x01';
    }
    DAT_0020feac = g_game_clock + 100;
    DAT_0020fde4 = (DAT_0020fde4 + 1) % 0xf;
    awaycurs_3d380(&DAT_0020fde8 + DAT_0020fde4 * 0xc);
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3dc90, 31 bytes. */
undefined4 awaycurs_3dc90(int param_1)

{
  return *(undefined4 *)(param_1 + 0x58);
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3dcb0, 31 bytes. */
int awaycurs_3dcb0(int param_1)

{
  return param_1 + 100;
}

/** @brief Closest point on a segment (clamped projection) and its distance
 *  @see docs/engine/away-mission.md
 *  @note DOS VA 0x3dcd0, 374 bytes. */
int awaycurs_3dcd0(int param_1,int param_2,int param_3,int param_4,int param_5,int param_6,
                int *param_7,int *param_8)

{
  double dVar1;
  int *extraout_EAX;
  int *extraout_EAX_00;
  
  dVar1 = (double)((param_2 - param_6) * (param_2 - param_4) - (param_3 - param_1) * (param_1 - param_5)) / ((double)((param_4 - param_2) * (param_4 - param_2)) + (double)((param_3 - param_1) * (param_3 - param_1)));
  if (0.0 > dVar1) {
    *param_7 = param_1;
    *param_8 = param_2;
  }
  else {
    if (dVar1 > 1.0) {
      *param_7 = param_3;
      *param_8 = param_4;
    }
    else {
      *extraout_EAX = (int)ROUND(__CHP(g_x87_lost));
      *extraout_EAX_00 = (int)ROUND(__CHP(g_x87_lost));
    }
  }
  sqrt((double)((*param_8 - param_6) * (*param_8 - param_6)) + (double)((*param_7 - param_5) * (*param_7 - param_5)));
  return (int)ROUND(__CHP(g_x87_lost));
}

/** @brief Segment/segment intersection (returns -1,-1 for none)
 *  @see docs/engine/away-mission.md
 *  @note DOS VA 0x3de46, 322 bytes. */
void awaycurs_3de46(int param_1,int param_2,int param_3,int param_4,int param_5,int param_6,
                 int param_7,int param_8,undefined4 *param_9,undefined4 *param_10)

{
  int *extraout_EAX_00;
  int *extraout_EAX;
  float fVar2;
  float fVar1;
  
  fVar1 = (float)((param_3 - param_1) * (param_8 - param_6) - (param_7 - param_5) * (param_4 - param_2));
  if (ABS(fVar1) == 0.0) {
    *param_9 = 0xffffffff;
    *param_10 = 0xffffffff;
  }
  else {
    fVar2 = (float)((param_2 - param_6) * (param_7 - param_5) - (param_8 - param_6) * (param_1 - param_5)) / fVar1;
    fVar1 = (float)((param_2 - param_6) * (param_3 - param_1) - (param_4 - param_2) * (param_1 - param_5)) / fVar1;
    if ((((fVar2 < 0.0) || (1.0 < fVar2)) || (fVar1 < 0.0)) || (1.0 < fVar1)) {
      *param_9 = 0xffffffff;
      *param_10 = 0xffffffff;
    }
    else {
      *extraout_EAX = (int)ROUND(__CHP(g_x87_lost));
      *extraout_EAX_00 = (int)ROUND(__CHP(g_x87_lost));
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3df88, 93 bytes. */
int awaycurs_3df88(int param_1,int param_2,int param_3,int param_4)

{
  float10 fVar1;
  
  sqrt((double)((param_3 - param_1) * (param_3 - param_1) + (param_4 - param_2) * (param_4 - param_2)));
  fVar1 = __CHP(g_x87_lost);
  return (int)ROUND(fVar1);
}

/** @brief Pulls a point into a region: if the point is on a vertex it is kept, otherwise it tries offsets in growing squares up to 10 px until the point is inside. Prints "Didn't find region"
 *  @see docs/engine/away-mission.md
 *  @note DOS VA 0x3dfe5, 283 bytes. */
undefined4 awaycurs_3dfe5(int *param_1,int *param_2,int param_3)

{
  int local_24;
  int local_20;
  int local_1c;
  bool bVar3;
  uint extraout_var;
  
  local_24 = 0;
  while( true ) {
    if (**(int **)(param_3 + 4) >> 0x18 <= local_24) {
      local_24 = 1;
      do {
        if (10 < local_24) {
          mono_print("Didn\'t find region.\n");
          return 0;
        }
        for (local_20 = -local_24; local_20 <= local_24; local_20 = local_20 + 1) {
          for (local_1c = -local_24; local_1c <= local_24; local_1c = local_1c + 1) {
            bVar3 = awaycurs_3f3e4(*(undefined4 *)(param_3 + 4),(*param_1) + local_20,(*param_2) + local_1c);
            if ((int)(bVar3) != 0) {
              *param_1 = (*param_1) + local_20;
              *param_2 = (*param_2) + local_1c;
              return 1;
            }
          }
        }
        local_24 = local_24 + 1;
      } while( true );
    }
    if ((*(int *)(*(int *)(param_3 + 4) + local_24 * 6 + 2) >> 0x10 == *param_1) && (*(int *)(*(int *)(param_3 + 4) + local_24 * 6 + 4) >> 0x10 == *param_2)) break;
    local_24 = local_24 + 1;
  }
  return 1;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3e100, 425 bytes. */
short * awaycurs_3e100(undefined4 *param_1,undefined4 *param_2)

{
  undefined4 local_44;
  undefined4 local_40 [2];
  int local_38;
  int local_34;
  short *local_30;
  short *local_2c;
  short *local_28;
  int local_24;
  int local_20;
  undefined4 local_1c;
  undefined4 local_18;
  char *local_14;
  
  local_30 = *(short **)&g_vmstate->field_0xd4;
  local_2c = (short *)0x0;
  local_28 = (short *)0x0;
  local_1c = *param_1;
  local_18 = *param_2;
  local_24 = 999999999;
  for (local_38 = 0; local_38 < *local_30; local_38 = local_38 + 1) {
    local_14 = (char *)regions_flag_ptr(*(undefined4 *)(local_30 + local_38 * 4 + 1));
    if ((local_14 != (char *)0x0) && (*local_14 == '\x01')) {
      local_2c = local_30 + local_38 * 4 + 1;
      for (local_34 = 0; local_34 < **(int **)(local_2c + 2) >> 0x18; local_34 = local_34 + 1) {
        local_20 = awaycurs_3dcd0(*(int *)(*(int *)(local_2c + 2) + local_34 * 6 + 2) >> 0x10, *(int *)(*(int *)(local_2c + 2) + local_34 * 6 + 4) >> 0x10, *(int *)(((local_34 + 1) % (**(int **)(local_2c + 2) >> 0x18)) * 6 + *(int *)(local_2c + 2) + 2) >> 0x10, *(int *)(*(int *)(local_2c + 2) + ((local_34 + 1) % (**(int **)(local_2c + 2) >> 0x18)) * 6 + 4) >> 0x10,*param_1,*param_2,&local_44,local_40);
        if (local_20 < local_24) {
          local_1c = local_44;
          local_18 = local_40[0];
          local_28 = local_2c;
          local_24 = local_20;
          awaycurs_3dfe5(&local_1c,&local_18,local_2c);
        }
      }
    }
  }
  *param_1 = local_1c;
  *param_2 = local_18;
  return local_28;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3e2a9, 947 bytes. */
int awaycurs_3e2a9(int param_1,int *param_2,int param_3,int param_4,char *param_5,int param_6)

{
  int iVar4;
  uint extraout_var;
  undefined4 uVar1;
  short *local_68;
  int local_64;
  Menu *local_60;
  Menu *local_5c;
  int local_58;
  int local_54;
  int local_50;
  int local_4c;
  int local_48;
  int local_44;
  int local_40;
  int local_3c;
  int local_38;
  int local_34;
  undefined4 local_30;
  int local_2c;
  int local_28;
  int local_24;
  char *local_20;
  Menu *local_1c;
  undefined4 *local_18;
  Menu *local_14;
  
  local_24 = 0;
  local_1c = (Menu *)(g_vmstate->awayTeam);
  local_18 = *(undefined4 **)&g_vmstate->field_0xa0;
  local_14 = (Menu *)0x0;
  while( true ) {
    for (; local_1c != (Menu *)0x0; local_1c = *(Menu **)((char *)local_1c + 8)) {
      (*(undefined1 *)((char *)&uVar1 + 0)) = local_1c->field0_0x0;
      (*(undefined1 *)((char *)&uVar1 + 1)) = local_1c->field1_0x1;
      (*(undefined2 *)((char *)&uVar1 + 2)) = local_1c->field2_0x2;
      local_14 = (Menu *)lists_push_front(local_14,uVar1);
    }
    if (local_18 == (undefined4 *)0x0) break;
    local_1c = (Menu *)local_18;
    local_18 = (undefined4 *)0x0;
  }
  while( true ) {
    local_50 = 999999999;
    local_5c = (Menu *)0x0;
    local_2c = *(int *)(*param_2 * 0x10 + param_1 + -0x10);
    local_28 = *(int *)(*param_2 * 0x10 + param_1 + -0xc);
    for (local_1c = local_14; local_1c != (Menu *)0x0;
        local_1c = *(Menu **)((int)&local_1c->field5_0x6 + 2)) {
      local_60 = *(Menu **)local_1c;
      (*(undefined1 *)((char *)&iVar4 + 0)) = local_60->field0_0x0;
      (*(undefined1 *)((char *)&iVar4 + 1)) = local_60->field1_0x1;
      (*(undefined2 *)((char *)&iVar4 + 2)) = local_60->field2_0x2;
      if ((iVar4 != param_6) && ((int)(awayteam_3cc3c(local_60->field141_0xe8)) == 0)) {
        local_38 = *(int *)&local_60->field8_0x10 - (((int)local_60->field23_0x3c >> 0x10) - ((int)local_60->field23_0x3c >> 0x1f) >> 1);
        local_34 = *(int *)&local_60->field8_0x10 + (((int)local_60->field23_0x3c >> 0x10) - ((int)local_60->field23_0x3c >> 0x1f) >> 1);
        if ((local_38 <= param_3) && (((param_3 <= local_34 && (awaycurs_3de46(local_2c,local_28,param_3,param_4,local_38,local_60->field10_0x14,local_34, local_60->field10_0x14,&local_58,&local_54), local_58 != -1)) && (local_4c = (local_58 - local_2c) * (local_58 - local_2c) + (local_54 - local_28) * (local_54 - local_28), local_4c < local_50)))) {
          if (runtime_b595a(param_3 - local_38) < runtime_b595a(param_3 - local_34)) {
            local_40 = local_38 + -1;
            if (runtime_b595a((local_60->field10_0x14 + -1) - param_4) < runtime_b595a((local_60->field10_0x14 + 1) - param_4)) {
              local_3c = local_60->field10_0x14 + -1;
            }
            else {
              local_3c = local_60->field10_0x14 + 1;
            }
          }
          else {
            local_40 = local_34 + 1;
            if (runtime_b595a((local_60->field10_0x14 + -1) - param_4) < runtime_b595a((local_60->field10_0x14 + 1) - param_4)) {
              local_3c = local_60->field10_0x14 + -1;
            }
            else {
              local_3c = local_60->field10_0x14 + 1;
            }
          }
          if ((local_2c != local_40) || (local_28 != local_3c)) {
            local_68 = awaycurs_3f511(local_40,local_3c,0);
            if (local_68 != (short *)0x0) {
              local_20 = (char *)regions_flag_ptr(*(undefined4 *)local_68);
              if (((local_20 != (char *)0x0) && (*local_20 == '\x01'))) {
                local_50 = local_4c;
                local_48 = local_40;
                local_44 = local_3c;
                local_30 = *(undefined4 *)local_68;
                local_5c = local_60;
              }
              else {
                local_30 = *(undefined4 *)param_5;
              }
            }
            else {
              local_30 = *(undefined4 *)param_5;
            }
          }
        }
      }
    }
    if (local_50 == 999999999) break;
    local_14 = (Menu *)lists_find_prev(local_14,local_5c);
    if ((*(int *)(*param_2 * 0x10 + param_1 + -0x10) != local_48) || (*(int *)(*param_2 * 0x10 + param_1 + -0xc) != local_44)) {
      *(short *)(*param_2 * 0x10 + param_1 + 0xc) = (short)(signed char)local_30;
      *(undefined4 *)param_5 = local_30;
      *(int *)(*param_2 * 0x10 + param_1) = local_48;
      *(int *)(*param_2 * 0x10 + param_1 + 4) = local_44;
      *param_2 = *param_2 + 1;
      local_24++;
    }
  }
  *(short *)(*param_2 * 0x10 + param_1 + 0xc) = (short)*param_5;
  lists_for_each(local_14,0);
  return local_24;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3e65c, 311 bytes. */
int awaycurs_3e65c(int param_1,int *param_2,int param_3,int param_4,undefined4 param_5,
                undefined4 param_6)

{
  int local_20;
  int local_18;
  undefined4 uVar1;
  
  if (((((*param_2 > 1) && (*(int *)(*param_2 * 0x10 + param_1 + -0x10) == param_3))) && (*(int *)(*param_2 * 0x10 + param_1 + -0xc) == param_4))) {
    *(short *)(*param_2 * 0x10 + param_1 + -4) = (short)(signed char)param_5;
    local_20 = 0;
  }
  else {
    local_18 = *param_2;
    local_20 = awaycurs_3e2a9(param_1,param_2,param_3,param_4,&param_5,param_6);
    *(short *)(*param_2 * 0x10 + param_1 + 0xc) = (short)(signed char)param_5;
    *(int *)(*param_2 * 0x10 + param_1) = param_3;
    *(int *)(*param_2 * 0x10 + param_1 + 4) = param_4;
    *param_2 = *param_2 + 1;
    local_20++;
    for (local_18 = local_18 + -1; local_18 < *param_2; local_18++) {
      uVar1 = awayteam_3c31c(*(undefined4 *)(local_18 * 0x10 + param_1 + -0x10), *(undefined4 *)(local_18 * 0x10 + param_1 + -0xc), *(undefined4 *)(local_18 * 0x10 + param_1), *(undefined4 *)(local_18 * 0x10 + param_1 + 4));
      *(short *)(local_18 * 0x10 + param_1 + 8) = (short)(signed char)uVar1;
    }
  }
  return local_20;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3e793, 2308 bytes. */
undefined4 awaycurs_3e793(int *param_1,int *param_2,int param_3,int *param_4,int param_5,undefined4 param_6,
            undefined4 param_7,undefined4 param_8)

{
  int iVar1;
  int local_64;
  int local_60;
  int local_5c;
  int local_58;
  undefined4 local_54;
  int local_50;
  int local_4c;
  int local_48;
  int local_44;
  int local_40;
  int local_3c;
  int local_38;
  int local_34;
  int local_30;
  int local_2c;
  int local_28;
  undefined4 local_24;
  byte *local_20;
  int local_1c;
  char *local_18;
  int local_14;
  
  local_1c = *(int *)&g_vmstate->field_0xd4;
  local_18 = (char *)(param_1[1] + 4 + (*(int *)param_1[1] >> 0x18) * 6);
  local_2c = 0;
  if (*param_1 == *param_2) {
    local_20 = (byte *)regions_flag_ptr(*param_2);
    if ((local_20 == (byte *)0x0) || ((*local_20 & 1) == 0)) {
      local_54 = 0;
    }
    else {
      local_2c = awaycurs_3e65c(param_5,param_4,param_6,param_7,*param_2,param_8);
      local_28 = 0;
      for (local_50 = 0; local_50 < *param_4 + -1; local_50 = local_50 + 1) {
        local_28 = local_28 + awaycurs_3df88(*(undefined4 *)(local_50 * 0x10 + param_5), *(undefined4 *)(local_50 * 0x10 + param_5 + 4), *(undefined4 *)(local_50 * 0x10 + param_5 + 0x10), *(undefined4 *)(local_50 * 0x10 + param_5 + 0x14));
      }
      if (local_28 < DAT_00210018) {
        DAT_00210018 = local_28;
        DAT_0021001c = *param_4;
        memcpy(DAT_00210028,DAT_0021002c,*param_4 << 4);
      }
      *param_4 = *param_4 - local_2c;
      local_54 = 1;
    }
  }
  else {
    for (local_50 = 0; local_50 < *local_18; local_50 = local_50 + 1) {
      if ((int)local_18[local_50 * 2 + 1] == *param_2) {
        local_3c = *(int *)(param_1[1] + local_18[local_50 * 2 + 2] * 6 + 2) >> 0x10;
        local_38 = *(int *)(param_1[1] + local_18[local_50 * 2 + 2] * 6 + 4) >> 0x10;
        local_34 = *(int *)(((local_18[local_50 * 2 + 2] + 1) % (*(int *)param_1[1] >> 0x18)) * 6 + param_1[1] + 2) >> 0x10;
        local_30 = *(int *)(((local_18[local_50 * 2 + 2] + 1) % (*(int *)param_1[1] >> 0x18)) * 6 + param_1[1] + 4) >> 0x10;
        awaycurs_3de46(*(undefined4 *)(*param_4 * 0x10 + param_5 + -0x10), *(undefined4 *)(*param_4 * 0x10 + param_5 + -0xc),param_6,param_7,local_3c, local_38,local_34,local_30,&local_44,&local_40);
        if ((local_44 < 0) || (local_40 < 0)) {
          if (awaycurs_3df88(*(undefined4 *)(*param_4 * 0x10 + param_5 + -0x10), *(undefined4 *)(*param_4 * 0x10 + param_5 + -0xc),local_3c,local_38) + awaycurs_3df88(local_3c,local_38,param_6,param_7) < awaycurs_3df88(*(undefined4 *)(*param_4 * 0x10 + param_5 + -0x10), *(undefined4 *)(*param_4 * 0x10 + param_5 + -0xc),local_34,local_30) + awaycurs_3df88(local_34,local_30,param_6,param_7)) {
            local_44 = local_3c;
            local_40 = local_38;
          }
          else {
            local_44 = local_34;
            local_40 = local_30;
          }
          local_2c = local_2c + awaycurs_3e65c(param_5,param_4,local_44,local_40,*param_2,param_8);
        }
        local_2c = local_2c + awaycurs_3e65c(param_5,param_4,param_6,param_7,*param_2,param_8);
        local_28 = 0;
        for (local_4c = 0; local_4c < *param_4 + -1; local_4c = local_4c + 1) {
          local_28 = local_28 + awaycurs_3df88(*(undefined4 *)(local_4c * 0x10 + param_5), *(undefined4 *)(local_4c * 0x10 + param_5 + 4), *(undefined4 *)(local_4c * 0x10 + param_5 + 0x10), *(undefined4 *)(local_4c * 0x10 + param_5 + 0x14));
        }
        if (local_28 < DAT_00210018) {
          DAT_00210018 = local_28;
          DAT_0021001c = *param_4;
          memcpy(DAT_00210028,DAT_0021002c,*param_4 << 4);
        }
        *param_4 = *param_4 - local_2c;
        return 1;
      }
    }
    for (local_50 = 0; local_50 < *local_18; local_50 = local_50 + 1) {
      iVar1 = regions_find_index((int)local_18[local_50 * 2 + 1]);
      if (iVar1 < 0) {
        mono_print("Couldn\'t find region\n");
      }
      else if (*(signed char *)(*(int *)(iVar1 * 8 + local_1c + 6) + 1) == (signed char)'\0') {
        local_3c = *(int *)(param_1[1] + local_18[local_50 * 2 + 2] * 6 + 2) >> 0x10;
        local_38 = *(int *)(param_1[1] + local_18[local_50 * 2 + 2] * 6 + 4) >> 0x10;
        local_34 = *(int *)(((local_18[local_50 * 2 + 2] + 1) % (*(int *)param_1[1] >> 0x18)) * 6 + param_1[1] + 2) >> 0x10;
        local_30 = *(int *)(((local_18[local_50 * 2 + 2] + 1) % (*(int *)param_1[1] >> 0x18)) * 6 + param_1[1] + 4) >> 0x10;
        awaycurs_3de46(*(undefined4 *)(*param_4 * 0x10 + param_5 + -0x10), *(undefined4 *)(*param_4 * 0x10 + param_5 + -0xc),param_6,param_7,local_3c, local_38,local_34,local_30,&local_44,&local_40);
        if ((local_44 < 0) || (local_40 < 0)) {
          if (awaycurs_3df88(*(undefined4 *)(*param_4 * 0x10 + param_5 + -0x10), *(undefined4 *)(*param_4 * 0x10 + param_5 + -0xc),local_3c,local_38) + awaycurs_3df88(local_3c,local_38,param_6,param_7) < awaycurs_3df88(*(undefined4 *)(*param_4 * 0x10 + param_5 + -0x10), *(undefined4 *)(*param_4 * 0x10 + param_5 + -0xc),local_34,local_30) + awaycurs_3df88(local_34,local_30,param_6,param_7)) {
            local_44 = local_3c;
            local_40 = local_38;
          }
          else {
            local_44 = local_34;
            local_40 = local_30;
          }
        }
        awaycurs_3dfe5(&local_44,&local_40,local_1c + 2 + iVar1 * 8);
        local_20 = (byte *)regions_flag_ptr(*(undefined4 *)(iVar1 * 8 + local_1c + 2));
        if ((local_20 != (byte *)0x0) && ((*local_20 & 1) != 0)) {
          *(signed char *)(param_1[1] + 1) = (signed char)param_3 + '\x01';
          local_2c = awaycurs_3e65c(param_5,param_4,local_44,local_40, *(undefined4 *)(iVar1 * 8 + local_1c + 2),param_8);
          local_28 = awaycurs_3df88(local_44,local_40,param_6,param_7);
          if (local_28 < DAT_00210020) {
            DAT_00210024 = *param_4;
            DAT_00210020 = local_28;
            memcpy(DAT_00210030,DAT_0021002c,*param_4 << 4);
          }
          if (-1 < **(int **)(iVar1 * 8 + local_1c + 6) >> 0x18) {
            local_24 = awaycurs_3e793((int *)(iVar1 * 8 + local_1c + 2),param_2,param_3 + 1,param_4, param_5,param_6,param_7,param_8);
          }
          *param_4 = *param_4 - local_2c;
          *(undefined1 *)(param_1[1] + 1) = 0;
        }
      }
    }
    local_14 = 0;
    for (local_4c = 0; local_4c < *(int *)param_1[1] >> 0x18; local_4c = local_4c + 1) {
      local_3c = *(int *)(local_4c * 6 + param_1[1] + 2) >> 0x10;
      local_38 = *(int *)(local_4c * 6 + param_1[1] + 4) >> 0x10;
      local_28 = awaycurs_3df88(local_3c,local_38,param_6,param_7);
      if (local_28 < DAT_00210020) {
        DAT_00210020 = local_28;
        memcpy(DAT_00210030,DAT_0021002c,*param_4 << 4);
        DAT_00210024 = *param_4;
        if (awaycurs_3dfe5(&local_3c,&local_38,param_1) != 0) {
          local_14 = 1;
          *(int *)((int)DAT_00210030 + *param_4 * 0x10) = local_3c;
          *(int *)((int)DAT_00210030 + *param_4 * 0x10 + 4) = local_38;
          *(short *)((int)DAT_00210030 + *param_4 * 0x10 + 0xc) = (short)(signed char)*param_1;
          *(short *)((int)DAT_00210030 + *param_4 * 0x10 + 8) = (short)(signed char)awayteam_3c31c(*(undefined4 *)((int)DAT_00210030 + *param_4 * 0x10 + -0x10), *(undefined4 *)((int)DAT_00210030 + *param_4 * 0x10 + -0xc), *(undefined4 *)((int)DAT_00210030 + *param_4 * 0x10), *(undefined4 *)((int)DAT_00210030 + *param_4 * 0x10 + 4));
        }
      }
    }
    if (local_14 != 0) {
      DAT_00210024 = DAT_00210024 + 1;
    }
    local_54 = 0;
  }
  return local_54;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3f097, 102 bytes. */
undefined1 awaycurs_3f097(undefined4 param_1,undefined4 param_2,undefined4 param_3)

{
  int iVar2;
  int iVar1;
  
  iVar2 = *(int *)&g_vmstate->field_0xd4;
  iVar1 = regions_find_index(param_3);
  if ((iVar1 < 0) || (iVar2 = awaycurs_3dfe5(param_1,param_2,iVar2 + 2 + iVar1 * 8), iVar2 == 0)) {
    return 0;
  }
  return 1;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x3f0fd, 743 bytes. */
void awaycurs_3f0fd(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4,
                 int *param_5,void *param_6,Object *param_7)

{
  short *psVar1;
  short *local_824;
  short *local_820;
  undefined1 local_818 [1024];
  undefined4 local_418 [2];
  short asStack_410 [508];
  int local_18;
  int local_14;
  
  DAT_00210028 = (undefined4)(param_6);
  DAT_0021002c = (undefined4)(local_418);
  DAT_0021001c = 0;
  DAT_00210018 = 999999999;
  *param_5 = 0;
  DAT_00210030 = (undefined4)(local_818);
  DAT_00210020 = 999999999;
  DAT_00210024 = 0;
  psVar1 = *(short **)&g_vmstate->field_0xd4;
  if (psVar1 != (short *)0x0) {
    for (local_18 = 0; local_18 < *psVar1; local_18 = local_18 + 1) {
      *(undefined1 *)(*(int *)(psVar1 + local_18 * 4 + 3) + 1) = 0;
    }
    local_820 = (short *)0x0;
    local_14 = -1;
    if (param_7->sprite != (void *)0x0) {
      local_14 = regions_4015c(param_7->sprite);
    }
    if ((local_14 != -1) && (!!(awaycurs_3f097(&param_1,&param_2,local_14)))) {
      local_820 = psVar1 + regions_find_index(local_14) * 4 + 1;
    }
    if (((local_820 == (short *)0x0) && (param_7->region != 0xffffffff)) && (!!(awaycurs_3f097(&param_1,&param_2,param_7->region)))) {
      local_820 = psVar1 + regions_find_index(param_7->region) * 4 + 1;
    }
    if ((local_820 == (short *)0x0) || (((int)param_7->id < 0x10 && (*(char *)regions_flag_ptr(*(undefined4 *)local_820) != '\x01')))) {
      local_820 = awaycurs_3f511(param_1,param_2,2);
    }
    if (local_820 != (short *)0x0) {
      local_824 = awaycurs_3f511(param_3,param_4,0);
      if (local_824 == (short *)0x0) {
        local_824 = awaycurs_3e100(&param_3,&param_4);
      }
      local_418[*param_5 * 4] = param_1;
      local_418[*param_5 * 4 + 1] = param_2;
      asStack_410[*param_5 * 8 + 2] = (short)(signed char)*local_820;
      asStack_410[*param_5 * 8] = 6;
      *param_5 = *param_5 + 1;
      if (-1 < **(int **)(local_820 + 2) >> 0x18) {
        awaycurs_3e793(local_820,local_824,1,param_5,local_418,param_3,param_4,param_7->id);
      }
      if (DAT_0021001c == 0) {
        memcpy(DAT_00210028,local_818,DAT_00210024 << 4);
        *param_5 = DAT_00210024;
      }
      else {
        *param_5 = DAT_0021001c;
      }
    }
    else {
      mono_print("No src region found.\n");
    }
  }
  return;
}

/** @brief Point in polygon, even-odd rule with an edge-crossing test
 *  @see docs/engine/away-mission.md
 *  @note Mac TrekGame.ppc: 0x134d8c.
 *  @note DOS VA 0x3f3e4, 301 bytes. */
bool awaycurs_3f3e4(int *param_1,int param_2,int param_3)

{
  bool bVar1;
  int local_1c;
  int local_18;
  
  bVar1 = false;
  local_1c = 0;
  local_18 = (*param_1 >> 0x18) + -1;
  for (; local_1c < *param_1 >> 0x18; local_1c++) {
    if ((((*(int *)((int)param_1 + local_1c * 6 + 4) >> 0x10 <= param_3) && (param_3 < *(int *)((int)param_1 + local_18 * 6 + 4) >> 0x10)) || ((*(int *)((int)param_1 + local_18 * 6 + 4) >> 0x10 <= param_3 && (param_3 < *(int *)((int)param_1 + local_1c * 6 + 4) >> 0x10)))) && (param_2 < (*(int *)((int)param_1 + local_1c * 6 + 2) >> 0x10) + ((param_3 - (*(int *)((int)param_1 + local_1c * 6 + 4) >> 0x10)) * ((*(int *)((int)param_1 + local_18 * 6 + 2) >> 0x10) - (*(int *)((int)param_1 + local_1c * 6 + 2) >> 0x10))) / ((*(int *)((int)param_1 + local_18 * 6 + 4) >> 0x10) - (*(int *)((int)param_1 + local_1c * 6 + 4) >> 0x10)))) {
      bVar1 = !bVar1;
    }
    local_18 = local_1c;
  }
  return bVar1;
}

/** @brief Finds the region under a point. Mode 0: a type-1 region that contains it. Mode 1: also a type-0 region. Mode 2: first a type-1 region, otherwise the nearest region within a 10-pixel box, searched in growing rings 1..10
 *  @see docs/engine/away-mission.md
 *  @note Mac TrekGame.ppc: 0x134ea8.
 *  @note DOS VA 0x3f511, 676 bytes. */
short * awaycurs_3f511(int param_1,int param_2,undefined4 param_3)

{
  uint extraout_var_01;
  uint extraout_var_00;
  uint extraout_var;
  int local_3c;
  int local_38;
  uint local_34;
  int local_30;
  int local_2c;
  short *local_28;
  char *local_24;
  int local_20;
  short *local_1c;
  short *local_18;
  short *local_14;
  
  local_14 = *(short **)&g_vmstate->field_0xd4;
  if (local_14 == (short *)0x0) {
    local_18 = (short *)0x0;
  }
  else if ((signed char)param_3 == '\0') {
    for (local_20 = 0; local_20 < *local_14; local_20 = local_20 + 1) {
      local_24 = (char *)regions_flag_ptr(*(undefined4 *)(local_14 + local_20 * 4 + 1));
      if (((local_24 != (char *)0x0) && (*local_24 == '\x01'))) {
        local_34 = awaycurs_3f3e4(*(undefined4 *)(local_14 + local_20 * 4 + 3),param_1,param_2);
        if (((int)(local_34) != 0)) {
          return local_14 + local_20 * 4 + 1;
              }
      }
    }
    local_18 = (short *)0x0;
  }
  else {
    local_1c = (short *)0x0;
    for (local_20 = 0; local_20 < *local_14; local_20 = local_20 + 1) {
      local_24 = (char *)regions_flag_ptr(*(undefined4 *)(local_14 + local_20 * 4 + 1));
      if ((local_24 != (char *)0x0)) {
        local_34 = awaycurs_3f3e4(*(undefined4 *)(local_14 + local_20 * 4 + 3),param_1,param_2);
        if (((int)(local_34) != 0)) {
          if (*local_24 == '\x01') {
            return local_14 + local_20 * 4 + 1;
          }
          if (*local_24 == '\0') {
            local_1c = local_14 + local_20 * 4 + 1;
          }
              }
      }
    }
    if ((signed char)param_3 == '\x01') {
      local_18 = local_1c;
    }
    else {
      local_1c = (short *)0x0;
      local_28 = (short *)0x0;
      for (local_20 = 1; local_20 < 0xb; local_20 = local_20 + 1) {
        for (local_2c = -local_20; local_2c <= local_20; local_2c = local_2c + 1) {
          for (local_30 = -local_20; local_30 <= local_20; local_30 = local_30 + 1) {
            for (local_3c = 0; local_3c < *local_14; local_3c = local_3c + 1) {
              if (((int)(awaycurs_3f3e4(*(undefined4 *)(local_14 + local_3c * 4 + 3),param_1 + local_2c, param_2 + local_30)) != 0)) {
                local_24 = (char *)regions_flag_ptr(*(undefined4 *)(local_14 + local_3c * 4 + 1));
                if ((local_24 != (char *)0x0)) {
                  if (*local_24 == '\x01') {
                    return local_14 + local_3c * 4 + 1;
                  }
                  if (local_28 == (short *)0x0) {
                    local_28 = local_14 + local_3c * 4 + 1;
                  }
                              }
              }
            }
          }
        }
      }
      if (local_28 != (short *)0x0) {
        local_1c = local_28;
      }
      local_18 = local_1c;
    }
  }
  return local_18;
}

void awaycurs_entrance_slot(int param_1,int param_2,int param_3,int *param_4,int *param_5)

{
  short *psVar1;
  int iVar2;
  int local_14;
  
  psVar1 = *(short **)&g_vmstate->field_0xd0;
  local_14 = 0;
  while( true ) {
    if (*psVar1 <= local_14) {
      mono_print("Cannot find entrance\n");
      return;
    }
    if (*(int *)(psVar1 + local_14 * 4 + 1) == param_1) break;
    local_14 = local_14 + 1;
  }
  iVar2 = *(int *)(psVar1 + local_14 * 4 + 3);
  if ((param_2 < (int)(uint)*(byte *)(iVar2 + 0x1c)) && (param_3 < 4)) {
    *param_4 = *(int *)(param_2 * 0x12 + iVar2 + param_3 * 4 + 0x1d) >> 0x10;
    *param_5 = *(int *)(param_3 * 4 + iVar2 + param_2 * 0x12 + 0x1f) >> 0x10;
    return;
  }
  mono_print("Bad slot/position in screen info");
  return;
}

int awaycurs_3f888(int param_1,int param_2,undefined4 param_3,undefined4 param_4)

{
  int *piVar2;
  int *piVar1;
  int local_58;
  int local_54;
  int local_50;
  int local_4c;
  double local_48;
  int local_44;
  int local_40;
  int local_3c;
  int local_38;
  int local_34;
  int local_30;
  float local_2c;
  float local_28;
  float local_24;
  float local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  local_2c = 0.0;
  local_28 = 0.0;
  local_24 = 0.0;
  local_38 = 0;
  local_34 = 0;
  local_30 = 0;
  for (local_3c = 0; local_3c < param_2; local_3c = local_3c + 1) {
    piVar2 = (int *)(param_1 + local_3c * 0xc);
    piVar1 = (int *)(param_1 + ((local_3c + 1) % param_2) * 0xc);
    local_2c = (float)((piVar2[1] - piVar1[1]) * (piVar2[2] + piVar1[2])) + local_2c;
    local_28 = (float)((piVar2[2] - piVar1[2]) * (*piVar2 + *piVar1)) + local_28;
    local_24 = (float)((*piVar2 - *piVar1) * (piVar2[1] + piVar1[1])) + local_24;
  }
  local_20 = local_24 * local_24 + local_2c * local_2c + local_28 * local_28;
  if (local_20 < 0.0) {
    local_20 = 0.0;
  }
  sqrt((double)local_20);
  __CHP(g_x87_lost);
  return (int)ROUND((int)(__CHP(g_x87_lost)));
}

/** @brief The same lookup, also returning the region id and a **depth scale**
 *  @see docs/engine/away-mission.md
 *  @note Mac TrekGame.ppc: 0x135540.
 *  @note DOS VA 0x3fa61, 342 bytes. */
undefined4 awaycurs_3fa61(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 *param_4,
            int *param_5)

{
  int local_84;
  int local_80 [24];
  int local_20;
  short *local_1c;
  undefined4 local_18;
  int local_14;
  
  local_14 = *(int *)&g_vmstate->field_0xd4;
  if (local_14 == 0) {
    if (param_4 != (undefined4 *)0x0) {
      *param_4 = 0xffffffff;
    }
    if (param_5 != (int *)0x0) {
      *param_5 = 0x100;
    }
    local_18 = 1;
  }
  else {
    local_1c = awaycurs_3f511(param_2,param_3,(int)(signed char)param_1);
    if (local_1c != (short *)0x0) {
      if (param_4 != (undefined4 *)0x0) {
        *param_4 = *(undefined4 *)local_1c;
      }
      if (param_5 != (int *)0x0) {
        for (local_20 = 0; local_20 < **(int **)(local_1c + 2) >> 0x18; local_20 = local_20 + 1) {
          local_80[local_20 * 3] = *(int *)(*(int *)(local_1c + 2) + local_20 * 6 + 2) >> 0x10;
          local_80[local_20 * 3 + 1] = *(int *)(*(int *)(local_1c + 2) + local_20 * 6 + 4) >> 0x10;
          local_80[local_20 * 3 + 2] = *(int *)(local_20 * 6 + *(int *)(local_1c + 2) + 6) >> 0x10;
        }
        local_84 = awaycurs_3f888(local_80,**(int **)(local_1c + 2) >> 0x18,param_2,param_3);
        if (local_84 > 0x12c) {
          local_84 = 0x100;
        }
        else {
          if (local_84 < 2) {
            local_84 = 2;
          }
        }
        *param_5 = local_84;
      }
      local_18 = 1;
    }
    else {
      local_18 = 0;
    }
  }
  return local_18;
}
