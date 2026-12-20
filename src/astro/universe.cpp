/** @file universe.cpp */

#define NOPROTO_universe_voice_play_wrapper
#define NOPROTO_universe_voice_play_wrapper_5e199
#define NOPROTO_universe_subspace_distortion_danger
#define NOPROTO_universe_5c84e
#define NOPROTO_universe_current_status_this
#define NOPROTO_universe_5d9ca

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "astro.h"
#include "protos_loose.h"
#include "draft_compat.h"
void universe_voice_play_wrapper(void);
void universe_voice_play_wrapper_5e199(void);

int crt_rand(...);
int runtime_b1b79(...);
void universe_subspace_distortion_danger(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4);
void universe_5c84e(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4);
void universe_current_status_this(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4,int param_5);
undefined4 universe_5d9ca(void);

/** @brief (not yet identified)
 *  @note DOS VA 0x5b678, 847 bytes. */
void universe_5b678(int *param_1)

{
  int local_48;
  int local_44;
  undefined1 local_40 [16];
  int *local_3c;
  int local_38;
  int local_34;
  int *local_30;
  int local_2c;
  int *local_28;
  int local_24;
  int *local_20;
  int local_1c;
  int *local_18;
  int *local_14;
  
  *param_1 = resmgr_2160c("astro.db",(SCRIPT *)local_40);
  local_34 = *param_1;
  local_30 = (int *)(local_34 + 0x4800);
  local_2c = local_34;
  for (local_48 = 0; local_48 < 0x200; local_48 = local_48 + 1) {
    *(int **)(local_2c + 0x14) = local_30;
    local_30 = local_30 + *(int *)(local_2c + 4) * 0x11;
    local_2c = local_2c + 0x24;
  }
  local_28 = local_30;
  local_2c = local_34;
  for (local_48 = 0; local_48 < 0x200; local_48 = local_48 + 1) {
    *(int **)(local_2c + 0x18) = local_28;
    local_28 = local_28 + *(int *)(local_2c + 8) * 10;
    local_2c = local_2c + 0x24;
  }
  local_24 = *local_28;
  local_3c = local_28 + 2;
  local_38 = local_28[1];
  local_20 = local_3c;
  for (local_48 = 0; local_48 < local_24; local_48 = local_48 + 1) {
    local_1c = local_34 + local_20[8] * 0x24;
    *(int **)(local_1c + 0x1c) = local_20;
    *(undefined4 *)(local_1c + 0xc) = 1;
    local_20 = local_20 + 9;
  }
  local_18 = local_20;
  for (local_48 = 0; local_14 = local_18, local_48 < local_38; local_48 = local_48 + 1) {
    local_1c = *(int *)(local_34 + (*(int *)((char *)local_18 + 0x1e) >> 0x10) * 0x24 + 0x14) + (*(int *)((char *)local_18 + 0x1f) >> 0x18) * 0x44;
    *(byte *)(local_1c + 0x20) |= 4;
    if (*(signed char *)((char *)local_18 + 6) == -0x7d) {
      *(byte *)(local_1c + 0x20) |= 8;
    }
    *(undefined1 *)(local_1c + 0x22) = *(undefined1 *)((char *)local_18 + 0x23);
    *(undefined1 *)(local_1c + 0x23) = *(undefined1 *)((char *)local_18 + 6);
    *(int **)(local_1c + 0x40) = local_18;
    local_18 = local_18 + 9;
  }
  local_2c = local_34;
  for (local_48 = 0; local_48 < 0x200; local_48 = local_48 + 1) {
    local_30 = *(int **)(local_2c + 0x14);
    for (local_44 = 0; local_44 < *(int *)(local_2c + 4); local_44 = local_44 + 1) {
      *(int *)((char *)local_30 + 0x1c) = *(int *)((char *)local_30 + 0x1c) + (int)local_18;
      if (*(int *)((char *)local_30 + 0x30) != -1) {
        *(int *)((char *)local_30 + 0x30) = *(int *)((char *)local_30 + 0x30) + (int)local_18;
      }
      else {
        *(undefined4 *)((char *)local_30 + 0x30) = 0;
      }
      if (*(int *)((char *)local_30 + 0x34) != -1) {
        *(int *)((char *)local_30 + 0x34) = *(int *)((char *)local_30 + 0x34) + (int)local_18;
      }
      else {
        *(undefined4 *)((char *)local_30 + 0x34) = 0;
      }
      if (*(int *)((char *)local_30 + 0x38) != -1) {
        *(int *)((char *)local_30 + 0x38) = *(int *)((char *)local_30 + 0x38) + (int)local_18;
      }
      else {
        *(undefined4 *)((char *)local_30 + 0x38) = 0;
      }
      local_30 = (int *)((int)local_30 + 0x44);
    }
    local_28 = *(int **)(local_2c + 0x18);
    for (local_44 = 0; local_44 < *(int *)(local_2c + 8); local_44 = local_44 + 1) {
      *(int *)((char *)local_28 + 0x1c) = *(int *)((char *)local_28 + 0x1c) + (int)local_18;
      *(undefined4 *)((char *)local_28 + 0x24) =
           *(undefined4 *)(&DAT_00160458 + (uint)*(byte *)((char *)local_28 + 6) * 4);
      local_28 = (int *)((int)local_28 + 0x28);
    }
    if (*(int *)(local_2c + 0x20) != -1) {
      *(int *)(local_2c + 0x20) = *(int *)(local_2c + 0x20) + (int)local_18;
    }
    else {
      *(undefined4 *)(local_2c + 0x20) = 0;
    }
    local_2c = local_2c + 0x24;
  }
  local_20 = local_3c;
  for (local_48 = 0; local_48 < local_24; local_48 = local_48 + 1) {
    local_20[7] = local_20[7] + (int)local_18;
    local_20 = local_20 + 9;
  }
  local_18 = local_20;
  for (local_48 = 0; local_48 < local_38; local_48 = local_48 + 1) {
    local_18[7] = local_18[7] + (int)local_14;
    local_18 = local_18 + 9;
  }
  return;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x11992c.
 *  @note DOS VA 0x5b9c7, 58 bytes. */
void universe_5b9c7(uint param_1,uint *param_2,uint *param_3,uint *param_4)

{
  *param_2 = param_1 & 7;
  *param_3 = (int)param_1 >> 3 & 7;
  *param_4 = (int)param_1 >> 6 & 7;
  return;
}

void universe_nplanets(int param_1)

{
  undefined4 local_14;
  uint uVar1;
  
  runtime_b1b79(*(undefined4 *)(param_1 + 8));
  if ((*(unsigned *)(param_1 + 0x20) & 1) != 0) {
    uVar1 = diff_random(99);
    if ((uVar1 & 0xffff) >= 0x5a) {
      *(undefined4 *)(param_1 + 0x2c) = 1;
    }
    else {
      *(undefined4 *)(param_1 + 0x2c) = 0;
    }
  }
  else {
    uVar1 = diff_random(99);
    if ((uVar1 & 0xffff) >= 10) {
      if ((*(unsigned *)(param_1 + 0x20) & 2) == 0) {
        local_14 = 9;
      }
      else {
        local_14 = 5;
      }
      uVar1 = diff_random(local_14);
      *(uint *)(param_1 + 0x2c) = (uVar1 & 0xffff) + 1;
    }
    else {
      *(undefined4 *)(param_1 + 0x2c) = 0;
    }
  }
  if ((*(int *)(param_1 + 0x2c) == 0) && (((*(unsigned *)(param_1 + 0x20) & 0x10) != 0 || ((*(unsigned *)(param_1 + 0x20) & 4) != 0)))) {
    *(undefined4 *)(param_1 + 0x2c) = 1;
  }
  return;
}

void universe_gen_planets(int param_1,undefined4 param_2)

{
  uint extraout_var;
  char *local_48;
  undefined4 local_44;
  int local_40;
  int local_3c;
  int local_38;
  uint local_34;
  uint local_30;
  uint local_2c;
  int *local_28;
  int local_24;
  int local_20;
  uint local_1c;
  uint local_18;
  byte *local_14;
  
  runtime_b1b79(*(undefined4 *)(param_1 + 8));
  (*(undefined1 *)((char *)&DAT_001604f5 + 3)) = 0x22;
  diff_random(999);
  diff_random(1);
  diff_random(9);
  if (*(int *)(param_1 + 0x3c) == 0) {
    universe_nplanets(param_1);
    if (*(int *)(param_1 + 0x2c) != 0) {
      universe_5d956(param_1);
      local_28 = (int *)(util_alloc_zeroed_b(*(int *)(param_1 + 0x2c) * 0x34,"..\\astro\\universe.cpp",0x157 ));
      *(int **)(param_1 + 0x3c) = local_28;
      for (local_24 = 0; local_24 < *(int *)(param_1 + 0x2c); local_24++) {
        *local_28 = local_24;
        universe_planet_init(param_1,local_28);
        local_28 = local_28 + 0xd;
      }
      local_1c = diff_random(99);
      if (0x45 < (local_1c & 0xffff)) {
        if (*(int *)(param_1 + 0x2c) == 1) {
          local_2c = 0;
        }
        else {
          local_2c = diff_random(*(ushort *)(param_1 + 0x2c) - 2 & 0xffff);
          local_2c = local_2c & 0xffff;
        }
        local_14 = (byte *)(*(int *)(param_1 + 0x3c) + local_2c * 0x34 + 0x20);
        *local_14 = *local_14 | 1;
      }
      if ((*(unsigned *)(param_1 + 0x20) & 0x10) != 0) {
        local_38 = 0;
        local_18 = *(ushort *)((*(int *)(param_1 + 2) >> 0x10) * 2 + DAT_00210758);
        local_20 = *(int *)(param_1 + 0x3c);
        if (*(int *)(param_1 + 0x34) == 0) {
          for (local_3c = 0; local_34 = (ushort)((local_18 & 8) != 0), local_3c < *(int *)(param_1 + 0x2c); local_3c++) {
            local_30 = universe_set_inhabited(local_20,1,(int)(short)local_34);
            local_38 = local_38 + (int)(local_30);
            local_20 = local_20 + 0x34;
          }
          if (local_38 == 0) {
            local_1c = diff_random(*(ushort *)(param_1 + 0x2c) - 1 & 0xffff);
            universe_set_inhabited (*(int *)(param_1 + 0x3c) + (local_1c & 0xffff) * 0x34,0,(int)(short)local_34);
          }
        }
        else {
          universe_set_inhabited (*(int *)(param_1 + 0x3c) + (**(char **)(param_1 + 0x34) + -0x30) * 0x34,0, 0xffffffff);
        }
      }
      local_20 = *(int *)(param_1 + 0x3c);
      for (local_24 = 0; local_24 < *(int *)(param_1 + 0x2c); local_24++) {
        if (((int)*(short *)((*(int *)(param_1 + 2) >> 0x10) * 2 + DAT_00210758) & 1 << ((signed char)local_24 + 5U & 0x1f)) != 0) {
          *(byte *)(local_20 + 4) |= 2;
        }
        local_20 = local_20 + 0x34;
      }
      if ((*(int *)(param_1 + 0x34) != 0) && ((*(unsigned *)(DAT_00210758 + (*(int *)(param_1 + 2) >> 0x10) * 2) & 0x10) != 0)) {
        local_40 = **(char **)(param_1 + 0x34) + -0x30;
        if ((local_40 < 0) || (*(int *)(param_1 + 0x2c) <= local_40)) {
          local_44 = config_error_exit_code();
          sttng_fatal_error(1,"Internal Error\n",local_44);
        }
        local_48 = util_27a08(*(int *)(param_1 + 0x34) + 2);
        *(char **)(*(int *)(param_1 + 0x3c) + local_40 * 0x34 + 0x1c) = local_48;
      }
    }
    local_40 = *(int *)(param_1 + 0x3c);
    for (local_24 = 0; local_24 < *(int *)(param_1 + 0x2c); local_24++) {
      local_1c = crt_rand();
      *(uint *)(local_40 + 8) = local_1c;
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x119d90.
 *  @note DOS VA 0x5be53, 224 bytes.
 *  @note Merged from the DOS and Mac builds (control flow 95% identical). Mac call -> DOS call: movie_189e58 -> util_free. Constants that differ (DOS vs Mac, usually __LINE__ of the allocator/error call): 0x1fc vs 0x1ba, 0x201 vs 0x1bf.
 */
void universe_free_planets(AstroSystem *system)
{
  int planet_index;
  int moon_index;
  AstroMoon *moon;
  AstroPlanet *planet;

  if (system->planet_count != 0) {
    planet = system->planets;
    for (planet_index = 0; planet_index < system->planet_count; planet_index++) {
      if (planet->moon_count != 0) {
        moon = planet->moons;
        for (moon_index = 0; moon_index < planet->moon_count; moon_index++) {
          sprite_free(moon->name, "..\\astro\\universe.cpp", 0x1ba);
          moon++;
        }
        util_free((Menu *)planet->moons);
      }
      sprite_free(planet->name, "..\\astro\\universe.cpp", 0x1bf);
      planet++;
    }
    util_free((Menu *)system->planets);
    system->planets = 0;
  }
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x119e5c.
 *  @note DOS VA 0x5bf33, 58 bytes. */
void universe_5bf33(int param_1)

{
  if (*(int *)(param_1 + 0x18) != 0) {
    univrtns_5f262(*(Doab **)(param_1 + 0x18));
    *(undefined4 *)(param_1 + 0x18) = 0;
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x5bf6d, 61 bytes. */
undefined1 universe_5bf6d(int param_1)

{
  undefined1 local_14;
  
  if ((*(unsigned *)(param_1 + 0x20) & 1) != 0) {
    local_14 = 0;
  }
  else {
    if (*(int *)(param_1 + 0x22) >> 0x10 >= 0x3c) {
      local_14 = 0;
    }
    else {
      local_14 = 1;
    }
  }
  return local_14;
}

extern char * PTR_s_Distortion_danger____avoid__00103184;
extern char * PTR_s_Distortion_danger____avoid___001031ac;
extern char * PTR_s_Known_zone_of_influence__001031b4;
extern char * PTR_s___Extreme_Radiation___Subspace_001031a8;
extern char * PTR_s___Gravity__Radiation____Subspace_00103180;
extern char * PTR_s___Reduced_sensor_range__Hull_Ero_00103188;
extern char * PTR_s___Subspace_Distortion_danger____u_00103194;
extern char * PTR_s_damage_in_high_gradient_areas__00103190;
extern char * PTR_s_danger____use_caution____possibl_0010318c;
extern char * PTR_s_drive_with_care____strong_warp_d_00103198;
extern char * PTR_s_light_year_001031b8;
extern char * PTR_s_light_years_001031bc;
extern char * PTR_s_stress__possible_coil_failure__0010319c;
void universe_subspace_distortion_danger(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  int local_14;
  
  if (*(int *)(param_1 + 0x18) == 0) {
    local_14 = *(signed char *)(param_1 + 6);
    (*(undefined2 *)((char *)&DAT_0021084c + 0)) = (undefined2)param_4;
    runtime_b1b79(*(undefined4 *)(param_1 + 8));
    memset(DAT_00210698,0,3000);
    strcpy(DAT_00210698,*(char **)(param_1 + 0x1c));
    if (local_14 == 'C') {
      strcat(DAT_00210698,PTR_DAT_00103168);
      if ((diff_random(99) & 0xffff) < 0xf) {
        strcat(DAT_00210698,"I ");
      }
      else {
        strcat(DAT_00210698,"L ");
      }
      strcat(DAT_00210698,PTR_DAT_0010316c);
      strcat(DAT_00210698,PTR_DAT_00103170);
    }
    else if (local_14 == 'D') {
      strcat(DAT_00210698,PTR_s___Gravity__Radiation____Subspace_00103180);
      strcat(DAT_00210698,PTR_s_Distortion_danger____avoid__00103184);
    }
    else if (local_14 == 'A') {
      strcat(DAT_00210698,PTR_s___Reduced_sensor_range__Hull_Ero_00103188);
      strcat(DAT_00210698,PTR_s_danger____use_caution____possibl_0010318c);
      strcat(DAT_00210698,PTR_s_damage_in_high_gradient_areas__00103190);
    }
    else if (local_14 == 'E') {
      strcat(DAT_00210698,PTR_s___Subspace_Distortion_danger____u_00103194);
      strcat(DAT_00210698,PTR_s_drive_with_care____strong_warp_d_00103198);
      strcat(DAT_00210698,PTR_s_stress__possible_coil_failure__0010319c);
    }
    else if (local_14 == 'B') {
      strcat(DAT_00210698,PTR_s___Extreme_Radiation___Subspace_001031a8);
      strcat(DAT_00210698,PTR_s_Distortion_danger____avoid___001031ac);
    }
    strcat(DAT_00210698,PTR_s_Known_zone_of_influence__001031b4);
    univrtns_append_number(*(int *)(param_1 + 0x1e) >> 0x10,DAT_00210698);
    if (*(int *)(param_1 + 0x1e) >> 0x10 == 1) {
      strcat(DAT_00210698,PTR_s_light_year_001031b8);
    }
    else {
      strcat(DAT_00210698,PTR_s_light_years_001031bc);
    }
    *(int *)(param_1 + 0x18) = univrtns_cvt_string((char *)(DAT_00210698),(int)(short)param_2,(short)param_3);
  }
  return;
}

extern char * PTR_s_It_belongs_to_a_binary_star_syst_001031d0;
extern char * PTR_s_It_possesses_00103298;
extern char * PTR_s_It_possesses_1_planet__001031e4;
extern char * PTR_s_It_possesses_no_planets__001031e0;
extern char * PTR_s_This_is_a_class_001031c0;
extern char * PTR_s_This_star_is_currently_unscanned_001031dc;
extern char * PTR_s_This_star_system_has_an_asteroid_0010320c;
extern char * PTR_s_all_001031fc;
extern char * PTR_s_both_001031f8;
extern char * PTR_s_neither_0010329c;
extern char * PTR_s_none_001031f4;
extern char * PTR_s_of_absolute_magnitude_001031d8;
extern char * PTR_s_of_which_are_known_to_be_inhabit_00103204;
extern char * PTR_s_of_which_is_known_to_be_inhabite_00103200;
extern char * PTR_s_orbits_this_system__00103208;
extern char * PTR_s_planets__001031e8;
extern char * PTR_s_sister_star_001031d4;
extern char * PTR_s_star_001031c8;
extern char * PTR_s_which_is_known_to_be_inhabited__001031f0;
extern char * PTR_s_which_is_known_to_be_uninhabited_001031ec;
extern char * PTR_s_white_dwarf_001031c4;
extern char * PTR_s_with_an_absolute_magnitude_of_001031cc;
void universe_system_text (int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4,
               undefined4 param_5)

{
  int local_2c;
  int local_28;
  int local_24;
  int local_20;
  int local_1c;
  short local_18 [2];
  short local_14 [2];
  
  if (*(int *)(param_1 + 0x18) == 0) {
    (*(undefined2 *)((char *)&DAT_0021084c + 0)) = (undefined2)param_5;
    memset(DAT_00210698,0,3000);
    runtime_b1b79(*(undefined4 *)(param_1 + 8));
    strcpy(DAT_00210698,PTR_s_This_is_a_class_001031c0);
    strcat(DAT_00210698,universe_star_class_str(*(int *)(param_1 + 0x22) >> 0x10));
    if ((*(unsigned *)(param_1 + 0x20) & 1) != 0) {
      strcat(DAT_00210698,PTR_s_white_dwarf_001031c4);
    }
    else {
      strcat(DAT_00210698,PTR_s_star_001031c8);
    }
    strcat(DAT_00210698,PTR_s_with_an_absolute_magnitude_of_001031cc);
    strcat(DAT_00210698,univrtns_format_fixed(*(int *)(param_1 + 0x24) >> 0x10));
    strcat(DAT_00210698,".  ");
    if ((*(unsigned *)(param_1 + 0x20) & 2) != 0) {
      universe_binary_star(param_1,local_14,local_18);
      strcat(DAT_00210698,PTR_s_It_belongs_to_a_binary_star_syst_001031d0);
      strcat(DAT_00210698,universe_star_class_str((int)local_14[0]));
      strcat(DAT_00210698,PTR_s_sister_star_001031d4);
      strcat(DAT_00210698,PTR_s_of_absolute_magnitude_001031d8);
      strcat(DAT_00210698,univrtns_format_fixed((int)local_18[0]));
      strcat(DAT_00210698,". ");
    }
    if (((*(unsigned *)(DAT_00210758 + (*(int *)(param_1 + 2) >> 0x10) * 2) & 4) == 0) && ((*(unsigned *)(DAT_00210758 + (*(int *)(param_1 + 2) >> 0x10) * 2) & 8) == 0)) {
      strcat(DAT_00210698,PTR_s_This_star_is_currently_unscanned_001031dc);
    }
    else if ((*(unsigned *)(DAT_00210758 + (*(int *)(param_1 + 2) >> 0x10) * 2) & 8) != 0) {
      universe_gen_planets(param_1,param_2);
      runtime_b1b79(*(undefined4 *)(param_1 + 8));
      if (*(int *)(param_1 + 0x2c) == 0) {
        strcat(DAT_00210698,PTR_s_It_possesses_no_planets__001031e0);
      }
      else if (*(int *)(param_1 + 0x2c) == 1) {
        strcat(DAT_00210698,PTR_s_It_possesses_1_planet__001031e4);
      }
      else {
        strcat(DAT_00210698,PTR_s_It_possesses_00103298);
        univrtns_append_number(*(int *)(param_1 + 0x2a) >> 0x10,DAT_00210698);
        strcat(DAT_00210698,PTR_s_planets__001031e8);
      }
      if (*(int *)(param_1 + 0x2c) != 0) {
        local_1c = universe_5ce7a(param_1);
        if (*(int *)(param_1 + 0x2c) == 1) {
          if (local_1c == 0) {
            strcat(DAT_00210698,PTR_s_which_is_known_to_be_uninhabited_001031ec);
          }
          else {
            strcat(DAT_00210698,PTR_s_which_is_known_to_be_inhabited__001031f0);
          }
        }
        else {
          if (local_1c == 0) {
            if (*(int *)(param_1 + 0x2c) != 2) {
              strcat(DAT_00210698,PTR_s_none_001031f4);
            }
            else {
              strcat(DAT_00210698,PTR_s_neither_0010329c);
            }
          }
          else if (local_1c == *(int *)(param_1 + 0x2c)) {
            if (local_1c == 2) {
              strcat(DAT_00210698,PTR_s_both_001031f8);
            }
            else {
              strcat(DAT_00210698,PTR_s_all_001031fc);
            }
          }
          else {
            local_28 = (short)local_1c;
            univrtns_append_number((int)local_28,DAT_00210698);
            strcat(DAT_00210698,&DAT_000f6608);
          }
          if ((local_1c == 1) || (local_1c == 0)) {
            strcat(DAT_00210698,PTR_s_of_which_is_known_to_be_inhabite_00103200);
          }
          else {
            strcat(DAT_00210698,PTR_s_of_which_are_known_to_be_inhabit_00103204);
          }
        }
      }
      if ((*(unsigned *)(param_1 + 0x20) & 4) != 0) {
        strcat(DAT_00210698,*(char **)(*(int *)(param_1 + 0x40) + 0x1c));
        strcat(DAT_00210698,PTR_s_orbits_this_system__00103208);
      }
      if ((signed char)universe_5ce05(param_1) != '\0') {
        strcat(DAT_00210698,PTR_s_This_star_system_has_an_asteroid_0010320c);
      }
      universe_free_planets((AstroSystem *)param_1);
    }
    *(int *)(param_1 + 0x18) = univrtns_cvt_string((char *)(DAT_00210698),(int)(short)param_3,(short)param_4);
  }
  return;
}

extern char * PTR_s_Gas_supergiant_planet_within_its_00159e68;
void universe_gas_supergiant_planet(undefined4 param_1,int param_2,int *param_3,undefined4 param_4,undefined4 param_5,
                 undefined4 param_6,undefined4 param_7)

{
  int local_1c;
  int local_18;
  int local_14;
  
  if ((param_3[6] == 0) && ((*(unsigned *)(DAT_00210758 + (*(int *)(param_2 + 2) >> 0x10) * 2) & 8) != 0)) {
    if ((*(int *)(param_2 + 0x38) != 0) && ((**(char **)(param_2 + 0x38) != 'm' && ((*(unsigned *)(DAT_00210758 + (*(int *)(param_2 + 2) >> 0x10) * 2) & 0x10) != 0)))) {
      local_14 = **(char **)(param_2 + 0x38) + -0x30;
      if ((local_14 < 0) || (*(int *)(param_2 + 0x2c) <= local_14)) {
        sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
      }
      if (local_14 == *param_3) {
        memset(DAT_00210698,0,3000);
        strcpy(DAT_00210698,(char *)(*(int *)(param_2 + 0x38) + 2));
        param_3[6] = univrtns_cvt_string((char *)(DAT_00210698),(int)(short)param_5,(short)param_6);
        return;
      }
    }
    (*(undefined2 *)((char *)&DAT_0021084c + 0)) = (undefined2)param_7;
    runtime_b1b79(param_3[2]);
    memset(DAT_00210698,0,3000);
    strcpy(DAT_00210698, (&PTR_s_Gas_supergiant_planet_within_its_00159e68)[*(int *)((char *)param_3 + 0x21) >> 0x18] );
    param_3[6] = univrtns_cvt_string((char *)(DAT_00210698),(int)(short)param_5,(short)param_6);
  }
  return;
}

extern char * PTR_s_This_is_a_class_0010326c;
extern char * PTR_s_moon__00103270;
void universe_5c84e(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  char *src;
  
  if (*(int *)(param_1 + 0x18) == 0) {
    (*(undefined2 *)((char *)&DAT_0021084c + 0)) = (undefined2)param_4;
    runtime_b1b79(*(undefined4 *)(param_1 + 8));
    memset(DAT_00210698,0,3000);
    strcpy(DAT_00210698,PTR_s_This_is_a_class_0010326c);
    src = (char *)(univrtns_class_letter(*(int *)(param_1 + 0x1f) >> 0x18));
    strcat(DAT_00210698,src);
    strcat(DAT_00210698,PTR_s_moon__00103270);
    *(int *)(param_1 + 0x18) = univrtns_cvt_string((char *)(DAT_00210698),(int)(short)param_2,(short)param_3);
  }
  return;
}

extern char * PTR_s_Current_status_of_this_unit_is__0010327c;
extern char * PTR_s_Current_status_of_this_unit_is__F_00103278;
extern char * PTR_s_Federation_Outpost_destroyed_by_a_001032a8;
extern char * PTR_s_Fully_Operational__00103280;
extern char * PTR_s_Non_operational__0010328c;
extern char * PTR_s_Operational____Awaiting_Resupply_00103284;
extern char * PTR_s_Outpost_destroyed_by_Romulan_fle_001032a4;
extern char * PTR_s_Partially_Operational__00103288;
extern char * PTR_s_Relay_destroyed_by_Romulan_fleet_001032a0;
extern char * PTR_s_This_is_a_Federation_00103274;
extern char * PTR_s_Unknown____contact_lost__00103290;
extern char * PTR_s_stardate_46254_5__00103294;
void universe_current_status_this(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4,int param_5)

{
  char *src;
  
  if (*(int *)(param_1 + 0x18) == 0) {
    (*(undefined2 *)((char *)&DAT_0021084c + 0)) = (undefined2)param_4;
    runtime_b1b79(*(undefined4 *)(param_1 + 8));
    memset(DAT_00210698,0,3000);
    if (((((((param_5 != 0) && (*(int *)(param_5 + 0x38) != 0))) && (**(char **)(param_5 + 0x38) == 'm'))) && ((*(unsigned *)(DAT_00210758 + (*(int *)(param_5 + 2) >> 0x10) * 2) & 0x10) != 0))) {
      strcpy(DAT_00210698,(char *)(*(int *)(param_5 + 0x38) + 2));
      *(int *)(param_1 + 0x18) = univrtns_cvt_string((char *)(DAT_00210698),(int)(short)param_2,(short)param_3);
    }
    else {
      strcpy(DAT_00210698,PTR_s_This_is_a_Federation_00103274);
      src = (char *)(univrtns_subspace_communications_relay((uint)*(byte *)(param_1 + 6)));
      strcat(DAT_00210698,src);
      strcat(DAT_00210698,".  ");
      if ((*(unsigned *)((*(int *)(param_1 + 2) >> 0x10) * 2 + DAT_00210758) & 0x10) == 0) {
        if (((((*(signed char *)(param_1 + 6) == -0x7d) || (*(signed char *)(param_1 + 6) == -0x7c))) || (*(signed char *)(param_1 + 6) == -0x80))) {
          strcat(DAT_00210698,PTR_s_Current_status_of_this_unit_is__F_00103278);
        }
        else {
          strcat(DAT_00210698,PTR_s_Current_status_of_this_unit_is__0010327c);
          switch(diff_random(4) & 0xffff) {
          case 0:
            strcat(DAT_00210698,PTR_s_Fully_Operational__00103280);
            break;
          case 1:
            strcat(DAT_00210698,PTR_s_Operational____Awaiting_Resupply_00103284);
            break;
          case 2:
            strcat(DAT_00210698,PTR_s_Partially_Operational__00103288);
            break;
          case 3:
            strcat(DAT_00210698,PTR_s_Non_operational__0010328c);
            break;
          case 4:
            strcat(DAT_00210698,PTR_s_Unknown____contact_lost__00103290);
            strcat(DAT_00210698,PTR_s_stardate_46254_5__00103294);
          }
        }
      }
      else if (*(signed char *)(param_1 + 6) == -0x7c) {
        if (*(int *)(param_1 + 2) >> 0x10 == 0xf4a) {
          strcat(DAT_00210698,PTR_s_Federation_Outpost_destroyed_by_a_001032a8);
        }
        else {
          strcat(DAT_00210698,PTR_s_Outpost_destroyed_by_Romulan_fle_001032a4);
        }
      }
      else if (*(signed char *)(param_1 + 6) == -0x7f) {
        strcat(DAT_00210698,PTR_s_Relay_destroyed_by_Romulan_fleet_001032a0);
      }
      *(int *)(param_1 + 0x18) = univrtns_cvt_string((char *)(DAT_00210698),(int)(short)param_2,(short)param_3);
    }
  }
  return;
}

extern undefined1 tbl_binary_star_mag;
void universe_binary_star(int param_1,short *param_2,undefined2 *param_3)

{
  
  if ((*(unsigned *)(param_1 + 0x20) & 2) != 0) {
    runtime_b1b79(*(undefined4 *)(param_1 + 8));
    if ((diff_random(99) & 0xffff) >= 0x23) {
      *param_2 = (short)diff_random(9) + 0x3c;
    }
    else {
      if ((diff_random(99) & 0xffff) >= 0x55) {
        *param_2 = (short)diff_random(9) + 0x32;
      }
      else {
        if ((diff_random(99) & 0xffff) < 0x5c) {
          if ((diff_random(99) & 0xffff) < 0x62) {
            *param_2 = (short)diff_random(0x1d);
          }
          else {
            *param_2 = (short)diff_random(9) + 0x1e;
          }
        }
        else {
          *param_2 = (short)diff_random(9) + 0x28;
        }
      }
    }
    *param_3 = *(undefined2 *)(&tbl_binary_star_mag + *param_2 * 2);
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x5cd5a, 57 bytes. */
undefined4 universe_5cd5a(int param_1)

{
  undefined4 local_14;
  
  if (*(int *)(param_1 + 0x24) != 0) {
    local_14 = *(undefined4 *)(param_1 + 0x24);
  }
  else {
    local_14 = *(undefined4 *)(param_1 + 0x1c);
  }
  return local_14;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x5cd93, 57 bytes. */
undefined4 universe_5cd93(int param_1)

{
  undefined4 local_14;
  
  if (*(int *)(param_1 + 0x2c) != 0) {
    local_14 = *(undefined4 *)(param_1 + 0x2c);
  }
  else {
    local_14 = *(undefined4 *)(param_1 + 0x1c);
  }
  return local_14;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x5cdcc, 57 bytes. */
undefined4 universe_5cdcc(int param_1)

{
  undefined4 local_14;
  
  if (*(int *)(param_1 + 0x30) != 0) {
    local_14 = *(undefined4 *)(param_1 + 0x30);
  }
  else {
    local_14 = *(undefined4 *)(param_1 + 0x1c);
  }
  return local_14;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x11acac.
 *  @note DOS VA 0x5ce05, 117 bytes. */
undefined4 universe_5ce05(int param_1)

{
  int local_24;
  uint local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  local_1c = *(int *)(param_1 + 0x3c);
  local_20 = 0;
  local_24 = local_1c;
  for (local_18 = 0; (local_20 == 0 && (local_24 = local_18, local_18 < *(int *)(param_1 + 0x2c)));
      local_18 = local_18 + 1) {
    local_20 = *(ushort *)(local_1c + 0x20) & 1;
    local_1c = local_1c + 0x34;
  }
  return (int)(local_20 != 0);
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x11ad0c.
 *  @note DOS VA 0x5ce7a, 219 bytes. */
int universe_5ce7a(int param_1)

{
  int local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  if (*(int *)(param_1 + 0x3c) == 0) {
    local_20 = 0;
  }
  else {
    local_1c = 0;
    local_18 = *(int *)(param_1 + 0x3c);
    for (local_14 = 0; local_14 < *(int *)(param_1 + 0x2c); local_14++) {
      if ((*(unsigned *)(local_18 + 0x20) & 0x10) != 0) {
        local_1c++;
      }
      local_18 = local_18 + 0x34;
    }
    if (((local_1c == 0) && (*(int *)(param_1 + 0x14) + *(int *)(param_1 + 0xc) * 1000000 + *(int *)(param_1 + 0x10) * 1000 == 0x53f7631)) && ((*(unsigned *)(DAT_00210758 + (*(int *)(param_1 + 2) >> 0x10) * 2) & 0x10) != 0)) {
      local_1c = 1;
    }
    local_20 = local_1c;
  }
  return local_20;
}

void universe_planet_init(int param_1,int *param_2)

{
  signed char cVar1;
  void *pvVar5;
  int iVar7;
  int local_a0;
  signed char local_9c [128];
  uint local_1c;
  uint local_18;
  uint local_14;
  
  param_2[2] = diff_random(0xffff) & 0xffff;
  *(short *)((char *)param_2 + 0x22) = (short)(*(undefined1 *)((char *)&DAT_0021084c + 2));
  universe_5db1c(param_2 + 3,*(int *)(param_1 + 0x26) >> 0x10,param_2[8] >> 0x10);
  *(signed char *)(param_2 + 9) = (signed char)universe_planet_class(param_1,(int)param_2);
  if ((*(unsigned *)(param_1 + 0x20) & 4) != 0) {
    local_14 = 0;
  }
  else {
    local_18 = (uint)(0x3b < (diff_random(99) & 0xffff));
    local_14 = local_18;
  }
  local_1c = local_14;
  if (local_14 != 0) {
    *(byte *)(param_2 + 8) |= 2;
  }
  (*(undefined1 *)((char *)&DAT_0021084c + 2)) = (*(undefined1 *)((char *)&DAT_0021084c + 2)) + '\x01';
  if (*(int *)(param_1 + 0x30) != 0) {
    strcpy(local_9c,*(char **)(param_1 + 0x30));
  }
  else {
    if (*(int *)(param_1 + 0x1c) != 0) {
      strcpy(local_9c,*(char **)(param_1 + 0x1c));
    }
    else {
      strcpy(local_9c,&DAT_000f661e);
    }
  }
  strcat(local_9c,&DAT_000f661f);
  strcat(local_9c,&DAT_001604fc + *param_2 * 5);
  param_2[7] = (int)util_27a08(local_9c);
  if ((DAT_0021084c >> 0x18 <= 0) || (0x3b < (diff_random(99) & 0xffff))) {
    param_2[10] = 0;
    param_2[0xc] = 0;
  }
  else {
    param_2[10] = 1;
    if (0x3f < (diff_random(99) & 0xffff)) {
      param_2[10] = param_2[10] + 1;
      if (0x4d < (diff_random(99) & 0xffff)) {
        param_2[10] = param_2[10] + 1;
        if (0x56 < (diff_random(99) & 0xffff)) {
          param_2[10] = param_2[10] + 1;
        }
      }
    }
    if (DAT_0021084c >> 0x18 < param_2[10]) {
      param_2[10] = DAT_0021084c >> 0x18;
    }
    (*(undefined1 *)((char *)&DAT_0021084c + 3)) = (*(undefined1 *)((char *)&DAT_0021084c + 3)) - (signed char)param_2[10];
    pvVar5 = util_alloc_zeroed_b(param_2[10] * 0x28,"..\\astro\\universe.cpp",0x42d);
    param_2[0xc] = (int)pvVar5;
    for (local_a0 = 0; local_a0 < param_2[10]; local_a0 = local_a0 + 1) {
      universe_moon_orbit(param_2[3],param_2[4],param_2[5],(int)(short)*param_2, *(int *)(param_1 + 0x26) >> 0x10,(int)(short)local_a0, param_2[0xc] + local_a0 * 0x28 + 0xc);
      *(uint *)(param_2[0xc] + local_a0 * 0x28 + 8) = crt_rand();
      strcpy(local_9c,(char *)param_2[7]);
      cVar1 = *(signed char *)(param_2[7] + strlen((char *)param_2[7]) + -1);
      if (((cVar1 != 'X') && (cVar1 != 'V')) && (cVar1 != 'I')) {
        strcat(local_9c,&DAT_000f6637);
      }
      strcat(local_9c,&DAT_00160530 + local_a0 * 2);
      *(char **)(param_2[0xc] + local_a0 * 0x28 + 0x1c) = util_27a08(local_9c);
      iVar7 = param_2[0xc] + local_a0 * 0x28;
      *(signed char *)(param_2[0xc] + local_a0 * 0x28 + 0x22) = (signed char)universe_moon_class(param_1,*(undefined4 *)(iVar7 + 0xc),*(undefined4 *)(iVar7 + 0x10) ,*(undefined4 *)(iVar7 + 0x14), *(int *)((char *)param_2 + 0x21) >> 0x18);
    }
  }
  *(byte *)(param_2 + 8) &= 0xfe;
  return;
}

undefined4 universe_planet_class(int param_1,int param_2)

{
  int local_38;
  undefined4 local_34;
  int local_30;
  int local_2c;
  int local_28;
  int local_24;
  int local_20;
  uint local_14;
  
  local_14 = universe_star_value(*(int *)(param_1 + 0x22) >> 0x10,(universe_combine_coords (*(undefined4 *)(param_2 + 0xc),*(undefined4 *)(param_2 + 0x10), *(undefined4 *)(param_2 + 0x14))));
  local_30 = (short)local_14;
  if (((local_30 >= 1) && (3 >= local_30))) {
    local_14 = diff_random(99);
    if ((local_14 & 0xffff) < 0x2d) {
      local_14 = diff_random(99);
      if ((local_14 & 0xffff) < 0x5a) {
        local_14 = diff_random(99);
        if ((local_14 & 0xffff) < 0x5d) {
          local_14 = diff_random(2);
          if ((local_14 & 0xffff) == 0) {
            local_34 = universe_class_budget(param_1,param_2,3,10);
          }
          else if ((local_14 & 0xffff) == 1) {
            local_34 = universe_class_budget(param_1,param_2,4,10);
          }
          else {
            local_34 = universe_class_budget(param_1,param_2,5,10);
          }
        }
        else if (((*(int *)(param_1 + 0x22) >> 0x10 <= 0x19) || ((*(unsigned *)(param_1 + 0x20) & 0x10) == 0))) {
          local_34 = universe_class_budget(param_1,param_2,2,10);
        }
        else {
          local_34 = universe_class_budget(param_1,param_2,0xd,10);
        }
      }
      else {
        local_14 = diff_random(2);
        if ((local_14 & 0xffff) == 0) {
          local_34 = universe_class_budget(param_1,param_2,2,10);
        }
        else if ((local_14 & 0xffff) == 1) {
          local_34 = universe_class_budget(param_1,param_2,10,8);
        }
        else {
          local_34 = universe_class_budget(param_1,param_2,8,8);
        }
      }
    }
    else if (((*(int *)(param_1 + 0x22) >> 0x10 <= 0x19) || ((*(unsigned *)(param_1 + 0x20) & 0x10) == 0))) {
      local_34 = universe_class_budget(param_1,param_2,2,10);
    }
    else {
      local_34 = universe_class_budget(param_1,param_2,0xc,10);
    }
  }
  else {
    if (local_30 < 1) {
      local_14 = diff_random(99);
      if ((local_14 & 0xffff) < 0x2f) {
        local_14 = diff_random(99);
        if ((local_14 & 0xffff) >= 0x41) {
          local_34 = universe_class_budget(param_1,param_2,6,9);
        }
        else {
          local_34 = universe_class_budget(param_1,param_2,8,8);
        }
      }
      else {
        local_34 = universe_class_budget(param_1,param_2,9,8);
      }
    }
    else {
      local_14 = diff_random(99);
      if ((local_14 & 0xffff) >= 0x32) {
        local_34 = universe_class_budget(param_1,param_2,1,0xb);
      }
      else {
        local_14 = diff_random(99);
        if ((local_14 & 0xffff) >= 0x50) {
          local_34 = universe_class_budget(param_1,param_2,0,0xb);
        }
        else {
          local_14 = diff_random(99);
          if ((local_14 & 0xffff) >= 0x5a) {
            local_34 = universe_class_budget(param_1,param_2,8,8);
          }
          else {
            local_14 = diff_random(99);
            if ((local_14 & 0xffff) >= 0x5f) {
              local_34 = universe_class_budget(param_1,param_2,0xb,8);
            }
            else {
              local_14 = diff_random(99);
              if ((local_14 & 0xffff) >= 0x61) {
                local_34 = universe_class_budget(param_1,param_2,0xf,1);
              }
              else {
                local_14 = diff_random(2);
                if ((local_14 & 0xffff) == 0) {
                  local_34 = universe_class_budget(param_1,param_2,7,0xb);
                }
                else if ((local_14 & 0xffff) == 2) {
                  local_34 = universe_class_budget(param_1,param_2,8,8);
                }
                else {
                  local_34 = universe_class_budget(param_1,param_2,0xe,0);
                }
              }
            }
          }
        }
      }
    }
  }
  return local_34;
}

undefined4 universe_class_budget(int param_1,int *param_2,undefined4 param_3,undefined4 param_4)

{
  int iVar1;
  undefined4 uVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  undefined4 local_2c;
  signed char local_28;
  int local_14;
  
  if (DAT_001604f5 >> 0x18 < 1) {
    uVar2 = config_error_exit_code();
    sttng_fatal_error(1,"Internal Error\n",uVar2);
  }
  iVar3 = universe_5d8e4(param_3);
  iVar4 = universe_5d8e4(param_4);
  iVar1 = *param_2;
  iVar5 = *(int *)(param_1 + 0x2c) - iVar1;
  if ((DAT_001604f5 >> 0x18) - (DAT_001604f5 >> 0x1f) >> 1 < iVar5) {
    uVar2 = config_error_exit_code();
    sttng_fatal_error(1,"Internal Error\n",uVar2);
  }
  local_28 = (signed char)iVar3;
  if (iVar1 == 0) {
    (*(undefined1 *)((char *)&DAT_001604f5 + 3)) = (*(undefined1 *)((char *)&DAT_001604f5 + 3)) - local_28;
    local_2c = param_3;
  }
  else {
    local_14 = DAT_001604f5 >> 0x18;
    if (iVar5 != 1) {
      if (iVar5 == 2) {
        local_14 = DAT_001604f5 >> 0x19;
      }
      else {
        local_14 = (local_14 + -6) / (iVar5 + -1);
      }
    }
    if (local_14 < 2) {
      uVar2 = config_error_exit_code();
      sttng_fatal_error(1,"Internal Error\n",uVar2);
    }
    if (local_14 >= iVar3) {
      (*(undefined1 *)((char *)&DAT_001604f5 + 3)) = (*(undefined1 *)((char *)&DAT_001604f5 + 3)) - local_28;
      local_2c = param_3;
    }
    else {
      if (local_14 >= iVar4) {
        (*(undefined1 *)((char *)&DAT_001604f5 + 3)) = (*(undefined1 *)((char *)&DAT_001604f5 + 3)) - ((signed char)iVar4);
        local_2c = param_4;
      }
      else {
        (*(undefined1 *)((char *)&DAT_001604f5 + 3)) = (*(undefined1 *)((char *)&DAT_001604f5 + 3)) + -2;
        local_2c = 8;
      }
    }
  }
  return local_2c;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x5d8e4, 114 bytes. */
undefined4 universe_5d8e4(int param_1)

{
  undefined4 local_14;
  
  if ((param_1 == 0xe) || (param_1 == 0xf)) {
    local_14 = 6;
  }
  else if ((param_1 == 0) || (param_1 == 1)) {
    local_14 = 4;
  }
  else if ((((param_1 == 8) || (param_1 == 9)) || (param_1 == 10)) || (param_1 == 0xb)) {
    local_14 = 2;
  }
  else {
    local_14 = 4;
  }
  return local_14;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x11b7d4.
 *  @note DOS VA 0x5d956, 42 bytes. */
void universe_5d956(int param_1)

{
  (*(undefined1 *)((char *)&DAT_0021084c + 2)) = 0;
  (*(undefined1 *)((char *)&DAT_0021084c + 3)) = 10;
  DAT_00210850 = *(undefined1 *)(param_1 + 0x2c);
  return;
}

int universe_combine_coords(int param_1,int param_2,int param_3)

{
  return ((param_3 * 0xe10 + param_2 * 0x3c + param_1) * 0x400) / 0x1f2;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x5d9ca, 128 bytes. */
undefined4 universe_5d9ca(void)

{
  uint uVar1;
  undefined4 uStack_14;
  
  uVar1 = diff_random(99);
  if ((uVar1 & 0xffff) >= 0x14) {
    uVar1 = diff_random(99);
    if ((uVar1 & 0xffff) >= 0x62) {
      uStack_14 = 3;
    }
    else {
      uStack_14 = 2;
    }
  }
  else {
    uVar1 = diff_random(99);
    if ((uVar1 & 0xffff) >= 0x52) {
      uStack_14 = 1;
    }
    else {
      uStack_14 = 0;
    }
  }
  return uStack_14;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x5da4a, 210 bytes. */
undefined4 universe_5da4a(int param_1,short param_2)

{
  uint uVar1;
  uint uVar2;
  bool bStack_14;
  
  if (param_1 == 0) {
    uVar1 = diff_random(99);
    bStack_14 = 0x3b < (uVar1 & 0xffff);
    uVar2 = (uint)((uVar1 & 0xffff) >> 8);
  }
  else if (param_1 == 1) {
    uVar1 = diff_random(99);
    bStack_14 = 0x27 < (uVar1 & 0xffff);
    uVar2 = (uint)((uVar1 & 0xffff) >> 8);
  }
  else if (param_2 == 0) {
    uVar1 = diff_random(99);
    bStack_14 = 0x4f < (uVar1 & 0xffff);
    uVar2 = (uint)((uVar1 & 0xffff) >> 8);
  }
  else {
    uVar1 = diff_random(99);
    bStack_14 = 0x5e < (uVar1 & 0xffff);
    uVar2 = (uint)((uVar1 & 0xffff) >> 8);
  }
  return CONCAT31(uVar2,bStack_14);
}

extern undefined1 tbl_planet_orbit_dAU;
/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x11b834.
 *  @note DOS VA 0x5db1c, 141 bytes. */
void universe_5db1c(int *param_1,undefined4 param_2,undefined4 param_3)

{
  int iVar1;
  
  iVar1 = (int)((uint)*(ushort *)(&tbl_planet_orbit_dAU + (short)param_3 * 2) * (int)(short)param_2) / 10;
  param_1[2] = (int)(short)(iVar1 / 0xe10);
  iVar1 = iVar1 + param_1[2] * -0xe10;
  param_1[1] = (int)(short)(iVar1 / 0x3c);
  *param_1 = (int)((short)iVar1 + (short)param_1[1] * -0x3c);
  return;
}

void universe_moon_orbit(int param_1,int param_2,int param_3,undefined4 param_4,undefined4 param_5,
                        undefined4 param_6,int *param_7)

{
  int local_34;
  int local_30;
  int local_2c;
  int local_28;
  uint local_24;
  int local_20;
  int local_1c;
  int local_18;
  uint local_14;
  
  if ((short)param_4 == 0xe) {
    local_14 = 0x3f;
  }
  else {
    universe_5db1c(&local_20,(int)(short)param_5,(int)(short)((short)param_4 + 1));
    local_24 = (local_20 + local_18 * 0xe10 + local_1c * 0x3c) - (param_1 + param_2 * 0x3c + param_3 * 0xe10);
    local_14 = local_24 - local_24 / 10 >> 2;
  }
  if ((0x3f < local_14) || (local_14 == 0)) {
    local_14 = 0x3f;
  }
  local_24 = local_14 >> 1;
  local_30 = (short)diff_random(local_24 & 0xffff) + (short)local_24;
  local_24 = param_1 + param_3 * 0xe10 + param_2 * 0x3c + (int)(short)param_6 * local_14 + (int)local_30;
  param_7[2] = (int)(short)(local_24 / 0xe10);
  local_24 = local_24 + param_7[2] * -0xe10;
  param_7[1] = (int)(short)(local_24 / 0x3c);
  local_34 = (short)local_24 + (short)param_7[1] * -0x3c;
  *param_7 = (int)local_34;
  return;
}

bool universe_set_inhabited(int param_1,int param_2,undefined4 param_3)

{
  byte *pbVar1;
  bool bVar2;
  uint uVar3;
  
  uVar3 = diff_random(0xffff);
  if (param_2 == 0) {
    *(byte *)(param_1 + 0x20) |= 0x10;
    bVar2 = true;
  }
  else {
    if ((*(int *)(param_1 + 0x21) >> 0x18 == 0xc) || (*(int *)(param_1 + 0x21) >> 0x18 == 0xd)) {
      bVar2 = true;
    }
    else if (*(int *)(param_1 + 0x21) >> 0x18 == 0xf) {
      bVar2 = 0x31 < (diff_random(99) & 0xffff);
    }
    else if ((*(int *)(param_1 + 0x21) >> 0x18 == 0) || (*(int *)(param_1 + 0x21) >> 0x18 == 7)) {
      bVar2 = 0x4f < (diff_random(99) & 0xffff);
    }
    else if ((((*(int *)(param_1 + 0x21) >> 0x18 == 2) || (*(int *)(param_1 + 0x21) >> 0x18 == 4)) || (*(int *)(param_1 + 0x21) >> 0x18 == 5)) || ((*(int *)(param_1 + 0x21) >> 0x18 == 6 || (*(int *)(param_1 + 0x21) >> 0x18 == 10)))) {
      bVar2 = 0x59 < (diff_random(99) & 0xffff);
    }
    else {
      bVar2 = 0x5e < (diff_random(99) & 0xffff);
    }
    if ((bVar2)) {
      *(byte *)(param_1 + 0x20) = *(byte *)(param_1 + 0x20) | 0x10;
      if ((*(int *)(param_1 + 0x28) != 0)) {
        bVar2 = 0x5e < (diff_random(99) & 0xffff);
        if (bVar2) {
          pbVar1 = (byte *)(*(int *)(param_1 + 0x30) + 0x20);
          *pbVar1 = *pbVar1 | 0x10;
        }
          }
    }
  }
  runtime_b1b79(uVar3 & 0xffff);
  return bVar2;
}

undefined4 universe_moon_class(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4,int param_5
                   )

{
  int local_2c;
  int local_28;
  int local_24;
  int local_20;
  uint local_1c;
  int local_18;
  undefined4 local_14;
  
  local_20 = universe_combine_coords(param_2,param_3,param_4);
  local_1c = universe_star_value(*(int *)(param_1 + 0x22) >> 0x10,local_20);
  if ((((short)local_1c) < 1) || (3 < ((short)local_1c))) {
    if (((short)local_1c) < 1) {
      if ((param_5 == 6) && (local_1c = diff_random(99), 0x2e < (local_1c & 0xffff))) {
        local_14 = 9;
      }
      else {
        local_14 = 8;
      }
    }
    else if ((((param_5 == 0xe) || (param_5 == 0xf)) || (param_5 == 0)) && (local_1c = diff_random(99), 0x31 < (local_1c & 0xffff))) {
      local_14 = 1;
    }
    else if (param_5 == 1) {
      local_1c = diff_random(99);
      if ((local_1c & 0xffff) >= 0x5a) {
        local_14 = 8;
      }
      else {
        local_1c = diff_random(1);
        if ((local_1c & 0xffff) == 0) {
          local_14 = 0xb;
        }
        else {
          local_14 = 7;
        }
      }
    }
    else {
      local_14 = 8;
    }
  }
  else if ((((param_5 == 0xc) || (param_5 == 0xd)) || ((param_5 == 5 || ((param_5 == 4 || (param_5 == 3)))))) || (param_5 == 2)) {
    local_1c = diff_random(1);
    if ((local_1c & 0xffff) == 0) {
      local_14 = 10;
    }
    else {
      local_14 = 8;
    }
  }
  else {
    local_14 = 8;
  }
  return local_14;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x11bdac.
 *  @note DOS VA 0x5e078, 147 bytes. */
void universe_5e078(int param_1)

{
  int local_24;
  int local_20;
  int local_1c;
  byte *local_18;
  int local_14;
  
  local_24 = damage_6f463(0);
  if (0x22 < local_24) {
    local_24 = *(int *)(param_1 * 2 + DAT_0021075c);
    local_18 = (byte *)(DAT_00210758 + *(short *)(param_1 * 2 + DAT_0021075c) * 2);
    for (local_14 = 0; local_14 < (local_24 >> 0x10) - (int)(*(short *)(param_1 * 2 + DAT_0021075c)); local_14++) {
      *local_18 = *local_18 | 1;
      local_18 = local_18 + 2;
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x11be54.
 *  @note DOS VA 0x5e10b, 62 bytes. */
void universe_5e10b(int param_1)

{
  byte *pbVar2;
  int local_14;
  
  local_14 = damage_6f463(0);
  if ((param_1 != -1) && (0x22 < local_14)) {
    pbVar2 = (byte *)(param_1 * 2 + DAT_00210758);
    *pbVar2 = *pbVar2 | 0xc;
  }
  return;
}

extern char * PTR_s_fe0900bf_vac_00159e58;
/** @brief (inferred [inf]) contains the string "[dec] trivial body: voice_play(PTR_s_fe0900bf_vac_00159e58,1)"
 *  @note Mac TrekGame.ppc: 0x11cbf8.
 *  @note DOS VA 0x5e178, 33 bytes. */
void universe_voice_play_wrapper(void)

{
  voice_play(PTR_s_fe0900bf_vac_00159e58,1);
  return;
}

extern char * PTR_s_fe0900bd_vac_00159e50;
/** @brief (inferred [inf]) contains the string "[dec] trivial body: voice_play(PTR_s_fe0900bd_vac_00159e50,1)"
 *  @note Mac TrekGame.ppc: 0x11cc28.
 *  @note DOS VA 0x5e199, 33 bytes. */
void universe_voice_play_wrapper_5e199(void)

{
  voice_play(PTR_s_fe0900bd_vac_00159e50,1);
  return;
}

extern char * PTR_s_fe0900c0_vac_00159e5c;
void universe_5e1ba(undefined4 param_1)

{
  
  voice_play(PTR_s_fe0900c0_vac_00159e5c,1);
  if ((!(universe_5e57c(param_1))) && (!!(universe_5e55c(param_1)))) {
    universe_5e254(0x44);
  }
  return;
}

extern char * PTR_s_fe0900be_vac_00159e54;
void universe_5e207(undefined4 param_1)

{
  
  voice_play(PTR_s_fe0900be_vac_00159e54,1);
  if ((!(universe_5e57c(param_1))) && (!!(universe_5e55c(param_1)))) {
    universe_5e254(0x45);
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x5e254, 295 bytes. */
uint universe_5e254(uint param_1)

{
  int local_22c;
  int local_228;
  int local_224;
  uint local_220;
  int local_21c;
  int local_218;
  int local_18;
  int local_14;
  
  local_218 = 0;
  local_18 = param_1;
  if (0x43 < local_18) {
    if (local_18 < 0x45) {
      local_21c = 0;
    }
    else if (local_18 == 0x45) {
      local_21c = 1;
    }
  }
  for (local_220 = 1; (int)local_220 < 0xe; local_220 = local_220 + 1) {
    if ((int)(diff_random(99) & 0xffff) < (*(int *)(local_220 * 2 + local_21c * 0x1c + 0x160636)) >> 0x10) {
      damage_cannot_perform_damagegetsystem(0,local_220);
      damage_unknown_ship_system(0,local_220,3);
      damage_cannot_perform_damagegetsystem(0,local_220);
      if (*(int *)(local_220 * 4 + 0x160600) != 0) {
        voice_play(*(undefined4 *)(local_220 * 4 + 0x160600),1);
      }
    }
    local_18 = local_220;
  }
  return local_18;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x5e55c, 31 bytes. */
undefined1 universe_5e55c(int param_1)

{
  return *(undefined1 *)(param_1 + 0x24);
}

/** @brief (not yet identified)
 *  @note DOS VA 0x5e57c, 31 bytes. */
undefined1 universe_5e57c(int param_1)

{
  return *(undefined1 *)(param_1 + 0x23);
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x11bebc.
 *  @note DOS VA 0x5e59c, 109 bytes. */
undefined4 universe_5e59c(undefined4 param_1)

{
  int iVar1;
  undefined4 local_18;
  
  if ((short)param_1 == -1) {
    iVar1 = ((int)DAT_0021086a >> 0x10) * 2;
    local_18 = (int)(*(undefined2 *)(&DAT_0016068c + iVar1));
    if (((int)DAT_0021086a >> 0x10) + 1 >= 0x200) {
      DAT_0021086a = DAT_0021086a & 0xffff;
    }
    else {
      (*(undefined2 *)((char *)&DAT_0021086a + 2)) = (*(undefined2 *)((char *)&DAT_0021086a + 2)) + 1;
    }
  }
  else {
    local_18 = CONCAT22((short)((uint)((short)param_1 * 2) >> 0x10), *(undefined2 *)(&DAT_0016068c + (short)param_1 * 2));
  }
  return local_18;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x11bf44.
 *  @note DOS VA 0x5e609, 108 bytes. */
int universe_5e609(int param_1,int param_2,int param_3)

{
  
  return universe_5e675(param_1 / 0x14,param_2 / 0x14,param_3 / 0x14);
}

int universe_5e675(int param_1,int param_2,int param_3)

{
  int iVar1;
  
  iVar1 = param_1 + param_2 * 8 + param_3 * 0x40;
  if ((iVar1 < 0) || (0x1ff < iVar1)) {
    sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
  }
  return iVar1;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x5e6ce, 32 bytes. */
undefined4 universe_5e6ce(undefined1 param_1)

{
  undefined4 in_EAX;
  
  return CONCAT22((short)(((int)(param_1) & 0xffffff1f) >> 0x10),(ushort)(byte)((int)(param_1) & 0xffffff1f));
}

int universe_5e7f8(...);
/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x5e6ee, 79 bytes. */
uint universe_5e6ee(undefined4 param_1,undefined2 param_2)

{
  int iVar1;
  
  iVar1 = universe_5e7f8((undefined2)param_1,(*(undefined2 *)((char *)&param_1 + 2)),param_2);
  return (uint)(iVar1 << 10) / 0x1f2;
}

uint universe_star_value(undefined4 param_1,uint param_2)

{
  uint local_18;
  int local_14;
  
  if ((short)param_1 <= 5) {
    local_18 = param_2 >> 0xc;
  }
  else if ((short)param_1 <= 0xf) {
    local_18 = param_2 / 0xa00;
  }
  else if ((short)param_1 <= 0x19) {
    local_18 = param_2 / 0x600;
  }
  else if ((short)param_1 <= 0x23) {
    local_18 = param_2 / 0x300;
  }
  else if ((short)param_1 <= 0x2d) {
    local_18 = param_2 >> 9;
  }
  else if ((short)param_1 <= 0x37) {
    local_18 = param_2 / 0x180;
  }
  else {
    local_18 = param_2 >> 7;
  }
  return local_18;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x5e7f8, 64 bytes. */
int universe_5e7f8(ushort param_1,ushort param_2,ushort param_3)

{
  return (uint)param_1 * 0xe10 + (uint)param_2 * 0x3c + (uint)param_3;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x5e838, 103 bytes. */
void universe_5e838(uint param_1,ushort *param_2,short *param_3,short *param_4)

{
  *param_2 = (ushort)(param_1 / 0xe10);
  param_1 = param_1 + (uint)*param_2 * -0xe10;
  *param_3 = (short)(param_1 / 0x3c);
  *param_4 = (short)param_1 + *param_3 * -0x3c;
  return;
}

undefined * univrtns_subspace_communications_relay(undefined4 param_1)

{
  if ((signed char)param_1 == ' ') {
    strcpy(&DAT_00210870,"star");
  }
  else if ((signed char)param_1 == '!') {
    strcpy(&DAT_00210870,"planet");
  }
  else if ((signed char)param_1 == '\"') {
    strcpy(&DAT_00210870,"moon");
  }
  else if ((signed char)param_1 == '@') {
    strcpy(&DAT_00210870,"Antimatter Cloud");
  }
  else if ((signed char)param_1 == 'A') {
    strcpy(&DAT_00210870,"Ion Storm");
  }
  else if ((signed char)param_1 == 'B') {
    strcpy(&DAT_00210870,"Quasaroid");
  }
  else if ((signed char)param_1 == 'C') {
    strcpy(&DAT_00210870,"Rogue Planet");
  }
  else if ((signed char)param_1 == 'D') {
    strcpy(&DAT_00210870,"Blackhole");
  }
  else if ((signed char)param_1 == 'E') {
    strcpy(&DAT_00210870,"Subspace Vortex");
  }
  else if ((signed char)param_1 == 'F') {
    strcpy(&DAT_00210870,"unknown hazard");
  }
  else if ((signed char)param_1 == -0x80) {
    strcpy(&DAT_00210870,"Deepspace Station");
  }
  else if ((signed char)param_1 == -0x7f) {
    strcpy(&DAT_00210870,"subspace communications relay");
  }
  else if ((signed char)param_1 == -0x7e) {
    strcpy(&DAT_00210870,"navigational & scanning buoy");
  }
  else if ((signed char)param_1 == -0x7d) {
    strcpy(&DAT_00210870,"Starbase");
  }
  else if ((signed char)param_1 == -0x7c) {
    strcpy(&DAT_00210870,"Outpost");
  }
  return &DAT_00210870;
}

undefined * universe_star_class_str(undefined4 param_1)

{
  short local_18;
  short local_14;
  
  local_18 = (short)param_1 / 10;
  if (local_18 == 0) {
    strcpy(&DAT_00210870,&DAT_000f67ca);
  }
  else if (local_18 == 1) {
    strcpy(&DAT_00210870,&DAT_000f67cc);
  }
  else if (local_18 == 2) {
    strcpy(&DAT_00210870,&DAT_000f67ce);
  }
  else if (local_18 == 3) {
    strcpy(&DAT_00210870,&DAT_000f67d0);
  }
  else if (local_18 == 4) {
    strcpy(&DAT_00210870,&DAT_000f67d2);
  }
  else if (local_18 == 5) {
    strcpy(&DAT_00210870,&DAT_000f67d4);
  }
  else {
    strcpy(&DAT_00210870,&DAT_000f67d6);
  }
  local_14 = (short)param_1 % 10;
  univrtns_append_number((int)local_14,&DAT_00210870);
  strcat(&DAT_00210870,&DAT_000f67d8);
  return &DAT_00210870;
}
