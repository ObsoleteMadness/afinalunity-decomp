/** @file ai.cpp */

#define NOPROTO_ai_76c68
#define NOPROTO_ai_77265
#define NOPROTO_ai_76ca6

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

/** Script argument (0xffffffff = none) handed to the viewscreen/flight movie code. [inf] Was Ghidra DAT_00167f8c (DOS 0x167f8c). */
#define g_viewscr_trigger_arg (DAT_00167f8c)

/** Flag set to 1 in flight_combined_reactor_output. [inf] Was Ghidra DAT_00210e04 (DOS 0x210e04). */
#define g_flight_flag_c (DAT_00210e04)

/** Flag cleared in flight_combined_reactor_output. [inf] Was Ghidra DAT_00210d54 (DOS 0x210d54). */
#define g_flight_flag_d (DAT_00210d54)

/** Set to 1 by reactor_warning while the warning is showing. [inf] Was Ghidra DAT_00210df8 (DOS 0x210df8). */
#define g_reactor_warning_active (DAT_00210df8)

/** Current hail request record (who is being hailed and the response state) used by the bridge speech code. [inf] Was Ghidra DAT_00211580 (DOS 0x211580). */
#define g_hail_info (DAT_00211580)

/** Target/selection id, 0xffffffff = none. [inf] Was Ghidra DAT_00166430 (DOS 0x166430). */
#define g_space_target_id (DAT_00166430)

/** Set to 3 during space initialisation. [inf] Was Ghidra DAT_00210e18 (DOS 0x210e18). */
#define g_space_init_mode (DAT_00210e18)

/** Block read/written with the save game by space_81ab1/bad_file_load (4 bytes). [inf] Was Ghidra DAT_00210e94 (DOS 0x210e94). */
#define g_space_saved_block (DAT_00210e94)

/** Left of the menu layout rectangle. [inf] Was Ghidra DAT_0016838c (DOS 0x16838c). */
#define g_menu_rect_x0 (DAT_0016838c)

/** Right of the menu layout rectangle. [inf] Was Ghidra DAT_00168394 (DOS 0x168394). */
#define g_menu_rect_x1 (DAT_00168394)

/** Top of the menu layout rectangle. [inf] Was Ghidra DAT_00168390 (DOS 0x168390). */
#define g_menu_rect_y0 (DAT_00168390)

/** Bottom of the menu layout rectangle. [inf] Was Ghidra DAT_00168398 (DOS 0x168398). */
#define g_menu_rect_y1 (DAT_00168398)

/** Byte flag set when the menu needs redrawing. [inf] Was Ghidra DAT_00210d95 (DOS 0x210d95). */
#define g_menu_dirty (DAT_00210d95)

/** Dashboard text record drawn by ai_76827 for the ship status report. [inf] Was Ghidra DAT_001657bc (DOS 0x1657bc). */
#define g_ai_dash_text (DAT_001657bc)

/** Dashboard gauge A, drawn by ai_76705 with step 0.1 (0x3dcccccd). [inf] Was Ghidra DAT_001656d4 (DOS 0x1656d4). */
#define g_ai_dash_bar_a (DAT_001656d4)

/** Dashboard gauge B, drawn by ai_76705 with step 0.05. [inf] Was Ghidra DAT_001656f4 (DOS 0x1656f4). */
#define g_ai_dash_bar_b (DAT_001656f4)

/** Dashboard gauge C, drawn by ai_76705 with step 0.05. [inf] Was Ghidra DAT_00165718 (DOS 0x165718). */
#define g_ai_dash_bar_c (DAT_00165718)

/** Dashboard meter A, drawn by ai_76794 (full scale 1.0). [inf] Was Ghidra DAT_0016576c (DOS 0x16576c). */
#define g_ai_dash_meter_a (DAT_0016576c)

/** Dashboard meter B (full scale 1.0). [inf] Was Ghidra DAT_00165730 (DOS 0x165730). */
#define g_ai_dash_meter_b (DAT_00165730)

/** Dashboard meter C (full scale 1.0). [inf] Was Ghidra DAT_0016579c (DOS 0x16579c). */
#define g_ai_dash_meter_c (DAT_0016579c)

/** Dashboard meter D (full scale 1.0). [inf] Was Ghidra DAT_00165748 (DOS 0x165748). */
#define g_ai_dash_meter_d (DAT_00165748)

/** Dashboard meter E (full scale 1.0). [inf] Was Ghidra DAT_001657ac (DOS 0x1657ac). */
#define g_ai_dash_meter_e (DAT_001657ac)

/** Dashboard meter F (full scale 0.8, 0x3f4ccccd). [inf] Was Ghidra DAT_0016575c (DOS 0x16575c). */
#define g_ai_dash_meter_f (DAT_0016575c)

/** Hail state byte; 0xff = none (ai_76c68/76ca6 reset it). [inf] Was Ghidra DAT_00211584 (DOS 0x211584). */
#define g_hail_state (DAT_00211584)

/** Hail target id; 0xffffffff = none. [inf] Was Ghidra DAT_0021157c (DOS 0x21157c). */
#define g_hail_target_id (DAT_0021157c)
void ai_76c68(void);
void ai_77265(void);

int runtime_b0b03(...);
int runtime_b80bc(...);
int runtime_b81ec(...);
int runtime_b8228(...);
int runtime_b82c0(...);
int runtime_b83b8(...);
int runtime_b84b8(...);
undefined1 ai_76ca6(void);

void ai_entity_pointer_within(int param_1)

{
  int iVar1;
  undefined4 uVar2;
  int iVar3;
  bool bVar4;

  if (param_1 != 0) {
    bVar4 = param_1 == g_player_ship;
    iVar1 = *(int *)(param_1 + 0x4c);
    if (iVar1 == 0) {
      mono_print("%s\n","Entity pointer within system is null.");
      mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\engineer\\ai.cpp",0x1a2);
      uVar2 = config_error_exit_code();
      sttng_fatal_error(0,"Entity pointer within system is null.",uVar2);
    }
    if (bVar4) {
      iVar3 = ship_status_report(param_1,1);
    }
    else {
      iVar3 = ai_enemy_hps(param_1);
      if ((((*(uint * )(iVar1 + 0x1a8) & 0x7fffffff) == 0) && (iVar3 < 0x14)) && (*(int * )(iVar1 + 0x7a8) == 0)) {
        if (*(int * )(iVar1 + 0x7c4) == 0) {
          scanner_92bc8(*(undefined4 *)(iVar1 + 0x1c),"Engaging self-destruct mechanism.");
          *(int *)(iVar1 + 0x7a8) = g_game_clock + 0x16bc;
          audio_7515c(0x80,0x246,1);
          audio_7515c(0x80,0x5af,1);
        }
      }
    }
    *(int *)(iVar1 + 0x44) = iVar3;
    *(int *)(param_1 + 0xf4) = iVar3;
  }
  return;
}

/** @brief (inferred [inf]) contains the string "enemy hps: %d\\n"
 *  @note DOS VA 0x75c38, 294 bytes. */
int ai_enemy_hps(int param_1)

{
  int local_34;
  int local_30;
  int local_2c;
  int local_28;
  int local_24;
  int local_20;
  int local_1c;
  int local_18;
  int local_14;

  local_1c = *(int *)(param_1 + 0x4c);
  local_30 = damage_6f8d1(param_1);
  local_2c = damage_6f99f(param_1);
  local_28 = ship_units08_11_percent(param_1);
  local_24 = ship_units15_16_percent(param_1);
  if (local_30 > 0) {
    *(byte *)(local_1c + 0x2a) &= 0xdf;
  }
  else {
    *(byte *)(local_1c + 0x2a) |= 0x20;
  }
  if (local_28 > 0) {
    *(byte *)(local_1c + 0x2a) &= 0xbf;
  }
  else {
    *(byte *)(local_1c + 0x2a) |= 0x40;
  }
  if (!!(texture_8ac6f(local_1c))) {
    *(byte *)(local_1c + 0x2b) |= 2;
  }
  else {
    *(byte *)(local_1c + 0x2b) &= 0xfd;
  }
  if (((local_2c != 0) && (local_24 != 0))) {
    *(byte *)(local_1c + 0x2a) &= 0xef;
  }
  else {
    *(byte *)(local_1c + 0x2a) |= 0x10;
  }
  local_1c = local_30 * 2 + (local_2c * 3 + local_28) + local_24 * 2 >> 3;
  mono_print("enemy hps: %d\n",local_1c);
  return local_1c;
}

extern undefined * PTR_FUN_001656a8;
/** Readiness calculations and display targets for one ship status update. */
struct ShipStatusFrame {
  int second_indicator;
  int first_indicator;
  int score_ceiling;
  int score_floor;
  int display_band;
  int adjusted_power;
  int adjusted_balance;
  int weapon_flags;
  int shield_flags;
  int propulsion;
  int weapon;
  int power;
  int shield;
  int reactor_balance;
  int second_reactor;
  int first_reactor;
  int ship;
  int reactor_status;
  int subsystem_status;
  int dashboard;
};

extern const double readiness_percent;        /* DOS 0xf8e94 */
extern const double readiness_display_scale;  /* DOS 0xf8e9c */
extern const double first_indicator_minimum;  /* DOS 0xf8ea4 */
extern const double second_indicator_minimum; /* DOS 0xf8eac */
typedef void (*ReadinessDisplayUpdate)(int dashboard);
extern ReadinessDisplayUpdate display_status_bands[]; /* DOS 0x1656a8 */

/** Computes overall ship readiness and refreshes the damage and engineering display state.
 *  @note DOS VA 0x75d5e, 1250 bytes.
 */
int ship_status_report(int systems, char update_display)
{
  ShipStatusFrame frame;

  frame.dashboard = *(int *)(systems + 0x20);
  frame.subsystem_status = systems + 0x58;
  frame.reactor_status = systems + 0xc0;
  frame.ship = *(int *)(systems + 0x4c);
  frame.first_reactor = (int)((double)*(int *)(frame.reactor_status + 0x1c) /
                            (double)*(int *)(frame.reactor_status + 0x20) * readiness_percent);
  frame.second_reactor = (int)((double)*(int *)(frame.reactor_status + 0x24) /
                             (double)*(int *)(frame.reactor_status + 0x28) * readiness_percent);
  frame.reactor_balance = 50 - (frame.first_reactor >> 1) + (frame.second_reactor >> 1);
  *(int *)(frame.reactor_status + 0x2c) = frame.first_reactor;
  *(int *)(frame.reactor_status + 0x30) = frame.second_reactor;
  frame.shield = ship_shield_percent(systems);
  frame.power = ship_power_percent(systems);
  frame.weapon = ship_weapons_percent(systems);
  frame.propulsion = ship_engines_percent(systems);
  if (frame.ship != 0) {
    if (frame.shield > 0) {
      *(byte *)(frame.ship + 0x2a) &= 0xdf;
      frame.shield_flags = frame.ship + 0x28;
    }
    else {
      *(byte *)(frame.ship + 0x2a) |= 0x20;
      frame.shield_flags = frame.ship + 0x28;
    }
    if (frame.weapon > 0) {
      *(byte *)(frame.ship + 0x2a) &= 0xbf;
      frame.weapon_flags = frame.ship + 0x28;
    }
    else {
      *(byte *)(frame.ship + 0x2a) |= 0x40;
      frame.weapon_flags = frame.ship + 0x28;
    }
    if (!!(texture_8ac6f(frame.ship))) {
      *(byte *)(frame.ship + 0x2b) |= 2;
    }
    else {
      *(byte *)(frame.ship + 0x2b) &= 0xfd;
    }
    if (((frame.power != 0) && (frame.propulsion != 0))) {
      *(byte *)(frame.ship + 0x2a) &= 0xef;
    }
    else {
      *(byte *)(frame.ship + 0x2a) |= 0x10;
    }
  }
  if (*(int *)(frame.dashboard + 0x13b0) > 20 &&
      *(int *)(frame.dashboard + 0x144c) > 20 &&
      *(int *)(frame.dashboard + 0x14e8) > 20) {
    frame.reactor_balance += 35;
    if (frame.reactor_balance < 100)
      frame.adjusted_balance = frame.reactor_balance;
    else
      frame.adjusted_balance = 100;
    frame.reactor_balance = frame.adjusted_balance;
    frame.power += 35;
    if (frame.power < 100)
      frame.adjusted_power = frame.power;
    else
      frame.adjusted_power = 100;
    frame.power = frame.adjusted_power;
  }
  frame.display_band = frame.reactor_balance / 10;
  if (((update_display) && (frame.display_band < 0xb)) && (frame.display_band >= 0)) {
    display_status_bands[frame.display_band](frame.dashboard);
  }
  if ((update_display) && (frame.power < 10)) {
    ai_76827(frame.dashboard,&g_ai_dash_text);
    ai_76705(frame.dashboard,&g_ai_dash_bar_a,0x3dcccccd);
    ai_76705(frame.dashboard,&g_ai_dash_bar_b,0x3d4ccccd);
    if (frame.power == 0) {
      ai_76705(frame.dashboard,&g_ai_dash_bar_c,0x3d4ccccd);
    }
  }
  if (frame.shield < 10) {
    if (update_display) {
      ai_76794(frame.dashboard,&g_ai_dash_meter_a,0x3f800000);
    }
    if ((frame.power < 5) && (*(int *)(frame.reactor_status + 0x30) < 5)) {
      if (frame.ship != 0) {
        if (*(int *)(frame.ship + 0x7d4) != 0 &&
            *(int *)(frame.ship + 0x7d4) < (int)g_game_clock) {
          fx_ship_destroyed(frame.ship);
        }
        else {
          *(int *)(frame.ship + 0x7d4) = g_game_clock + 0x16bc;
        }
      }
      else {
        g_space_mode = 0x1fe;
        g_reactor_warning_active = 1;
      }
    }
  }
  if ((update_display) && (frame.weapon < 10)) {
    ai_76794(frame.dashboard,&g_ai_dash_meter_b,0x3f800000);
  }
  frame.reactor_balance += frame.shield * 2;
  frame.reactor_balance += frame.power * 2;
  frame.reactor_balance += frame.weapon;
  frame.reactor_balance += frame.propulsion * 2;
  frame.reactor_balance >>= 3;
  if (frame.reactor_balance > 0)
    frame.score_floor = frame.reactor_balance;
  else
    frame.score_floor = 0;
  frame.reactor_balance = frame.score_floor;
  if (frame.reactor_balance < 100)
    frame.score_ceiling = frame.reactor_balance;
  else
    frame.score_ceiling = 100;
  frame.reactor_balance = frame.score_ceiling;
  // The indicators carry their full-scale value and the current display value.
  frame.first_indicator = frame.dashboard + 0x14b8;
  frame.second_indicator = frame.dashboard + 0x141c;
  if (update_display && frame.reactor_balance < 20) {
    if (frame.reactor_balance < 15) {
      ai_76827(frame.dashboard,&g_ai_dash_text);
    }
    else if (!frame.first_indicator || !frame.second_indicator) {
      ai_76827(frame.dashboard,&g_ai_dash_text);
    }
    if (!frame.first_indicator || !frame.second_indicator) {
      ai_76705(frame.dashboard,&g_ai_dash_bar_a,0x3e800000);
    }
    *(int *)(frame.first_indicator + 0x98) = *(int *)(frame.first_indicator + 0x38);
    *(int *)(frame.second_indicator + 0x98) = *(int *)(frame.second_indicator + 0x38);
  }
  else {
    *(int *)(frame.first_indicator + 0x98) =
         (int)(*(int *)(frame.subsystem_status + 0x30) / readiness_display_scale *
               *(int *)(frame.first_indicator + 0x38));
    *(int *)(frame.second_indicator + 0x98) =
         (int)(*(int *)(frame.subsystem_status + 0x14) / readiness_display_scale *
               *(int *)(frame.second_indicator + 0x38));
  }
  if (update_display && *(int *)(frame.subsystem_status + 0x30) < 15) {
    *(int *)(frame.first_indicator + 0x98) =
         (int)(*(int *)(frame.first_indicator + 0x38) * first_indicator_minimum);
  }
  if (update_display && *(int *)(frame.subsystem_status + 0x14) < 15) {
    *(int *)(frame.second_indicator + 0x98) =
         (int)(*(int *)(frame.second_indicator + 0x38) * second_indicator_minimum);
  }
  mono_print("enterprise hps: %d\n",frame.reactor_balance);
  return frame.reactor_balance;
}

/** @brief (not yet identified)
 *  @relates SHIPUNIT
 *  @note Mac TrekGame.ppc: 0x11e6d0.
 *  @note DOS VA 0x76240, 114 bytes. */
void ai_76240(SHIPUNIT *self)

{
  uint local_18;
  int local_14;
  
  local_14 = self->field32_0x20;
  for (local_18 = 0; local_18 < self->field33_0x24; local_18++) {
    *(undefined4 *)(local_18 * 0x9c + local_14 + 0x98) =
         *(undefined4 *)(local_18 * 0x9c + local_14 + 0x30);
    *(undefined4 *)(local_18 * 0x9c + local_14 + 0x90) =
         *(undefined4 *)(local_18 * 0x9c + local_14 + 0x30);
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x762b2, 86 bytes. */
void ai_762b2(undefined4 param_1)

{
  ai_76705(param_1,&g_ai_dash_bar_a,0x3f800000);
  ai_76705(param_1,&g_ai_dash_bar_b,0x3f800000);
  ai_76705(param_1,&g_ai_dash_bar_c,0x3f800000);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x76308, 86 bytes. */
void ai_76308(undefined4 param_1)

{
  ai_76705(param_1,&g_ai_dash_bar_a,0x3f800000);
  ai_76705(param_1,&g_ai_dash_bar_b,0x3f4ccccd);
  ai_76705(param_1,&g_ai_dash_bar_c,0x3f19999a);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x7635e, 63 bytes. */
void ai_7635e(undefined4 param_1)

{
  ai_76705(param_1,&g_ai_dash_bar_a,0x3f4ccccd);
  ai_76705(param_1,&g_ai_dash_bar_b,0x3f4ccccd);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x7639d, 63 bytes. */
void ai_7639d(undefined4 param_1)

{
  ai_76794(param_1,&g_ai_dash_meter_a,0x3f800000);
  ai_76794(param_1,&g_ai_dash_meter_b,0x3f800000);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x763dc, 109 bytes. */
void ai_763dc(undefined4 param_1)

{
  ai_76794(param_1,&g_ai_dash_meter_a,0x3f800000);
  ai_76794(param_1,&g_ai_dash_meter_c,0x3f800000);
  ai_76794(param_1,&g_ai_dash_meter_b,0x3f800000);
  ai_76794(param_1,&g_ai_dash_meter_d,0x3f800000);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x76449, 132 bytes. */
void ai_76449(undefined4 param_1)

{
  ai_76794(param_1,&g_ai_dash_meter_a,0x3f800000);
  ai_76794(param_1,&g_ai_dash_meter_c,0x3f800000);
  ai_76794(param_1,&g_ai_dash_meter_e,0x3f800000);
  ai_76794(param_1,&g_ai_dash_meter_b,0x3f800000);
  ai_76794(param_1,&g_ai_dash_meter_d,0x3f800000);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x764cd, 132 bytes. */
void ai_764cd(undefined4 param_1)

{
  ai_76794(param_1,&g_ai_dash_meter_a,0x3f4ccccd);
  ai_76794(param_1,&g_ai_dash_meter_c,0x3f333333);
  ai_76794(param_1,&g_ai_dash_meter_e,0x3f19999a);
  ai_76794(param_1,&g_ai_dash_meter_b,0x3f800000);
  ai_76794(param_1,&g_ai_dash_meter_d,0x3f19999a);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x76551, 155 bytes. */
void ai_76551(undefined4 param_1)

{
  ai_76794(param_1,&g_ai_dash_meter_a,0x3f800000);
  ai_76794(param_1,&g_ai_dash_meter_c,0x3f4ccccd);
  ai_76794(param_1,&g_ai_dash_meter_e,0x3f19999a);
  ai_76794(param_1,&g_ai_dash_meter_b,0x3f800000);
  ai_76794(param_1,&g_ai_dash_meter_d,0x3f333333);
  ai_76794(param_1,&g_ai_dash_bar_a,0x3f800000);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x765ec, 201 bytes. */
void ai_765ec(undefined4 param_1)

{
  ai_76794(param_1,&g_ai_dash_meter_a,0x3f800000);
  ai_76794(param_1,&g_ai_dash_meter_c,0x3f666666);
  ai_76794(param_1,&g_ai_dash_meter_e,0x3f4ccccd);
  ai_76794(param_1,&g_ai_dash_meter_b,0x3f800000);
  ai_76794(param_1,&g_ai_dash_meter_d,0x3f666666);
  ai_76794(param_1,&g_ai_dash_meter_f,0x3f4ccccd);
  ai_76794(param_1,&g_ai_dash_bar_a,0x3f800000);
  ai_76794(param_1,&g_ai_dash_bar_b,0x3f666666);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x766b5, 40 bytes. */
void ai_766b5(undefined4 param_1)

{
  ai_76794(param_1,&g_ai_dash_text,0x3f800000);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x766dd, 40 bytes. */
void ai_766dd(undefined4 param_1)

{
  ai_76794(param_1,&g_ai_dash_text,0x3f800000);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x76705, 143 bytes. */
void ai_76705(int base, int list, float f)
{
  int v;
  int u;
  int idx;
  int i;
  i = 0;
  while (1) {
    idx = *(int *)(i++ * 4 + list);
    if (idx == 0x23)
      break;
    u = base + idx * 0x9c;
    *(int *)(u + 0x98) -= (int)(*(int *)(u + 0x98) * f);
    if (*(int *)(u + 0x98) > 0)
      v = *(int *)(u + 0x98);
    else
      v = 0;
    *(int *)(u + 0x98) = v;
  }
}

/** @brief (not yet identified)
 *  @note DOS VA 0x76794, 147 bytes. */
void ai_76794(int base, int list, float f)
{
  int v;
  int u;
  int idx;
  int i;
  i = 0;
  while (1) {
    idx = *(int *)(i++ * 4 + list);
    if (idx == 0x23)
      break;
    u = base + idx * 0x9c;
    *(int *)(u + 0x98) = (int)(*(int *)(u + 0x38) * f);
    if (*(int *)(u + 0x98) > *(int *)(u + 0x90))
      v = *(int *)(u + 0x98);
    else
      v = *(int *)(u + 0x90);
    *(int *)(u + 0x98) = v;
  }
}

/** @brief (not yet identified)
 *  @note DOS VA 0x76827, 144 bytes. */
void ai_76827(int base, int list)
{
  int v;
  int u;
  int idx;
  int i;
  i = 0;
  while (1) {
    idx = *(int *)(i++ * 4 + list);
    if (idx == 0x23)
      break;
    u = base + idx * 0x9c;
    *(int *)(u + 0x98) = (int)(double)*(int *)(u + 0x30);
    if (*(int *)(u + 0x98) > *(int *)(u + 0x90))
      v = *(int *)(u + 0x98);
    else
      v = *(int *)(u + 0x90);
    *(int *)(u + 0x98) = v;
  }
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x11ed28.
 *  @note DOS VA 0x768b7, 183 bytes. */
undefined4 ai_768b7(int param_1)

{
  int local_24;
  undefined4 local_20;
  int local_14;
  int local_18;
  int local_1c;

  if (*(int *)(param_1 + 0x15) >> 0x18 == 2) {
    local_1c = *(int *)(param_1 + 0x44);
    local_18 = *(int *)(*(int *)(param_1 + 0x548) + 0x44);
  }
  else {
    local_1c = *(int *)(*(int *)&g_Combat_211380->field_0xc + 0x44);
    local_18 = *(int *)(param_1 + 0x44);
  }
  local_1c = local_1c - local_18;
  if (local_1c > 0) {
    local_24 = local_1c;
  }
  else {
    local_24 = -local_1c;
  }
  if (local_24 < 0x1d) {
    local_20 = 5;
  }
  else if (local_1c > 0) {
    if (local_1c > 0x31) {
      local_20 = 10;
    }
    else {
      local_20 = 7;
    }
  }
  else if (local_1c < -0x31) {
    local_20 = 9;
  }
  else {
    local_20 = 6;
  }
  return local_20;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x7696e, 63 bytes. */
void ai_7696e(Object *param_1)

{
  if (param_1 != (Object * )0x0) {
    if (param_1->useEntries != (void * )0x0) {
      object_perform_action(param_1,0,0,0xffffffff,0xffffffff,0xffffffff);
    }
  }
  ai_76ca6();
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x769ad, 317 bytes. */
undefined4 ai_769ad(int param_1,int param_2)

{
  int iVar1;
  uint uVar2;

  undefined1 local_4c [4];
  undefined4 local_48;
  undefined4 local_44;
  undefined4 local_40;
  undefined4 local_3c;
  undefined4 local_38;
  int *local_34;
  int local_30;
  int local_2c;
  uint local_28;
  int *local_24;
  uint local_20;
  int local_1c;
  undefined1 local_18;
  undefined1 local_14;

  local_14 = 0;
  local_20 = 0;
  local_1c = 0;
  local_2c = *(int *)(param_1 + 0xcc);
  iVar1 = *(int *)(param_1 + 0x564);
  local_30 = iVar1 + 0xc0;
  local_28 = 1 << ((short)param_2 & 0x1f);
  if (((*(uint * )(iVar1 + 200)) & local_28) != 0) {
    local_18 = 0;
  }
  else {
    *(uint *)(iVar1 + 200) |= local_28;
    for (local_24 = *(int **)(local_2c + 0xd8); local_24 != (int *)0x0;
        local_24 = (int *)local_24[2]) {
      if ((*local_24 != 0)) {
        local_1c = local_1c + 1;
        if ((local_1c == param_2)) {
          local_4c[0] = 6;
          local_48 = *(undefined4 *)(param_1 + 0xcc);
          local_44 = 0xffffffff;
          local_40 = 0;
          local_3c = 0xffffffff;
          local_38 = 0xffffffff;
          local_34 = (int *)*local_24;
          if (*local_34 != 0) {
            local_20 = local_20 | result_check_condition(local_4c,*local_34);
            if ((local_20 & 0xffff5fff) == 0) {
              screen_run_entry_results(local_4c,local_34[1]);
            }
          }
          else {
            screen_run_entry_results(local_4c,local_34[1]);
          }
          local_14 = ai_76ca6();
        }
      }
    }
    uVar2 = 0;
    local_18 = local_14;
  }
  return (int)(local_18);
}

/** @brief (not yet identified)
 *  @note DOS VA 0x76aea, 171 bytes. */
void ai_76aea(int param_1)

{
  int local_20;
  int local_1c;
  uint local_18;
  undefined4 local_14;
  
  local_20 = *(int *)(param_1 + 0x564);
  local_1c = *(int *)(local_20 + 0x20);
  for (local_18 = 0; local_18 < *(uint *)(local_20 + 0x24); local_18++) {
    local_14 = *(undefined4 *)(local_18 * 0x9c + local_1c + 0x38);
    *(undefined4 *)(local_18 * 0x9c + local_1c + 0x34) = local_14;
    *(undefined4 *)(local_18 * 0x9c + local_1c + 0x30) = local_14;
    *(undefined4 *)(local_18 * 0x9c + local_1c + 0x98) = local_14;
    *(undefined4 *)(local_18 * 0x9c + local_1c + 0x90) = local_14;
    *(undefined4 *)(local_18 * 0x9c + local_1c + 0x60) = 0;
  }
  return;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x11f000.
 *  @note DOS VA 0x76b95, 211 bytes. */
void ai_76b95(int param_1)

{
  undefined1 local_28 [4];
  undefined4 local_24;
  undefined4 local_20;
  undefined4 local_1c;
  undefined4 local_18;
  undefined4 local_14;

  if ((((param_1 != 0) && (*(int *)(param_1 + 0xcc) != 0)) && (*(int *)(*(int *)(param_1 + 0xcc) + 0x44) != 0)) && (*(int *)(param_1 + 0x564) != 0)) {
    local_28[0] = 6;
    local_24 = *(undefined4 *)(param_1 + 0xcc);
    local_20 = 0xffffffff;
    local_1c = 0;
    local_18 = 0xffffffff;
    local_14 = 0xffffffff;
    if (*(int * )(param_1 + 0x24) == 0) {
      if (0 < *(int * )(param_1 + 0x44)) {
        if ((*(int * )(param_1 + 0x44) < *(int * )(param_1 + 0x40) && (*(signed char * )(*(int * )(*(int * )(param_1 + 0xcc) + 0x44) + 10) == (signed char)'\0'))) {
          ai_7703a(local_28);
        }
      }
    }
    ai_770b2(param_1,ai_768b7(param_1));
    ai_76ca6();
  }
  return;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x11f104.
 *  @note DOS VA 0x76c68, 62 bytes. */
void ai_76c68(void)

{
  (*(undefined2 *)((char *)&g_hail_info + 0)) = 0xffff;
  g_hail_state = 0xff;
  g_hail_target_id = 0xffffffff;
  (*(undefined2 *)((char *)&g_hail_info + 2)) = 0xffff;
  g_viewscr_trigger_arg = 0xffffffff;
  return;
}

undefined1 ai_76ca6(void)

{
  int local_1c;
  undefined1 local_14;

  local_14 = 0;
  if (g_vmstate->screen == 0xfe) {
    if ((g_vmstate->world == 0 || (g_vmstate->world == 0x5f))) {
      g_flight_flag_d = 0;
      anim_7865d();
      g_flight_flag_d = 1;
      g_space_mode = g_vmstate->f_28 << 8 | 0xfe;
      g_reactor_warning_active = 1;
    }
  }
  if (g_hail_state != -1) {
    switch (g_hail_state) {
      case '\a':
        if ((*(unsigned *)(*(int *)&g_Combat_211380->field_0xc + 0x28) & 0x80) != 0) {
          return 0;
        }
        do {
          bridge_viewscreen_session(1,g_hail_target_id);
          if (g_vmstate->screen == 0xfe) {
            if ((((g_vmstate->world == 0) ? 1 : 0) || (g_vmstate->world == 0x5f))) {
              g_flight_flag_d = 0;
              anim_7865d();
              g_space_mode = g_vmstate->f_28 << 8 | 0xfe;
              g_flight_flag_d = 1;
              g_reactor_warning_active = 1;
            }
          }
        } while ((g_hail_state == '\a') && (g_reactor_warning_active == 0));
        ai_77265();
        local_14 = 1;
        if (g_hail_state != '\r') {
          return 1;
        }
      case '\r':
        g_flight_flag_d = 0;
        anim_7865d();
        (*(undefined1 *)((char *)&g_hail_info + 0)) = 0xff;
        (*(undefined1 *)((char *)&g_hail_info + 1)) = 0xff;
        g_hail_state = -1;
        (*(undefined2 *)((char *)&g_hail_info + 2)) = 0xffff;
        g_hail_target_id = 0xffffffff;
        g_reactor_warning_active = 1;
        g_space_mode = 0;
        sounds_fade(2,2);
        cpputils_clear_screen(0);
        g_flight_flag_d = 1;
        break;
      case '\b':
        sound_cue_play(0x5a,1);
        break;
      default:
        ai_76c68();
        break;
      case '\n':
        ai_76c68();
        break;
      case '\v':
        g_flight_flag_d = 0;
        anim_7865d();
        g_flight_flag_d = 1;
        g_viewscr_trigger_arg = CONCAT13((*(undefined1 *)((char *)&g_hail_info + 1)), CONCAT12((undefined1)g_hail_info,(short)(g_hail_target_id >> 0x10))) >> 0x10;
        ai_76c68();
        break;
      case '\f':
        g_flight_flag_d = 0;
        anim_7865d();
        g_flight_flag_d = 1;
        ai_76c68();
        break;
      case '\x0e':
        break;
      case '\x0f':
        g_flight_flag_d = 0;
        anim_785e7();
        g_flight_flag_d = 1;
        g_ai_active = 1;
        ai_76c68();
        break;
      case '\x10':
        g_flight_flag_d = 0;
        anim_7865d();
        g_flight_flag_d = 1;
        ai_76c68();
        for (local_1c = 0; local_1c < *(uint *)g_Combat_211380; local_1c++) {
          if (*(int *)(*(int *)(&g_Combat_211380->field_0x10 + local_1c * 4) + 0x7c4) == 0) {
            *(uint *)(*(int *)(&g_Combat_211380->field_0x10 + local_1c * 4) + 0x7c4) =
               g_game_clock + (3 - local_1c) * 0x5af;
          }
        }
    }
  }
  return local_14;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x76fb9, 129 bytes. */
void ai_76fb9(int param_1)

{
  byte *pbVar1;

  if (0 != *(int * )(*(int * )(param_1 + 4) + 0x44)) {
    if (*(int * )(*(int * )(*(int * )(param_1 + 4) + 0x44) + 0x18) != 0 && (0x40 & *(unsigned * )(*(int * )(param_1 + 4) + 5)) == 0) {
      screen_run_entry_list(param_1,*(undefined4 *)(*(int *)(*(int *)(param_1 + 4) + 0x44) + 0x18));
      pbVar1 = (byte *)(*(int *)(param_1 + 4) + 5);
      *pbVar1 = *pbVar1 | 0x40;
      pbVar1 = (byte * )(*(int * )(4 + param_1) + 4);
      *pbVar1 = 0xdf & *pbVar1;
      ai_76ca6();
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x11f548.
 *  @note DOS VA 0x7703a, 120 bytes. */
void ai_7703a(int param_1)

{
  byte *pbVar1;
  
  if ((*(int *)(*(int *)(*(int *)(param_1 + 4) + 0x44) + 0x10) != 0) && ((*(unsigned *)(*(int *)(param_1 + 4) + 4) & 0x80) == 0)) {
    screen_run_entry_list(param_1,*(undefined4 *)(*(int *)(*(int *)(param_1 + 4) + 0x44) + 0x10));
    pbVar1 = (byte *)(*(int *)(param_1 + 4) + 4);
    *pbVar1 = *pbVar1 | 0x80;
    *(undefined1 *)(*(int *)(*(int *)(param_1 + 4) + 0x44) + 10) = 1;
    ai_76ca6();
  }
  return;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x11f5e8.
 *  @note DOS VA 0x770b2, 244 bytes. */
void ai_770b2(int param_1,int param_2)

{
  undefined1 local_38 [4];
  undefined4 local_34;
  undefined4 local_30;
  undefined4 local_2c;
  undefined4 local_28;
  undefined4 local_24;
  int *local_20;
  int local_1c;
  uint local_18;
  uint local_14;

  local_18 = 0;
  if (*(int *)(param_2 * 4 + param_1 + 0xd0) != 0) {
    local_1c = (*(int *)(param_1 + 0x564)) + 0xc0;
    local_14 = 1 << (param_2 & 0x1f);
    if ((*(uint * )((*(int * )(param_1 + 0x564)) + 200) & local_14) == 0) {
      *(uint *)((*(int *)(param_1 + 0x564)) + 200) |= local_14;
      local_38[0] = 2;
      local_34 = *(undefined4 *)(param_1 + 0xcc);
      local_30 = 0xffffffff;
      local_2c = 0;
      local_28 = 0xffffffff;
      local_24 = 0xffffffff;
      local_20 = *(int **)(param_2 * 4 + param_1 + 0xd0);
      if (*local_20 != 0) {
        local_18 = local_18 | result_check_condition(local_38,*local_20);
        if ((local_18 & 0xffff5fff) == 0) {
          screen_run_entry_results(local_38,local_20[1]);
        }
      }
      else {
        screen_run_entry_results(local_38,local_20[1]);
      }
      ai_76ca6();
    }
  }
  return;
}

#define DAT_001896a0 (*(int **)&DAT_001896a0)
/** @brief (inferred [inf]) contains the string "Unknown room id.\\n"
 *  @note DOS VA 0x771a6, 191 bytes. */
void ai_unknown_room_id(uint param_1,char param_2)
{
  switch (param_1) {
  case 9:
    if (DAT_001896a0 != 0) {
      *((char *)DAT_001896a0 + 0xac) = param_2;
      if (*(char *)DAT_001896a0 == (char)0)
        mech_autopower_button(*(int *)((char *)DAT_001896a0 + 200));
    }
    break;
  case 7:
    if (g_space_env_ptr != 0) {
      *(char *)(g_space_env_ptr + 0x75) = param_2;
      mech_space_toggle_button(*(int *)(g_space_env_ptr + 0x90));
    }
    break;
  default:
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n","Unknown room id.\n","..\\engineer\\ai.cpp",0x575);
    break;
  }
}
#undef DAT_001896a0

void ai_77265(void)

{
  sounds_set_master_volume(0x7fff);
  cpputils_clear_screen(0);
  if (g_ui_mode == 9) {
    cpputils_show_picture("eng00a.pic",0x21);
  }
  else if (g_ui_mode == 7) {
    cpputils_show_picture("spc00a.pic",0x21);
    cpputils_fill_rect(g_menu_rect_x0,g_menu_rect_y0,g_menu_rect_x1 + -1,g_menu_rect_y1 + -1,0);
    awayteam_update_span_bounds(g_menu_rect_x0,g_menu_rect_y0,g_menu_rect_x1 + -1,g_menu_rect_y1 + -1);
  }
  awayteam_update_span_bounds(0,0,0x27f,0x1df);
  g_flight_flag_c = 1;
  return;
}

/** Ship record fields read by the combat tactics update. */
struct CombatAiShip {
  char reserved_000[0x18];
  signed char control_type;
  char reserved_019[0xb];
  int inactive;
  unsigned int status;
  char reserved_02c[0x18];
  int strength;
  char reserved_048[0xe4];
  float position[3];
  char reserved_138[0x18];
  int orientation[3];
  char reserved_15c[0x34];
  float desired_speed;
  char reserved_194[0x24];
  float pursuit_position[3];
  unsigned char pursuit_position_valid;
  char reserved_1c5[0x383];
  int target;
  char reserved_54c[4];
  unsigned int tactics_buffer;
  unsigned char tactics_enabled;
  char reserved_555[0x253];
  int retreat_tick;
  char reserved_7ac[8];
  int assessment_tick;
  int advice_tick;
  int tactics_resume_tick;
  char reserved_7c0[0xc];
  int tactics_tick;
  int combat_update_tick;
};

/** Temporary geometry and control state used while updating a ship's combat target. */
struct CombatAiTickFrame {
  int target_escape_flag;
  int ship_escape_flag;
  undefined4 *spread_label;
  int minimum_spread;
  int maximum_spread;
  int spread_control;
  unsigned int spread_control_index;
  int spread_limit;
  int bank;
  int pitch;
  int yaw_or_spread;  /**< DOS reuses the yaw slot for the spread setting. */
  float transformed_lateral[3]; /**< Target direction in the aiming plane. */
  float transformed_delta[3];
  float rotation[12];
  float lateral[3];
  float delta[3];
  float *position;
  char aim_aligned;
  char reserved_27[3];
  int reserved_24;
  int target_leaving;
  int candidate_leaving;
  int candidate;
  int target;
  float distance;
  unsigned int ship_index;
  char target_unavailable;
  char reserved_07[3];
  char player_ship;
  char reserved_03[3];
};

extern const float combat_advice_range;  /* DOS 0xf8f20 */
extern const float combat_ai_release_range;  /* DOS 0xf8f35 */
extern const float combat_ai_engage_range;  /* DOS 0xf8f39 */
extern const float combat_retreat_range;  /* DOS 0xf8f3d */
extern const float combat_pursuit_range;  /* DOS 0xf8f8b */
extern const float combat_maneuver_range;  /* DOS 0xf8f8f */

int runtime_b80bc(float y, float x);
float runtime_b81ec(float *position, float *target);
float runtime_b8228(float *vector);
void ai_77ee9(int ship_address, int distance);
undefined1 texture_8ac6f(int ship_address);

/** Reassess combat targets, aim, advise the player, and schedule tactics updates.
 *  @note DOS VA 0x77324, 2955 bytes. */
void ai_update_combat_tactics(int ship_address)
{
  CombatAiTickFrame frame;
  frame.player_ship = '\x01';
  frame.target_unavailable = '\0';
  if (((CombatAiShip *)ship_address)->control_type != 6) {
    if (((((CombatAiShip *)ship_address)->target == 0) || (((CombatAiShip *)((CombatAiShip *)ship_address)->target)->inactive != 0)) || (g_space_target_id == 0x43)) {
      if (((((CombatAiShip *)ship_address)->tactics_enabled) && (((CombatAiShip *)ship_address)->tactics_buffer != 0)) && (((CombatAiShip *)ship_address)->tactics_tick < (int)g_game_clock)) {
        tactics_run(((CombatAiShip *)ship_address)->tactics_buffer);
        ((CombatAiShip *)ship_address)->tactics_tick = g_game_clock + 0x12;
      }
    }
    else if (((CombatAiShip *)ship_address)->combat_update_tick <= (int)g_game_clock) {
      if (((CombatAiShip *)ship_address)->control_type != 2) {
        frame.player_ship = '\0';
      }
      else {
        for (frame.ship_index = 0; frame.ship_index < *(uint *)g_Combat_211380; frame.ship_index++) {
          frame.candidate = ((int *)&g_Combat_211380->field_0x10)[frame.ship_index];
          if (frame.candidate != ((CombatAiShip *)ship_address)->target && frame.candidate != ship_address) {
            if (((CombatAiShip *)frame.candidate)->status & 0x08000000) {
              frame.candidate_leaving = 1;
            }
            else {
              frame.candidate_leaving = 0;
            }
            if (!frame.candidate_leaving && !texture_8ac6f(frame.candidate) &&
                ((CombatAiShip *)frame.candidate)->strength - ((CombatAiShip *)((CombatAiShip *)ship_address)->target)->strength > 0x28) {
              ((CombatAiShip *)ship_address)->target = frame.candidate;
              break;
            }
          }
        }
        if (((CombatAiShip *)ship_address)->target == 0) {
          anim_select_target(ship_address);
        }
        if (((CombatAiShip *)ship_address)->target != 0) {
          camera_91368(((CombatAiShip *)ship_address)->target);
        }
      }
      frame.target = ((CombatAiShip *)ship_address)->target;
      if (frame.player_ship) {
        if (((CombatAiShip *)frame.target)->status & 0x08000000) {
          frame.target_leaving = 1;
        }
        else {
          frame.target_leaving = 0;
        }
        if (frame.target_leaving) {
          frame.target_unavailable = '\x01';
              }
      }
      /* Compute the target range before handling aim and advice. */
      frame.distance = runtime_b81ec(((CombatAiShip *)ship_address)->position,((CombatAiShip *)frame.target)->position);
      if ((((CombatAiShip *)ship_address)->advice_tick < (int)g_game_clock) && !frame.target_unavailable) {
        ((CombatAiShip *)ship_address)->advice_tick = g_game_clock + 0x5af;
        if (frame.distance < combat_advice_range) {
          if (!frame.player_ship) {
            if (g_difficulty == 0) {
              if (util_random_below(3) == 1) {
                weapons_engaging_auto_defenses(ship_address);
              }
            }
            else {
              weapons_engaging_auto_defenses(ship_address);
            }
          }
          else {
            weapons_engaging_auto_defenses(ship_address);
          }
        }
        frame.position = ((CombatAiShip *)ship_address)->position;
        frame.delta[0] = ((CombatAiShip *)frame.target)->position[0] - *frame.position;
        frame.delta[1] = frame.position[2] - ((CombatAiShip *)frame.target)->position[2];
        frame.delta[2] = ((CombatAiShip *)frame.target)->position[1] - frame.position[1];
        frame.lateral[0] = frame.delta[2];
        frame.lateral[1] = 0.0;
        frame.lateral[2] = -frame.delta[0];
        runtime_b83b8(((int *)frame.position)[9],((int *)frame.position)[10], ((int *)frame.position)[11],frame.rotation);
        runtime_b84b8(&frame.transformed_delta[0],&frame.delta[0],frame.rotation);
        runtime_b84b8(frame.transformed_lateral,&frame.lateral[0],frame.rotation);
        frame.delta[0] = frame.transformed_delta[0];
        frame.delta[2] = frame.transformed_delta[2];
        frame.delta[1] = 0.0;
        frame.yaw_or_spread = runtime_b80bc(frame.transformed_delta[0],frame.transformed_delta[2]);
        frame.pitch = runtime_b80bc(-frame.transformed_delta[1],runtime_b8228(&frame.delta[0]));
        runtime_b83b8(frame.yaw_or_spread,frame.pitch,0,frame.rotation);
        runtime_b84b8(&frame.lateral[0],frame.transformed_lateral,frame.rotation);
        frame.bank = runtime_b80bc(frame.lateral[1],frame.lateral[0]);
        frame.aim_aligned = '\0';
        if (frame.yaw_or_spread > 0x1e00 && frame.yaw_or_spread < 0x2200) {
          if (frame.pitch < 0x200 || frame.pitch > 0x3e00) {
            frame.aim_aligned = 1;
          }
        }
        else if ((frame.yaw_or_spread > 0x3e00 || frame.yaw_or_spread < 0x200) &&
                 (frame.pitch < 0x200 || frame.pitch > 0x3e00)) {
          frame.aim_aligned = 1;
        }
        if (frame.aim_aligned) {
          frame.yaw_or_spread = (frame.yaw_or_spread + frame.pitch) >> 1;
          if (0x2000 < frame.yaw_or_spread) {
            frame.yaw_or_spread = 0x4000 - frame.yaw_or_spread;
          }
          if (frame.yaw_or_spread < 0x800) {
            frame.spread_limit = frame.yaw_or_spread;
          }
          else {
            frame.spread_limit = 0x800;
          }
          frame.yaw_or_spread = frame.spread_limit;
          if (!frame.player_ship) {
            if (g_difficulty == 0) {
              if (util_random_below(3) == 1) {
                weapons_target_cloaked_no(ship_address,1,frame.yaw_or_spread);
              }
            }
            else {
              weapons_target_cloaked_no(ship_address,1,frame.yaw_or_spread);
            }
          }
          else {
            weapons_target_cloaked_no(ship_address,1,frame.yaw_or_spread);
          }
          if (frame.player_ship) {
            frame.yaw_or_spread /= 0xe6;
            if (frame.yaw_or_spread != 0) {
              frame.yaw_or_spread++;
            }
            for (frame.spread_control_index = 0x21; frame.spread_control_index <= 0x2a; frame.spread_control_index++) {
              frame.spread_control = *(int *)(*(int *)(g_space_env_ptr + 0x28) + frame.spread_control_index * 0x54 + 0x20);
              if (*(signed char *)(frame.spread_control + 1) != (signed char)'\0') {
                *(undefined1 *)(frame.spread_control + 1) = 0;
                if (g_space_init_mode == 1) {
                  panel_button_draw(frame.spread_control);
                }
                break;
              }
            }
            if (frame.yaw_or_spread < 9) {
              frame.maximum_spread = frame.yaw_or_spread;
            }
            else {
              frame.maximum_spread = 9;
            }
            frame.yaw_or_spread = frame.maximum_spread;
            if (frame.yaw_or_spread > 0) {
              frame.minimum_spread = frame.yaw_or_spread;
            }
            else {
              frame.minimum_spread = 0;
            }
            frame.yaw_or_spread = frame.minimum_spread;
            g_space_saved_block = frame.yaw_or_spread * 0xe6;
            frame.spread_control = *(int *)(*(int *)(g_space_env_ptr + 0x28) + (frame.yaw_or_spread + 0x21) * 0x54 + 0x20);
            *(undefined1 *)(frame.spread_control + 1) = 1;
            if (g_space_init_mode == 1) {
              panel_button_draw(frame.spread_control);
              frame.spread_label = *(undefined4 **)(*(int *)(g_space_env_ptr + 0x28) + 0x9f8);
              cpputils_fill_rect(*frame.spread_label,frame.spread_label[1],frame.spread_label[2],frame.spread_label[3],0);
              runtime_b0b03(frame.spread_label[4],"%-2d",frame.yaw_or_spread * 5);
              mono_print("spread: %d\n",frame.yaw_or_spread * 5);
              label_draw(frame.spread_label);
            }
          }
        }
      }
      if (((frame.distance > combat_ai_release_range) && (g_ai_active != 0))) {
        anim_7865d();
      }
      else {
        if (frame.distance < combat_ai_engage_range && !frame.target_unavailable) {
          if (g_ai_active == 0) {
            anim_785e7();
          }
        }
        else {
          ((CombatAiShip *)ship_address)->tactics_resume_tick = g_game_clock + 0x16bc;
          if ((!(texture_8ac6f(frame.target))) && !frame.target_unavailable) {
            ((CombatAiShip *)ship_address)->pursuit_position[0] = ((CombatAiShip *)frame.target)->position[0];
            ((CombatAiShip *)ship_address)->pursuit_position[1] = ((CombatAiShip *)frame.target)->position[1];
            ((CombatAiShip *)ship_address)->pursuit_position[2] = ((CombatAiShip *)frame.target)->position[2];
            ((CombatAiShip *)ship_address)->pursuit_position_valid = 1;
          }
          ((CombatAiShip *)ship_address)->desired_speed = 999.0f;
        }
      }
      if (((CombatAiShip *)ship_address)->assessment_tick < (int)g_game_clock) {
        ((CombatAiShip *)ship_address)->assessment_tick = g_game_clock + 0x5af;
        if (((((((CombatAiShip *)frame.target)->strength > ((CombatAiShip *)ship_address)->strength * 3) && (((CombatAiShip *)ship_address)->strength <= 0x28))) && (runtime_b81ec(((CombatAiShip *)ship_address)->position,((CombatAiShip *)frame.target)->position) < combat_retreat_range))) {
          if (((!!(frame.player_ship)) && !frame.target_unavailable)) {
            ai_77eaf(ship_address);
          }
          else {
            mono_print("Get me outa here.\n");
          }
          ((CombatAiShip *)ship_address)->tactics_resume_tick = g_game_clock + 0x2223;
        }
        else {
          if (((CombatAiShip *)frame.target)->retreat_tick != 0) {
            ((CombatAiShip *)ship_address)->tactics_resume_tick = g_game_clock + 0xb5e;
            if (!frame.target_unavailable && (0x5af < ((CombatAiShip *)frame.target)->retreat_tick - (int)g_game_clock)) {
              anim_7831d(ship_address);
              weapons_target_cloaked_no(ship_address,1,0x38e);
            }
            else if (frame.player_ship) {
              ai_77eaf(ship_address);
            }
            else {
              mono_print("Get me outa here.\n");
            }
          }
          else {
            if (((CombatAiShip *)ship_address)->status & 0x00100000) {
              frame.ship_escape_flag = 1;
            }
            else {
              frame.ship_escape_flag = 0;
            }
            if ((frame.ship_escape_flag && !frame.target_unavailable)) {
              mono_print("%s is gonna be nuked.\n",ship_address);
              anim_78137(ship_address);
              ((CombatAiShip *)ship_address)->tactics_resume_tick = g_game_clock + 0xb5e;
            }
            else {
              if (((CombatAiShip *)frame.target)->status & 0x00100000) {
                frame.target_escape_flag = 1;
              }
              else {
                frame.target_escape_flag = 0;
              }
              if ((frame.target_escape_flag && !frame.target_unavailable)) {
                mono_print("%s is lame.\n",frame.target);
                anim_7831d(ship_address);
                ((CombatAiShip *)ship_address)->tactics_resume_tick = g_game_clock + 0xb5e;
              }
              else {
                if (((CombatAiShip *)ship_address)->tactics_enabled) {
                  if (((CombatAiShip *)ship_address)->tactics_buffer && ((CombatAiShip *)ship_address)->tactics_resume_tick < (int)g_game_clock &&
                      ((CombatAiShip *)ship_address)->tactics_tick < (int)g_game_clock) {
                    ((CombatAiShip *)ship_address)->tactics_tick = g_game_clock + 0x12;
                    tactics_run(((CombatAiShip *)ship_address)->tactics_buffer);
                  }
                }
                else if (frame.player_ship && ((CombatAiShip *)ship_address)->tactics_buffer && g_menu_dirty) {
                  tactics_7d55e(((CombatAiShip *)*(int *)&g_Combat_211380->field_0xc)->tactics_buffer);
                }
                if (frame.distance > combat_pursuit_range) {
                  ((CombatAiShip *)ship_address)->tactics_resume_tick = g_game_clock + 0xb5e;
                  if ((!(texture_8ac6f(frame.target))) && !frame.target_unavailable) {
                    ((CombatAiShip *)ship_address)->pursuit_position[0] = ((CombatAiShip *)frame.target)->position[0];
                    ((CombatAiShip *)ship_address)->pursuit_position[1] = ((CombatAiShip *)frame.target)->position[1];
                    ((CombatAiShip *)ship_address)->pursuit_position[2] = ((CombatAiShip *)frame.target)->position[2];
                    ((CombatAiShip *)ship_address)->pursuit_position_valid = 1;
                  }
                  ((CombatAiShip *)ship_address)->desired_speed = 700.0f;
                }
                else {
                  if ((frame.distance > combat_maneuver_range) && !frame.target_unavailable) {
                    ((CombatAiShip *)ship_address)->desired_speed = 500.0f;
                    ai_77ee9(ship_address,(int)frame.distance);
                  }
                }
              }
            }
          }
        }
      }
      else if ((((((CombatAiShip *)ship_address)->tactics_enabled != (signed char)'\0') && (((CombatAiShip *)ship_address)->tactics_buffer != 0)) && (((CombatAiShip *)ship_address)->tactics_resume_tick < (int)g_game_clock)) && (((CombatAiShip *)ship_address)->tactics_tick < (int)g_game_clock)) {
        ((CombatAiShip *)ship_address)->tactics_tick = g_game_clock + 0x12;
        tactics_run(((CombatAiShip *)ship_address)->tactics_buffer);
      }
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x77eaf, 58 bytes. */
void ai_77eaf(int param_1)

{
  if ((*(int *)(param_1 + 0x548) != 0) && (*(int *)(*(int *)(param_1 + 0x548) + 0x24) == 0)) {
    flight_combined_reactor_output(param_1);
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x77ee9, 349 bytes. */
void ai_77ee9(int ship, int amount)
{
  float out[3];
  char mat[48];
  int n;
  float v[3];
  int t;
  int bits;
  int b;

  t = *(int *)(ship + 0x548);
  if (t != 0 && *(int *)(t + 0x24) == 0) {
    if (*(int *)(t + 0x28) & 0x80) {
      b = 1;
    }
    else {
      b = 0;
    }
    if (b == 0) {
      if (!texture_8ac6f(t)) {
        bits = anim_78046(*(int *)(t + 0x564));
        if (bits & 1) {
          v[0] = (float)amount;
        }
        else {
          n = -amount;
          v[0] = (float)n;
        }
        if (bits & 2) {
          v[1] = (float)amount;
        }
        else {
          n = -amount;
          v[1] = (float)n;
        }
        if (bits & 4) {
          v[2] = (float)amount;
        }
        else {
          n = -amount;
          v[2] = (float)n;
        }
        runtime_b82c0(*(int *)(t + 0x150), *(int *)(t + 0x154), *(int *)(t + 0x158), mat);
        runtime_b84b8(out, v, mat);
        *(float *)(ship + 0x1b8) = *(float *)(t + 0x12c) + out[0];
        *(float *)(ship + 0x1bc) = *(float *)(t + 0x130) + out[2];
        *(float *)(ship + 0x1c0) = *(float *)(t + 0x134) - out[1];
        *(char *)(ship + 0x1c4) = 1;
      }
    }
  }
}
