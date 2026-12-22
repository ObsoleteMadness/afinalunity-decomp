/** @file gl.cpp */

#define NOPROTO_gl_damage_reset
#define NOPROTO_mech_6d22c
#define NOPROTO_gl_71e73
#define NOPROTO_gl_71e84
#define NOPROTO_gl_71e95
#define NOPROTO_gl_palette_flush
#define NOPROTO_gl_71af9

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"

/** Engineering environment record (freed by mech_engineering_destroyed); +0xac is a toggled byte flag here. [asm] Was Ghidra DAT_001896a0 (DOS 0x1896a0). */
#define g_engineering_env (DAT_001896a0)

/** Mouse pointer X. [asm] Was Ghidra DAT_00158384 (DOS 0x158384). */
#define g_mouse_x (DAT_00158384)

/** Shadow VGA palette, 256 x 3 bytes (0x300). [asm] Was Ghidra DAT_0020f6e8 (DOS 0x20f6e8). */
#define g_palette (DAT_0020f6e8)

/** Green byte of palette colour 0 (g_palette + 1). [asm] Was Ghidra DAT_0020f6e9 (DOS 0x20f6e9). */
#define g_palette_c0_g (DAT_0020f6e9)

/** Blue byte of palette colour 0 (g_palette + 2). [asm] Was Ghidra DAT_0020f6ea (DOS 0x20f6ea). */
#define g_palette_c0_b (DAT_0020f6ea)

/** Flag set to 1 in flight_combined_reactor_output. [inf] Was Ghidra DAT_00210e04 (DOS 0x210e04). */
#define g_flight_flag_c (DAT_00210e04)

/** Set to 1 by reactor_warning while the warning is showing. [inf] Was Ghidra DAT_00210df8 (DOS 0x210df8). */
#define g_reactor_warning_active (DAT_00210df8)

/** Pointer to the next free byte of the palette-change queue (count byte at the head, cleared by gl_71968). [inf] Was Ghidra DAT_00210d38 (DOS 0x210d38). */
#define g_pal_queue_count (DAT_00210d38)

/** Pointer to the end of the palette-change queue buffer (g_pal_queue_buf + 1). [inf] Was Ghidra DAT_00210d3c (DOS 0x210d3c). */
#define g_pal_queue_end (DAT_00210d3c)

/** First data byte of the palette-change queue buffer. [inf] Was Ghidra DAT_00210b39 (DOS 0x210b39). */
#define g_pal_queue_buf_data (DAT_00210b39)

/** Table of 0x30-byte slot records cleared by gl_71968. [inf] Was Ghidra DAT_00161388 (DOS 0x161388). */
#define g_gl_slot_table (DAT_00161388)

/** Palette colour 1 onwards (g_palette + 3), queued by gl_71c37 (0xc bytes). [asm] Was Ghidra DAT_0020f6eb (DOS 0x20f6eb). */
#define g_palette_c1 (DAT_0020f6eb)

/** Cached copy of object field +0x60 used to skip redundant updates in gl_7205a. [inf] Was Ghidra DAT_00164bd0 (DOS 0x164bd0). */
#define g_gl_cached_param_a (DAT_00164bd0)

/** Cached copy of object field +0x38. [inf] Was Ghidra DAT_00164bd4 (DOS 0x164bd4). */
#define g_gl_cached_param_b (DAT_00164bd4)

/** Cached copy of object field +0x64. [inf] Was Ghidra DAT_00164bd8 (DOS 0x164bd8). */
#define g_gl_cached_param_c (DAT_00164bd8)

/** Game-clock deadline until which the ship power update is paused. [inf] Was Ghidra DAT_00210d48 (DOS 0x210d48). */
#define g_power_pause_deadline (DAT_00210d48)

/** Non-zero while the power screen is up (checked with ui mode 9). [inf] Was Ghidra DAT_00210ae4 (DOS 0x210ae4). */
#define g_power_screen_active (DAT_00210ae4)

/** Set to 1 once the first power update has run. [inf] Was Ghidra DAT_00210d44 (DOS 0x210d44). */
#define g_power_update_started (DAT_00210d44)
void gl_damage_reset(void);
void gl_71e73(void);
void gl_71e84(void);
void gl_71e95(void);


int runtime_b0b03(...);
void gl_palette_flush(void);
void gl_71af9(void);

extern const byte enterprise_unit_defaults[35 * 0x9c];  /**< DOS 0x162a28 */
extern const byte other_ship_unit_defaults[20 * 0x9c];  /**< DOS 0x163f7c */

/** Percent of units 8-11: their power (+0x30) against their maximum (+0x38).
 *  @note DOS VA 0x6fa2b [asm]. */
int ship_units08_11_percent(int ship)
{
  char *units;
  int power;
  int maximum;

  units = *(char **)(ship + 0x20);
  power = *(int *)(units + 0x510);
  maximum = *(int *)(units + 0x518);
  power += *(int *)(units + 0x5ac);
  maximum += *(int *)(units + 0x5b4);
  power += *(int *)(units + 0x648);
  maximum += *(int *)(units + 0x650);
  power += *(int *)(units + 0x6e4);
  maximum += *(int *)(units + 0x6ec);
  if (power == 0)
    return 0;
  return (float)power / maximum * 100.0;
}

/** Percent of units 15-16: their power (+0x30) against their maximum (+0x38).
 *  @note DOS VA 0x6facf [asm]. */
int ship_units15_16_percent(int ship)
{
  char *units;
  int power;
  int maximum;

  units = *(char **)(ship + 0x20);
  power = *(int *)(units + 0x954);
  maximum = *(int *)(units + 0x95c);
  power += *(int *)(units + 0x9f0);
  maximum += *(int *)(units + 0x9f8);
  if (power == 0)
    return 0;
  return (float)power / maximum * 100.0;
}

/** Percent of the shield units 0-7: their power (+0x30) against their maximum (+0x38); the player's ship when ship is 0.
 *  @note DOS VA 0x6fb43 [asm]. */
int ship_shield_percent(int ship)
{
  char *units;
  int power;
  int maximum;

  if (ship == 0)
    ship = DAT_001896a8;
  units = *(char **)(ship + 0x20);
  power = *(int *)(units + 0x30);
  maximum = *(int *)(units + 0x38);
  power += *(int *)(units + 0x3d8);
  maximum += *(int *)(units + 0x3e0);
  power += *(int *)(units + 0xcc);
  maximum += *(int *)(units + 0xd4);
  power += *(int *)(units + 0x474);
  maximum += *(int *)(units + 0x47c);
  power += *(int *)(units + 0x168);
  maximum += *(int *)(units + 0x170);
  power += *(int *)(units + 0x2a0);
  maximum += *(int *)(units + 0x2a8);
  power += *(int *)(units + 0x33c);
  maximum += *(int *)(units + 0x344);
  power += *(int *)(units + 0x204);
  maximum += *(int *)(units + 0x20c);
  if (power == 0)
    return 0;
  return (float)power / maximum * 100.0;
}

/** Percent of the power units 32-34: their power (+0x30) against their maximum (+0x38); the player's ship when ship is 0.
 *  @note DOS VA 0x6fc4f [asm]. */
int ship_power_percent(int ship)
{
  char *units;
  int power;
  int maximum;

  if (ship == 0)
    ship = DAT_001896a8;
  units = *(char **)(ship + 0x20);
  power = *(int *)(units + 0x13b0);
  maximum = *(int *)(units + 0x13b8);
  power += *(int *)(units + 0x144c);
  maximum += *(int *)(units + 0x1454);
  power += *(int *)(units + 0x14e8);
  maximum += *(int *)(units + 0x14f0);
  if (power == 0)
    return 0;
  return (float)power / maximum * 100.0;
}

/** Percent of the weapon units 13-18: their power (+0x30) against their maximum (+0x38); the player's ship when ship is 0.
 *  @note DOS VA 0x6fce9 [asm]. */
int ship_weapons_percent(int ship)
{
  char *units;
  int power;
  int maximum;

  if (ship == 0)
    ship = DAT_001896a8;
  units = *(char **)(ship + 0x20);
  power = *(int *)(units + 0x81c);
  maximum = *(int *)(units + 0x824);
  power += *(int *)(units + 0x8b8);
  maximum += *(int *)(units + 0x8c0);
  power += *(int *)(units + 0x954);
  maximum += *(int *)(units + 0x95c);
  power += *(int *)(units + 0x9f0);
  maximum += *(int *)(units + 0x9f8);
  power += *(int *)(units + 0xa8c);
  maximum += *(int *)(units + 0xa94);
  power += *(int *)(units + 0xb28);
  maximum += *(int *)(units + 0xb30);
  if (power == 0)
    return 0;
  return (float)power / maximum * 100.0;
}

/** Percent of the engine units 27-31: their power (+0x30) against their maximum (+0x38); the player's ship when ship is 0.
 *  @note DOS VA 0x6fdcb [asm]. */
int ship_engines_percent(int ship)
{
  char *units;
  int power;
  int maximum;

  if (ship == 0)
    ship = DAT_001896a8;
  units = *(char **)(ship + 0x20);
  power = *(int *)(units + 0x10a4);
  maximum = *(int *)(units + 0x10ac);
  power += *(int *)(units + 0x1140);
  maximum += *(int *)(units + 0x1148);
  power += *(int *)(units + 0x11dc);
  maximum += *(int *)(units + 0x11e4);
  power += *(int *)(units + 0x1278);
  maximum += *(int *)(units + 0x1280);
  power += *(int *)(units + 0x1314);
  maximum += *(int *)(units + 0x131c);
  if (power == 0)
    return 0;
  return (float)power / maximum * 100.0;
}

/** Percent of units 8-12: their power (+0x30) against their maximum (+0x38); the player's ship when ship is 0.
 *  @note DOS VA 0x6fe95 [asm]. */
int ship_units08_12_percent(int ship)
{
  char *units;
  int power;
  int maximum;

  if (ship == 0)
    ship = DAT_001896a8;
  units = *(char **)(ship + 0x20);
  power = *(int *)(units + 0x510);
  maximum = *(int *)(units + 0x518);
  power += *(int *)(units + 0x5ac);
  maximum += *(int *)(units + 0x5b4);
  power += *(int *)(units + 0x648);
  maximum += *(int *)(units + 0x650);
  power += *(int *)(units + 0x6e4);
  maximum += *(int *)(units + 0x6ec);
  power += *(int *)(units + 0x780);
  maximum += *(int *)(units + 0x788);
  if (power == 0)
    return 0;
  return (float)power / maximum * 100.0;
}

/** Percent of all the ship's units: total power (+0x30) against total maximum (+0x38); the player's ship when ship is 0.
 *  @note DOS VA 0x6ff5f [asm]; fx uses it to scale shield damage. */
int ship_total_power_percent(int ship)
{
  char *units;
  int power;
  int maximum;
  int i;

  power = 0;
  maximum = 0;
  if (ship == 0)
    ship = DAT_001896a8;
  units = *(char **)(ship + 0x20);
  for (i = 0; i < *(int *)(ship + 0x24); i++) {
    power += *(int *)(i * 0x9c + units + 0x30);
    maximum += *(int *)(i * 0x9c + units + 0x38);
  }
  if (power == 0)
    return 0;
  return (float)power / maximum * 100.0;
}

/** Set each unit's power request (+0x98) from its type: types 3 and 4 ask for their maximum (+0x38); types 5 and 6 ask
 *  for the maximum scaled by a ship pool value (ship +0x58: +0x14 or +0x30, per 100) and the unit's stability (+0x78,
 *  per 110), and that also becomes the unit's level (+0x90).  The player's ship when ship is 0.
 *  @note DOS VA 0x6fffb [asm]. */
void ship_set_power_requests(int ship)
{
  char *units;
  char *pools;
  int i;
  int type;

  if (ship == 0)
    ship = DAT_001896a8;
  units = *(char **)(ship + 0x20);
  pools = (char *)(ship + 0x58);
  for (i = 0; i < *(int *)(ship + 0x24); i++) {
    type = *(int *)(i * 0x9c + units + 0x20);
    if (type == 3 || type == 4) {
      *(int *)(i * 0x9c + units + 0x98) = *(int *)(i * 0x9c + units + 0x38);
    } else if (type == 5) {
      *(int *)(i * 0x9c + units + 0x98) = *(int *)(i * 0x9c + units + 0x38) * (*(int *)(pools + 0x14) / 100.0) *
                                          (*(int *)(i * 0x9c + units + 0x78) / 110.0);
      *(int *)(i * 0x9c + units + 0x90) = *(int *)(i * 0x9c + units + 0x98);
    } else if (type == 6) {
      *(int *)(i * 0x9c + units + 0x98) = *(int *)(i * 0x9c + units + 0x38) * (*(int *)(pools + 0x30) / 100.0) *
                                          (*(int *)(i * 0x9c + units + 0x78) / 110.0);
      *(int *)(i * 0x9c + units + 0x90) = *(int *)(i * 0x9c + units + 0x98);
    }
  }
}

/** @brief (inferred [inf]) contains the string "\\n\\n\\n\\nDAMAGE RESET\\n\\n\\n\\n"
 *  @note DOS VA 0x70173, 129 bytes. */
void gl_damage_reset(void)

{
#define DAT_001896a8 (*(SHIPUNIT **)&DAT_001896a8)
  if (DAT_001896a8 != 0) {
    memcpy((void *)DAT_001896a8->field32_0x20, enterprise_unit_defaults, DAT_001896a8->field33_0x24 * 0x9c);
  }
  gl_71968(DAT_001896a8);
  gl_71eb4(DAT_001896a8,&DAT_001896a8->field_0x58);
  mono_print("\n\n\n\nDAMAGE RESET\n\n\n\n");
  fx_7a2cc(0);
  g_flight_flag_c = 1;
  return;
}
#undef DAT_001896a8

extern char g_unit_gauges[];          /**< DOS 0x161364: engineering gauges, 0x30 bytes each */
extern int g_shield_unit_order[8];    /**< DOS 0x164bac: shield gauge i shows unit 0, 6, 1, 7, 2, 4, 5, 3 */

/** Link each engineering unit to its two gauges (0x30-byte records at 0x161364: gauge 2i+1 its power, gauge 2i its
 *  damage; gauges 0-15 show the shields in g_shield_unit_order) and fill them: power % (+0x30 / +0x38 at +4, +0x34 /
 *  +0x38 at +0) and damage (+0x64, +0x60 per 180, in percent).  Non-player ships that have a crew record (+0x4c) get
 *  no gauges.  Then rebuild the hit zones (gl_70a96) and gl_71968.
 *  @note DOS VA 0x70220 [asm]. */
void gl_link_unit_gauges(SHIPUNIT *self)
{
  char *units;
  char *gauges;
  int power_gauge;
  int damage_gauge;
  unsigned int i;
  int unit;
  int value;

  units = *(char **)((char *)self + 0x20);
  gauges = g_unit_gauges;
  if (*(int *)((char *)self + 0x4c) == 0 || (int)self == DAT_001896a8) {
    for (i = 0; i < *(unsigned int *)((char *)self + 0x24); i++) {
      if (i <= 7)
        unit = g_shield_unit_order[i];
      else
        unit = i;
      damage_gauge = i * 2;
      power_gauge = i * 2 + 1;
      *(char **)(unit * 0x9c + units + 0x88) = gauges + power_gauge * 0x30;
      *(char **)(unit * 0x9c + units + 0x8c) = gauges + damage_gauge * 0x30;
      value = (float)*(int *)(unit * 0x9c + units + 0x30) / *(int *)(unit * 0x9c + units + 0x38) * 100.0;
      *(int *)(power_gauge * 0x30 + gauges + 4) = value;
      value = (float)*(int *)(unit * 0x9c + units + 0x34) / *(int *)(unit * 0x9c + units + 0x38) * 100.0;
      *(int *)(power_gauge * 0x30 + gauges) = value;
      value = *(int *)(unit * 0x9c + units + 0x64) / 180.0 * 100.0;
      *(int *)(damage_gauge * 0x30 + gauges) = value;
      value = *(int *)(unit * 0x9c + units + 0x60) / 180.0 * 100.0;
      *(int *)(damage_gauge * 0x30 + gauges + 4) = value;
      *(char **)(power_gauge * 0x30 + gauges + 0x2c) = units + unit * 0x9c;
      *(char **)(damage_gauge * 0x30 + gauges + 0x2c) = units + unit * 0x9c;
    }
  } else {
    for (i = 0; i < *(unsigned int *)((char *)self + 0x24); i++) {
      *(int *)(i * 0x9c + units + 0x88) = 0;
      *(int *)(i * 0x9c + units + 0x8c) = 0;
    }
  }
  gl_70a96(self);
  gl_71968(self);
}

/** @brief (not yet identified)
 *  @relates SHIPUNIT
 *  @note Mac TrekGame.ppc: 0x12497c.
 *  @note DOS VA 0x70430, 227 bytes. */
void gl_70430(SHIPUNIT *self)

{
  uint local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  local_14 = self->field32_0x20;
  if (((uint)(self->field46_0x4c) == (uint)(0)) || ((uint)(self) == (uint)(DAT_001896a8))) {
    for (local_20 = 0; local_20 < self->field33_0x24; local_20++) {
      local_1c = *(int *)(local_20 * 0x9c + local_14 + 0x88);
      local_18 = *(int *)(local_20 * 0x9c + local_14 + 0x8c);
      if (local_1c != 0) {
        *(undefined4 *)(local_1c + 0x2c) = 0;
      }
      if (local_18 != 0) {
        *(undefined4 *)(local_18 + 0x2c) = 0;
      }
      *(undefined4 *)(local_20 * 0x9c + local_14 + 0x88) = 0;
      *(undefined4 *)(local_20 * 0x9c + local_14 + 0x8c) = 0;
    }
    self->field46_0x4c = 0;
    gl_71968(self);
  }
  gl_71750(self);
  return;
}

SHIPUNIT * gl_could_create_global(int param_1)

{
  SHIPUNIT *local_1c;
  bool bVar3;
  void *pvVar2;
  
  bVar3 = true;
  if ((param_1 == 0) || (*(int *)(param_1 + 0x15) >> 0x18 == 2)) {
    bVar3 = (bool)(DAT_001896a8 == 0);
    if (!(bVar3)) {
      local_1c = (SHIPUNIT *)(DAT_001896a8);
    }
    else {
      local_1c = (SHIPUNIT *)(_ncalloc(0xf8,"SHIP UNIT","..\\engineer\\gl.cpp",0xef));
    }
    if (local_1c == (SHIPUNIT *)0x0) {
      mono_print("%s\n","Could not create global enterprise system.");
      mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\engineer\\gl.cpp",0xf2);
      sttng_fatal_error(0,"Could not create global enterprise system.",config_error_exit_code());
    }
    *(undefined4 *)&local_1c->field_0x50 = 2;
    local_1c->field33_0x24 = 0x23;
    if (bVar3) {
      pvVar2 = _ncalloc(0x1554,"Units","..\\engineer\\gl.cpp",0xf9);
      if (pvVar2 == (void *)0x0) {
        mono_print("%s\n","Could not create system units.");
        mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\engineer\\gl.cpp",0xfa);
        sttng_fatal_error(0,"Could not create system units.",config_error_exit_code());
      }
      memcpy(pvVar2, enterprise_unit_defaults, local_1c->field33_0x24 * 0x9c);
      local_1c->field32_0x20 = (int)pvVar2;
    }
    strcpy((char *)local_1c,"Enterprise");
  }
  else {
    local_1c = (SHIPUNIT *)(_ncalloc(0xf8,"SHIP UNIT","..\\engineer\\gl.cpp",0x105));
    if (local_1c == (SHIPUNIT *)0x0) {
      mono_print("%s\n","Could not create ship system.");
      mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\engineer\\gl.cpp",0x106);
      sttng_fatal_error(0,"Could not create ship system.",config_error_exit_code());
    }
    pvVar2 = _ncalloc(0xc30,"GenUnits","..\\engineer\\gl.cpp",0x108);
    if (pvVar2 == (void *)0x0) {
      mono_print("%s\n","Could not create system units.");
      mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\engineer\\gl.cpp",0x109);
      sttng_fatal_error(0,"Could not create system units.",config_error_exit_code());
    }
    *(int *)&local_1c->field_0x50 = *(int *)(param_1 + 0x15) >> 0x18;
    local_1c->field33_0x24 = 0x14;
    local_1c->field32_0x20 = (int)pvVar2;
    memcpy(pvVar2, other_ship_unit_defaults, local_1c->field33_0x24 * 0x9c);
  }
  if (bVar3) {
    gl_71eb4(local_1c,&local_1c->field_0x58);
    local_1c->field51_0x54 = 0;
    *(undefined4 *)&local_1c->field_0xc0 = 0;
    *(undefined4 *)&local_1c->field_0xc4 = 0;
    *(undefined4 *)&local_1c->field_0xc8 = 0;
    *(undefined4 *)&local_1c->field_0xcc = 0;
    *(undefined4 *)&local_1c->field_0xd0 = 0;
    *(undefined4 *)&local_1c->field_0xd4 = 0;
    *(undefined4 *)&local_1c->field_0xd8 = 0;
    *(undefined4 *)&local_1c->field_0xdc = 0;
    *(undefined4 *)&local_1c->field_0xe0 = 0;
    *(undefined4 *)&local_1c->field_0xe4 = 0;
    *(undefined4 *)&local_1c->field_0xe8 = 0;
    *(undefined4 *)&local_1c->field_0xec = 0;
    *(undefined4 *)&local_1c->field_0xf0 = 0;
    *(undefined4 *)&local_1c->field_0xf4 = 0;
  }
  if (param_1 != 0) {
    *(SHIPUNIT **)(param_1 + 0x564) = local_1c;
    local_1c->field46_0x4c = param_1;
  }
  else {
    local_1c->field46_0x4c = 0;
  }
  ai_76240(local_1c);
  return local_1c;
}

/** Scale the selected units' current and maximum power by a percentage.
 *  @note DOS VA 0x708ba. */
void gl_708ba(int ship, int unit_type, int percent)
{
  int unit;
  float scale;
  unsigned i;

  scale = percent / 100.0;
  for (i = 0; i < *(unsigned *)(ship + 0x24); i++) {
    unit = *(int *)(ship + 0x20) + i * 0x9c;
    if (unit_type == 0x100e || *(int *)(unit + 0x20) == unit_type) {
      *(int *)(unit + 0x30) = *(int *)(unit + 0x30) * scale;
      *(int *)(unit + 0x38) = *(int *)(unit + 0x38) * scale;
      *(int *)(unit + 0x98) = *(int *)(unit + 0x38);
      *(int *)(unit + 0x60) = 0;
    }
  }
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x7095c, 112 bytes. */
void gl_7095c(int param_1,int param_2,undefined4 param_3,undefined4 param_4,undefined4 param_5)

{
  uint uStack_18;
  int local_14;
  
  for (uStack_18 = 0; uStack_18 < *(uint *)(param_1 + 0x24); uStack_18++) {
    local_14 = *(int *)(param_1 + 0x20) + uStack_18 * 0x9c;
    if ((param_2 == 0x100e) || (*(int *)(local_14 + 0x20) == param_2)) {
      *(undefined4 *)(local_14 + 0x30) = param_5;
      *(undefined4 *)(local_14 + 0x38) = param_4;
      *(undefined4 *)(local_14 + 0x3c) = param_3;
    }
  }
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x709cc, 112 bytes. */
void gl_709cc(int param_1,int param_2,undefined4 param_3,undefined4 param_4,undefined4 param_5)

{
  uint uStack_18;
  int local_14;
  
  for (uStack_18 = 0; uStack_18 < *(uint *)(param_1 + 0x24); uStack_18++) {
    local_14 = *(int *)(param_1 + 0x20) + uStack_18 * 0x9c;
    if ((param_2 == 0x100e) || (*(int *)(local_14 + 0x20) == param_2)) {
      *(undefined4 *)(local_14 + 0x60) = param_5;
      *(undefined4 *)(local_14 + 0x70) = param_4;
      *(undefined4 *)(local_14 + 0x6c) = param_3;
    }
  }
  return;
}

void gl_70a3c(SHIPUNIT *self)

{
  if (self != (SHIPUNIT *)0x0) {
    if (self->field32_0x20 != 0) {
      sprite_free(self->field32_0x20,"..\\engineer\\gl.cpp",0x188);
    }
    self->field32_0x20 = 0;
    sprite_free(self,"..\\engineer\\gl.cpp",0x18c);
  }
  return;
}

/** @brief (not yet identified)
 *  @relates SHIPUNIT
 *  @note DOS VA 0x70a96, 3258 bytes. */
void gl_70a96(SHIPUNIT *self)

{
  int iVar1;
  Menu *pMVar2;
  
  iVar1 = self->field32_0x20;
  if ((self->field46_0x4c == 0) || (*(int *)(self->field46_0x4c + 0x15) >> 0x18 == 2)) {
    pMVar2 = (Menu *)lists_append((Menu *)0x0,iVar1 + 0xd68);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x4e0);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x7ec);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x924);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xb94);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xf3c);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xfd8);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x1380);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x141c);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x14b8);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xe04);
    self->field34_0x28 = pMVar2;
    pMVar2 = (Menu *)lists_append((Menu *)0x0,iVar1 + 0x4e0);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x11ac);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x1248);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x12e4);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x7ec);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x9c0);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xc30);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xf3c);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xfd8);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x1380);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x141c);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x14b8);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xe04);
    self->field40_0x40 = pMVar2;
    pMVar2 = (Menu *)lists_append((Menu *)0x0,iVar1 + 0x9c);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xccc);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x57c);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x888);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x924);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xb94);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xf3c);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xfd8);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x1380);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x141c);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x14b8);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xe04);
    self->field35_0x2c = pMVar2;
    pMVar2 = (Menu *)lists_append((Menu *)0x0,iVar1 + 0x444);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x57c);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xc30);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x9c0);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xf3c);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xfd8);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x1380);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x141c);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x14b8);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xe04);
    self->field41_0x44 = pMVar2;
    pMVar2 = (Menu *)lists_append((Menu *)0x0,iVar1 + 0x138);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x1074);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xa5c);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xf3c);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xea0);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x618);
    self->field36_0x30 = pMVar2;
    pMVar2 = (Menu *)lists_append((Menu *)0x0,iVar1 + 0x270);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x1110);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xaf8);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xfd8);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xea0);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x618);
    self->field38_0x38 = pMVar2;
    pMVar2 = (Menu *)lists_append((Menu *)0x0,iVar1 + 0x30c);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x618);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x6b4);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x750);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xccc);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xea0);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x141c);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x14b8);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xe04);
    self->field39_0x3c = pMVar2;
    pMVar2 = (Menu *)lists_append((Menu *)0x0,iVar1 + 0x1d4);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x4e0);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x750);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x9c0);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xc30);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x1380);
    self->field37_0x34 = pMVar2;
  }
  else {
    pMVar2 = (Menu *)lists_append((Menu *)0x0,iVar1 + 0x4e0);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x618);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x444);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x7ec);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x888);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xa5c);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x750);
    self->field34_0x28 = pMVar2;
    pMVar2 = (Menu *)lists_append((Menu *)0x0,iVar1 + 0x57c);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x6b4);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x3a8);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x750);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xaf8);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xb94);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x924);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x9c0);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x7ec);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x888);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xa5c);
    self->field39_0x3c = pMVar2;
    pMVar2 = (Menu *)lists_append((Menu *)0x0,iVar1 + 0x618);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x7ec);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x888);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xa5c);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x750);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x3a8);
    self->field38_0x38 = pMVar2;
    pMVar2 = (Menu *)lists_append((Menu *)0x0,iVar1 + 0x4e0);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x57c);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x7ec);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x888);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xa5c);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x750);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x3a8);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xaf8);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xb94);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x924);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x9c0);
    self->field35_0x2c = pMVar2;
    pMVar2 = (Menu *)lists_append((Menu *)0x0,iVar1 + 0xaf8);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x924);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x9c0);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x7ec);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x888);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xa5c);
    self->field37_0x34 = pMVar2;
    pMVar2 = (Menu *)lists_append((Menu *)0x0,iVar1 + 0x750);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x3a8);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xaf8);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xb94);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x924);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x9c0);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x7ec);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0x888);
    pMVar2 = (Menu *)lists_append(pMVar2,iVar1 + 0xa5c);
    self->field36_0x30 = pMVar2;
  }
  return;
}

/** @brief (not yet identified)
 *  @relates SHIPUNIT
 *  @note Mac TrekGame.ppc: 0x125944.
 *  @note DOS VA 0x71750, 536 bytes. */
void gl_71750(SHIPUNIT *self)

{
  if (((uint)(self->field46_0x4c) == (uint)(0)) || ((uint)(self) == (uint)(DAT_001896a8))) {
    if (self->field34_0x28 != (Menu *)0x0) {
      lists_for_each(self->field34_0x28,0);
    }
    self->field34_0x28 = (Menu *)0x0;
    if (self->field40_0x40 != (Menu *)0x0) {
      lists_for_each(self->field40_0x40,0);
    }
    self->field40_0x40 = (Menu *)0x0;
    if (self->field35_0x2c != (Menu *)0x0) {
      lists_for_each(self->field35_0x2c,0);
    }
    self->field35_0x2c = (Menu *)0x0;
    if (self->field41_0x44 != (Menu *)0x0) {
      lists_for_each(self->field41_0x44,0);
    }
    self->field41_0x44 = (Menu *)0x0;
    if (self->field36_0x30 != (Menu *)0x0) {
      lists_for_each(self->field36_0x30,0);
    }
    self->field36_0x30 = (Menu *)0x0;
    if (self->field38_0x38 != (Menu *)0x0) {
      lists_for_each(self->field38_0x38,0);
    }
    self->field38_0x38 = (Menu *)0x0;
    if (self->field39_0x3c != (Menu *)0x0) {
      lists_for_each(self->field39_0x3c,0);
    }
    self->field39_0x3c = (Menu *)0x0;
    if (self->field37_0x34 != (Menu *)0x0) {
      lists_for_each(self->field37_0x34,0);
    }
    self->field37_0x34 = (Menu *)0x0;
  }
  else {
    if (self->field34_0x28 != (Menu *)0x0) {
      lists_for_each(self->field34_0x28,0);
    }
    self->field34_0x28 = (Menu *)0x0;
    if (self->field39_0x3c != (Menu *)0x0) {
      lists_for_each(self->field39_0x3c,0);
    }
    self->field39_0x3c = (Menu *)0x0;
    if (self->field38_0x38 != (Menu *)0x0) {
      lists_for_each(self->field38_0x38,0);
    }
    self->field38_0x38 = (Menu *)0x0;
    if (self->field35_0x2c != (Menu *)0x0) {
      lists_for_each(self->field35_0x2c,0);
    }
    self->field35_0x2c = (Menu *)0x0;
    if (self->field37_0x34 != (Menu *)0x0) {
      lists_for_each(self->field37_0x34,0);
    }
    self->field37_0x34 = (Menu *)0x0;
    if (self->field36_0x30 != (Menu *)0x0) {
      lists_for_each(self->field36_0x30,0);
    }
    self->field36_0x30 = (Menu *)0x0;
  }
  return;
}

/** @brief (not yet identified)
 *  @relates SHIPUNIT
 *  @note Mac TrekGame.ppc: 0x125b84.
 *  @note DOS VA 0x71968, 215 bytes. */
void gl_71968(SHIPUNIT *self)

{
  int iVar1;
  int local_14;
  
  if (self == (SHIPUNIT *)0x0) {
    self = (SHIPUNIT *)(DAT_001896a8);
  }
  if (self != (SHIPUNIT *)0x0) {
    for (local_14 = 0; local_14 < (int)self->field33_0x24; local_14++) {
      iVar1 = self->field32_0x20 + local_14 * 0x9c;
      *(undefined4 *)(iVar1 + 0x58) = 0;
      *(undefined4 *)(iVar1 + 0x5c) = 0;
    }
    for (local_14 = 0; local_14 < 0x46; local_14++) {
      *(undefined4 *)(&g_gl_slot_table + local_14 * 0x30) = 0;
    }
    self->field51_0x54 = 0;
    self->field64_0x64 = 0;
    self->field65_0x68 = 0;
    self->field86_0x80 = 0;
    self->field87_0x84 = 0;
    self->field104_0x98 = 0;
  }
  return;
}

/** Pointer to the next free byte of the palette-change queue (count byte at the head, cleared by gl_71968). [inf] Was Ghidra DAT_00210d38 (DOS 0x210d38). */
#define g_pal_queue_count (*(char **)&DAT_00210d38)   /* DOS 0x210d38: the queue's entry-count byte */
/** Pointer to the end of the palette-change queue buffer (g_pal_queue_buf + 1). [inf] Was Ghidra DAT_00210d3c (DOS 0x210d3c). */
#define g_pal_queue_end (*(char **)&DAT_00210d3c)     /* DOS 0x210d3c: where the next entry goes */
/** Queue a palette change for the next flush (gl_palette_flush): an entry of count, first colour and count RGB triples,
 *  starting the queue (gl_71af9) when it is empty.
 *  @note DOS VA 0x71a4c [asm]. */
void gl_palette_queue(int first, int count, char *rgb)
{
  int i;

  if (g_pal_queue_end == 0)
    gl_71af9();
  (*g_pal_queue_count)++;
  *g_pal_queue_end++ = count;
  *g_pal_queue_end++ = first;
  for (i = 0; i < count * 3; i++)
    *g_pal_queue_end++ = *rgb++;
}
#undef g_pal_queue_count
#undef g_pal_queue_end

/** Pointer to the next free byte of the palette-change queue (count byte at the head, cleared by gl_71968). [inf] Was Ghidra DAT_00210d38 (DOS 0x210d38). */
#define DAT_00210d38 (*(int **)&DAT_00210d38)
/** Send the queued palette changes (DOS 0x210b38: count byte, then entries) to the display (awayteam_33afa)
 *  and empty the queue.
 *  @note DOS VA 0x71ac8 [asm]. */
void gl_palette_flush(void)
{
  awayteam_33afa(&DAT_00210b38);
  g_pal_queue_end = (undefined4)(&g_pal_queue_buf_data);
  **(char **)&g_pal_queue_count = 0;
}
#undef g_pal_queue_count

/** @brief (not yet identified)
 *  @note DOS VA 0x71af9, 45 bytes. */
void gl_71af9(void)

{
  g_pal_queue_count = (undefined4)(&DAT_00210b38);
  g_pal_queue_end = (undefined4)(&g_pal_queue_buf_data);
  DAT_00210b38 = 0;
  return;
}

/** One palette colour, 6-bit VGA components. */
struct PaletteRgb {
  char r;
  char g;
  char b;
};
extern PaletteRgb g_gl_palette[256];   /**< DOS 0x20f6e8: the engineering screen's palette */

/** Move palette colour `from` to slot `to`, shifting the colours between by one (the panel lights' cycling),
 *  and queue the changed range for the display.
 *  @note DOS VA 0x71b26 [asm]. */
void gl_palette_rotate(int from, int to)
{
  int n;
  char r;
  char g;
  char b;

  n = (to - from) * 3;
  r = g_gl_palette[from].r;
  g = g_gl_palette[from].g;
  b = g_gl_palette[from].b;
  if (n > 0)
    memmove(&g_gl_palette[from], &g_gl_palette[from + 1], n);
  else
    memmove(&g_gl_palette[to + 1], &g_gl_palette[to], -n);
  g_gl_palette[to].r = r;
  g_gl_palette[to].g = g;
  g_gl_palette[to].b = b;
  if (to < from) {
    from ^= to;
    to ^= from;
    from ^= to;
  }
  gl_palette_queue(from, to - from + 1, (char *)&g_gl_palette[from]);
}

/** @brief (not yet identified)
 *  @note DOS VA 0x71c37, 246 bytes. */
void gl_71c37(uint *param_1)

{
  int iVar1;
  uint local_18;
  int local_14;
  
  for (local_18 = 0; local_18 < *param_1; local_18++) {
    if (((*(int *)(param_1[1] + local_18 * 0x54 + 0x1c) == 4) && (iVar1 = *(int *)(param_1[1] + local_18 * 0x54 + 0x20), *(int *)(iVar1 + 0x2c) != 0)) && ((*(unsigned *)(iVar1 + 0x18) & 0x10) != 0)) {
      iVar1 = *(int *)(iVar1 + 0x2c);
      if (*(int *)(iVar1 + 0x60) > 0) {
        local_14 = 0x10;
      }
      else {
        local_14 = 0x23;
      }
      local_14 = local_14 * 3;
      (&g_palette)[*(int *)(iVar1 + 0x2c) * 3] = (&g_palette)[local_14];
      (&g_palette_c0_g)[*(int *)(iVar1 + 0x2c) * 3] = (&g_palette_c0_g)[local_14];
      (&g_palette_c0_b)[*(int *)(iVar1 + 0x2c) * 3] = (&g_palette_c0_b)[local_14];
    }
  }
  gl_palette_queue(1,0xc,&g_palette_c1);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x71d2d, 28 bytes. */
void gl_71d2d(undefined4 *param_1,int param_2)

{
  *param_1 = *(undefined4 *)(param_2 + 0x2c);
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x71d49, 31 bytes. */
undefined4 gl_71d49(int param_1)

{
  return *(undefined4 *)(param_1 + 0x2c);
}

/** A palette colour with signed components (the light's saved colour, DOS 0x210b34). */
struct PaletteRgbS {
  signed char r;
  signed char g;
  signed char b;
};
extern PaletteRgbS g_light_saved[];   /**< DOS 0x210b34: [0] the lit colour of the light last switched */
extern int g_light_saved_index;       /**< DOS 0x164bcc: palette offset (index * 3) whose colour is saved, or -1 */

/** Switch one of the 12 engineering panel lights (palette colours 1-12) off (grey 0x20) or back on. The first
 *  time a light is touched its lit colour is saved, unless the bytes at saved +i read grey (the original indexes
 *  the one-entry save buffer by the light's palette offset, so it tests unrelated bytes).
 *  @note DOS VA 0x71d68 [asm]. */
void gl_panel_light(int light, int on)
{
  int i;

  if (light < 1 || light > 0xc)
    return;
  i = light * 3;
  if (i != g_light_saved_index) {
    if (((signed char *)g_light_saved)[i] != 0x20 || ((signed char *)g_light_saved)[i + 1] != 0x20) {
      g_light_saved[0].r = ((char *)g_gl_palette)[i];
      g_light_saved[0].g = ((char *)g_gl_palette)[i + 1];
      g_light_saved[0].b = ((char *)g_gl_palette)[i + 2];
      g_light_saved_index = i;
    }
    else
      g_light_saved_index = -1;
  }
  if (on != 0) {
    if (g_light_saved_index != -1) {
      ((char *)g_gl_palette)[i] = g_light_saved[0].r;
      ((char *)g_gl_palette)[i + 1] = g_light_saved[0].g;
      ((char *)g_gl_palette)[i + 2] = g_light_saved[0].b;
    }
  }
  else {
    ((char *)g_gl_palette)[i] = 0x20;
    ((char *)g_gl_palette)[i + 1] = 0x20;
    ((char *)g_gl_palette)[i + 2] = 0x20;
  }
  gl_palette_queue(light, 1, (char *)g_gl_palette + i);
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x71e73, 17 bytes. */
void gl_71e73(void)

{
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x71e84, 17 bytes. */
void gl_71e84(void)

{
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x71e95, 17 bytes. */
void gl_71e95(void)

{
  return;
}

void gl_71eb4(SHIPUNIT *self,undefined4 *param_2)

{
  int iVar1;
  int local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  if (self == (SHIPUNIT *)0x0) {
    self = (SHIPUNIT *)(DAT_001896a8);
  }
  iVar1 = self->field32_0x20;
  for (local_20 = 0; local_20 < (int)self->field33_0x24; local_20++) {
    *(undefined4 *)(local_20 * 0x9c + iVar1 + 0x4c) = 0;
    *(undefined4 *)(local_20 * 0x9c + iVar1 + 0x48) = 0;
  }
  if ((uint)(self) == (uint)(DAT_001896a8)) {
    local_1c = 0x21;
    local_18 = 0x22;
    local_14 = 0x20;
  }
  else {
    local_1c = 0x11;
    local_18 = 0x12;
    local_14 = 0x13;
  }
  *param_2 = 0xffff;
  param_2[1] = 0x14;
  param_2[2] = 0x123;
  param_2[3] = g_game_clock;
  param_2[4] = g_game_clock;
  param_2[5] = 100;
  param_2[6] = iVar1 + local_1c * 0x9c;
  param_2[7] = 0xffff;
  param_2[8] = 0x4b;
  param_2[9] = 0x123;
  param_2[10] = g_game_clock;
  param_2[0xb] = g_game_clock;
  param_2[0xc] = 100;
  param_2[0xd] = iVar1 + local_18 * 0x9c;
  param_2[0xe] = 0x960;
  param_2[0xf] = 0x123;
  param_2[0x10] = g_game_clock;
  param_2[0x12] = 0x113;
  param_2[0x13] = 0;
  param_2[0x14] = 2;
  param_2[0x18] = 0;
  param_2[0x19] = 0;
  param_2[0x11] = iVar1 + local_14 * 0x9c;
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x7205a, 998 bytes. */
void gl_7205a(int param_1)

{
  undefined *local_28;
  signed char local_20 [8];
  int local_18;
  undefined *local_14;
  
  if (((g_gl_cached_param_a != *(int *)(param_1 + 0x60)) || (g_gl_cached_param_b != *(int *)(param_1 + 0x38))) || (g_gl_cached_param_c != *(int *)(param_1 + 100))) {
    awayteam_save_draw_state();
    awayteam_select_font(0);
    cpputils_fill_rect(0x94,0xee,0xee,0x164,0);
    awayteam_set_text_colors(0xd,0);
    local_18 = *(int *)(param_1 + 0x60);
    if (local_18 < 0) {
      strcpy(local_20,"---");
    }
    else {
      runtime_b0b03(local_20,"%d",(int)ROUND(__CHP(g_x87_lost)));
    }
    local_14 = (undefined *)0x0;
    if (local_18 > 0) {
      if (0x960 < local_18) {
        local_18 = 0x960;
      }
      local_14 = (undefined *)(int)ROUND(__CHP(g_x87_lost));
      for (local_28 = (undefined *)0x0; local_28 < local_14; local_28++) {
        if ((((uint)local_28 & 1) != 0) && (local_28 < (undefined *)0x64)) {
          awayteam_35106(0x163 - (int)local_28,0x9d,0xb1,0xd);
        }
      }
      awayteam_33e04(0xa0,0x159 - (int)local_14,(Menu *)local_20);
    }
    else {
      awayteam_33e04(0xa0,0x159,(Menu *)local_20);
    }
    local_18 = *(int *)(param_1 + 0x38) - *(int *)(param_1 + 0x60);
    if (local_18 > 0x960) {
      runtime_b0b03(local_20,"%d+",0x707);
      local_18 = 0x960;
    }
    else {
      if (local_18 < 0) {
        strcpy(local_20,"---");
      }
      else {
        runtime_b0b03(local_20,"%d",(int)ROUND(__CHP(g_x87_lost)));
      }
    }
    awayteam_set_text_colors(0x10,0);
    local_14 = (undefined *)0x0;
    if (local_18 > 0) {
      local_14 = (undefined *)(int)ROUND(__CHP(g_x87_lost));
      if (0x61 < (int)local_14) {
        local_14 = (undefined *)0x64;
      }
      for (local_28 = (undefined *)0x0; local_28 < local_14; local_28++) {
        if ((((uint)local_28 & 1) != 0) && (local_28 < (undefined *)0x64)) {
          awayteam_35106(0x163 - (int)local_28,0xb4,0xcf,0x10);
        }
      }
      awayteam_33e04(0xb8,0x159 - (int)local_14,(Menu *)local_20);
    }
    else {
      awayteam_33e04(0xb8,0x159,(Menu *)local_20);
    }
    awayteam_set_text_colors(0x23,0);
    if (*(int *)(param_1 + 100) < 0) {
      strcpy(local_20,"---");
    }
    else {
      runtime_b0b03(local_20,"%d",(int)ROUND(__CHP(g_x87_lost)));
    }
    local_14 = (undefined *)0x0;
    if (*(int *)(param_1 + 100) > 0) {
      local_14 = (undefined *)(int)ROUND(__CHP(g_x87_lost));
      for (local_28 = (undefined *)0x0; (local_28 < local_14 && (local_28 < (undefined *)0x64));
          local_28 = local_28 + 1) {
        if (((uint)local_28 & 1) != 0) {
          awayteam_35106(0x163 - (int)local_28,0xd2,0xe6,0x23);
        }
      }
      awayteam_33e04(0xd2,0x159 - (int)local_14,(Menu *)local_20);
    }
    else {
      awayteam_33e04(0xd2,0x159,(Menu *)local_20);
    }
    awayteam_update_span_bounds(0x94,0xee,0xee,0x164);
    awayteam_restore_draw_state();
    g_gl_cached_param_a = *(int *)(param_1 + 0x60);
    g_gl_cached_param_b = *(int *)(param_1 + 0x38);
    g_gl_cached_param_c = *(int *)(param_1 + 100);
  }
  return;
}

void mech_6d22c(char *unit, char redraw);   /**< DOS 0x6d22c: second argument is a byte flag */

/** One 0x9c-byte engineering unit record, for indexing. */
struct UnitRecord { char bytes[0x9c]; };

/** Drag an engineering gauge with the mouse while the button is held. The gauge's value follows the mouse x
 *  from its left edge (+0x10): a 0x1000 gauge (setting in tenths, 101 pixels wide) gives 0..10, others (119
 *  pixels) a percentage. Gauge kind (+0x18 & 0xf0) 0x10 sets the unit's +0x64 from its +0x70, 0x20 its power
 *  setting (+0x34) from its maximum (+0x38; with +0x18 bit 0x200 only while +0x60 is clear), keeping within
 *  the free power (reactor pool +0x20 + +4 for the main unit 0x20/0x11, else +0x38 - +0x60). Each step redraws
 *  ship power, the panel and the pool, blinks three panel lights every 0x12 ticks and updates the screen.
 *  A gauge with +0x18 bit 0x800 is fixed.
 *  @note DOS VA 0x72440 [asm]. */
void gl_gauge_drag(int ship, int panel, int *gauge)
{
  char *unit;
  int *pool;
  int unit_index;
  int next_blink;
  int mouse_x;
  int old_value;
  int value;
  int power;
  int avail;
  float scaled;
  float frac;

  if (ship == DAT_001896a8)
    unit_index = 0x20;
  else
    unit_index = 0x11;
  next_blink = 0;
  if ((gauge[6] & 0x800) == 0) {
    pool = (int *)(ship + 0x58);
    unit = (char *)gauge[0xb];
    if ((char *)&(*(UnitRecord **)(ship + 0x20))[unit_index] == unit)
      avail = pool[8] + pool[1];
    else
      avail = pool[0xe] - pool[0x18];
    while (g_mouse_buttons != 0) {
      mouse_x = g_mouse_x;
      old_value = gauge[0];
      if (mouse_x <= gauge[4]) {
        value = 0;
        frac = 0;
      }
      else if (gauge[6] == 0x1000) {
        if (gauge[4] + 100 <= mouse_x) {
          value = 10;
          frac = 1.0f;
        }
        else if (gauge[4] + 1 > mouse_x) {
          value = 0;
          frac = 0;
        }
        else if (gauge[4] + 9 > mouse_x) {
          value = 1;
          frac = 0.1f;
        }
        else {
          mouse_x -= gauge[4];
          frac = mouse_x / 101.0;
          scaled = frac * 10.0 + 0.5;
          value = scaled;
        }
      }
      else if (gauge[4] + 0x77 <= mouse_x) {
        value = 100;
        frac = 1.0f;
      }
      else {
        mouse_x -= gauge[4];
        scaled = mouse_x / 119.0 * 100.0;
        value = scaled;
        frac = value / 98.0;
      }
      if (gauge[6] & 0xf) {
        if ((gauge[6] & 0xf0) == 0x10) {
          power = *(int *)(unit + 0x70) * frac;
          if (power - *(int *)(unit + 0x64) < avail)
            avail -= power - *(int *)(unit + 0x64);
          if (value > gauge[1])
            value = gauge[1];
          gauge[0] = value;
          *(int *)(unit + 0x64) = power;
        }
        else if ((gauge[6] & 0xf0) == 0x20) {
          if (gauge[6] & 0x200) {
            if (*(int *)(unit + 0x60) == 0) {
              gauge[0] = value;
              power = *(int *)(unit + 0x38) * frac;
              *(int *)(unit + 0x34) = power;
            }
          }
          else {
            power = *(int *)(unit + 0x38) * frac;
            if (power - *(int *)(unit + 0x30) < avail)
              avail -= power - *(int *)(unit + 0x30);
            gauge[0] = value;
            *(int *)(unit + 0x34) = power;
          }
        }
      }
      if (gauge[6] == 0x1000) {
        if (value <= 0)
          gauge[0] = 0;
        else if (value >= 10)
          gauge[0] = 10;
        else
          gauge[0] = value;
        *(int *)(unit + 0x34) = value;
      }
      gl_update_ship_power(ship);
      gl_733b0(panel);
      gl_7205a(pool);
      if (next_blink < (int)g_game_clock) {
        gl_palette_rotate(0x77, 0x7f);
        gl_palette_rotate(0x72, 0x68);
        gl_palette_rotate(0x48, 0x52);
        next_blink = g_game_clock + 0x12;
        gl_palette_flush();
      }
      mech_6d22c(unit, 0);
      sprite_2769f();
      audio_756a4();
    }
    gauge[2] = gauge[0];
    gauge[3] = gauge[1];
  }
}

/** Power and condition fields from one 0x9c-byte engineering unit. */
struct EngineeringPowerUnit {
  char reserved_00[0x20];
  unsigned int kind;
  char reserved_24[0xc];
  int current_power;
  int desired_power;
  int maximum_power;
  char reserved_3c[0x24];
  int reserve_power;
  char reserved_64[0xc];
  int available_power;
  char reserved_74[0x28];
};

/** Running ship power totals stored at ship offset 0xc0. */
struct EngineeringPowerTotals {
  char reserved_00[0x1c];
  int reserve_power;
  int available_power;
  int current_power;
  int maximum_power;
};

/** Scratch state for updating ship power and the life-support alarm. */
struct ShipPowerFrame {
  int report_clock_delta;
  unsigned int paused_unit_kind;
  unsigned long *pause_flash_flag;  /**< Saved flag address from the DOS flash branch. */
  EngineeringPowerTotals *totals;
  int *reactor;
  EngineeringPowerUnit *unit;
  unsigned int index;
  int pause_clock_delta;
};

/** Update engineering power totals, ship status, and life-support warnings.
 *  @note DOS VA 0x727c6, 1580 bytes. */
void gl_update_ship_power(int ship)
{
  ShipPowerFrame frame;

  frame.totals = 0;
  frame.reactor = 0;
  frame.unit = 0;
  if ((int)(g_power_pause_deadline - g_game_clock) > 0) {
    frame.pause_clock_delta = g_power_pause_deadline - g_game_clock;
  }
  else {
    frame.pause_clock_delta = -(g_power_pause_deadline - g_game_clock);
  }
  if (frame.pause_clock_delta > 0x110d) {
    g_power_pause_deadline = g_game_clock;
  }
  frame.reactor = (int *)(ship + 0x58);
  frame.totals = (EngineeringPowerTotals *)(ship + 0xc0);
  if (g_power_screen_active && g_ui_mode == 9) {
    cpputils_fill_rect(0x94, 0xe6, 0xed, 0xf4, 0);
    awayteam_35106(0xe6, 0x94, 0xed, 0x10);
    awayteam_35106(0xf4, 0x94, 0xed, 0x10);
    awayteam_350ce(0x94, 0xe6, 0xf4, 0x10);
    awayteam_350ce(0xed, 0xe6, 0xf4, 0x10);
    if ((int)g_power_pause_deadline < (int)g_game_clock) {
      if (g_power_update_started == 0) {
        g_power_update_started = 1;
        frame.pause_flash_flag = &g_power_update_started;
      }
      else {
        g_power_update_started = 0;
        frame.pause_flash_flag = &g_power_update_started;
      }
      g_power_pause_deadline = g_game_clock + 0x48;
    }
    awayteam_save_draw_state();
    awayteam_select_font(0);
    awayteam_set_text_colors(0xff, 0);
    if (g_power_update_started != 0) {
      awayteam_33e04(0xa5, 0xe9, (Menu *)"Time Paused");
    }
    awayteam_update_span_bounds(0x94, 0xe6, 0xed, 0xf4);
    frame.reactor[0x18] = 0;
    for (frame.index = 0; frame.index < *(unsigned int *)(ship + 0x24); frame.index++) {
      frame.unit = (EngineeringPowerUnit *)*(int *)(ship + 0x20) + frame.index;
      frame.paused_unit_kind = frame.unit->kind;
      if (frame.paused_unit_kind < 5) {
        if (frame.paused_unit_kind == 2) {
          continue;
        }
      }
      else if (frame.paused_unit_kind <= 6 || frame.paused_unit_kind == 13) {
        continue;
      }
      frame.reactor[0x18] += frame.unit->desired_power - frame.unit->current_power;
    }
    gl_7205a(frame.reactor);
    return;
  }

  ship_reactor_tick(ship);
  *(int *)(ship + 0xbc) = 0;
  *(int *)(ship + 0xb8) = 0;
  if (*(int *)(ship + 0x54) < (int)g_game_clock) {
    if (ship != DAT_001896a8 || *(byte *)(g_engineering_env + 0xac)) {
      if (*(int *)(ship + 0x4c) != 0) {
        ai_entity_pointer_within(ship);
      }
      else {
        ship_status_report(ship, 0);
      }
    }
    else if (ship == DAT_001896a8) {
      ship_status_report(ship, 0);
    }
    *(int *)(ship + 0x54) = g_game_clock + 0x5af;
  }
  else {
    if (*(int *)(ship + 0x54) - (int)g_game_clock > 0) {
      frame.report_clock_delta = *(int *)(ship + 0x54) - g_game_clock;
    }
    else {
      frame.report_clock_delta = -(*(int *)(ship + 0x54) - g_game_clock);
    }
    if (frame.report_clock_delta > 0x110d) {
      *(int *)(ship + 0x54) = g_game_clock;
    }
  }
  frame.totals->available_power = 0;
  frame.totals->reserve_power = 0;
  frame.totals->maximum_power = 0;
  frame.totals->current_power = 0;
  for (frame.index = 0; frame.index < *(unsigned int *)(ship + 0x24); frame.index++) {
    frame.unit = (EngineeringPowerUnit *)*(int *)(ship + 0x20) + frame.index;
    switch (frame.unit->kind) {
    case 2:
      frame.totals->available_power += frame.unit->available_power;
      frame.totals->reserve_power += frame.unit->reserve_power;
      frame.totals->maximum_power += frame.unit->maximum_power;
      frame.totals->current_power += frame.unit->current_power;
      gl_unit_power_tick(ship, (char *)frame.unit);
      gl_unit_damage_tick(ship, (char *)frame.unit);
      break;
    case 5:
    case 6:
      frame.totals->available_power += frame.unit->available_power;
      frame.totals->reserve_power += frame.unit->reserve_power;
      units_73f02(ship, frame.unit);
      gl_unit_damage_tick(ship, (char *)frame.unit);
      break;
    case 13:
      frame.totals->available_power += frame.unit->available_power;
      frame.totals->reserve_power += frame.unit->reserve_power;
      frame.totals->maximum_power += frame.unit->maximum_power;
      frame.totals->current_power += frame.unit->current_power;
      gl_unit_damage_tick(ship, (char *)frame.unit);
      break;
    default:
      frame.totals->available_power += frame.unit->available_power;
      frame.totals->reserve_power += frame.unit->reserve_power;
      frame.totals->maximum_power += frame.unit->maximum_power;
      frame.totals->current_power += frame.unit->current_power;
      gl_unit_power_step(ship, (char *)frame.unit);
      gl_unit_damage_tick(ship, (char *)frame.unit);
      break;
    }
  }
  if (ship == DAT_001896a8) {
    frame.unit = (EngineeringPowerUnit *)(*(int *)(ship + 0x20) + 0xe04);
    int life_support_percent = (int)((double)frame.unit->current_power / frame.unit->maximum_power * 100.0);
    if (life_support_percent <= (int)g_life_support_last) {
      g_life_support_last = life_support_percent;
      if (life_support_percent > 0x30 && life_support_percent < 0x34) {
        sound_cue_play(0x6b, 0);
        sound_cue_queue(0x5c, 0);
      }
      else if (life_support_percent > 0x17 && life_support_percent < 0x1b) {
        sound_cue_play(0x6b, 0);
        sound_cue_queue(0x5d, 0);
      }
      else if (life_support_percent > 0 && life_support_percent < 3) {
        sound_cue_play(0x6b, 0);
        sound_cue_queue(0x5e, 0);
      }
      if (frame.unit->current_power <= 0) {
        if (g_life_support_timer == 0) {
          g_life_support_timer = g_game_clock + 0x16bc;
          sound_cue_play(0x6b, 0);
          sound_cue_queue(0x5f, 0);
        }
        else {
          sound_cue_play(0x6b, 0);
          if ((int)g_game_clock > (int)g_life_support_timer) {
            g_space_mode = 0x1fe;
            g_reactor_warning_active = 1;
          }
        }
      }
      else {
        g_life_support_timer = 0;
      }
    }
  }
}

/** The ship fields used by the reactor, starting at ship offset 0x58. */
struct ShipReactorState {
  char reserved_00[4];
  int primary_delta;
  char reserved_08[4];
  int primary_tick;
  int primary_wear_tick;
  int primary_override;
  char reserved_18[8];
  int secondary_delta;
  char reserved_24[4];
  int secondary_tick;
  int secondary_wear_tick;
  int secondary_override;
  char reserved_34[4];
  int reserve;
  char reserved_3c[4];
  int repair_tick;
};

/** The percentage field on a reactor's attached gauge record. */
struct ReactorGauge {
  char reserved_00[4];
  int percentage;
};

/** Engineering system table entry used by the two reactor feeds and the reserve. */
struct ReactorSystem {
  char reserved_00[0x30];
  int output;
  char reserved_34[4];
  int max_output;
  char reserved_3c[0x24];
  int damage;
  int repair_remaining;
  char reserved_68[8];
  int damage_capacity;
  char reserved_74[4];
  int condition;
  char reserved_7c[0xc];
  ReactorGauge *gauge;
  char reserved_8c[0x10];
};

/** DOS frame slots for the tick calculation and its x87 scratch values. */
struct ReactorTickFrame {
  int capped_reserve;
  int positive_reserve;
  int tick_delta;
  ReactorSystem *system;
  ReactorGauge *gauge;
  ShipReactorState *state;
  float load;
  float condition;
  float elapsed;
  int wear;
  int efficiency;
  int enterprise;         /**< DOS retains the ship-class selection in this slot. */
  int reserve_index;
  int primary_index;
  int secondary_index;
  int reserve_capacity;
  float damage;
  float damage_capacity;
};

extern const float reactor_primary_tick_min;            /* DOS 0xf8559 */
extern const double reactor_primary_tick_scale;         /* DOS 0xf855d */
extern const double reactor_primary_condition_scale;    /* DOS 0xf8565 */
extern const double reactor_primary_load_threshold;     /* DOS 0xf856d */
extern const double reactor_primary_load_offset;        /* DOS 0xf8575 */
extern const double reactor_primary_load_scale;         /* DOS 0xf857d */
extern const double reactor_primary_delta_scale;        /* DOS 0xf8585 */
extern const float reactor_primary_recovery_threshold;  /* DOS 0xf858d */
extern const double reactor_primary_efficiency_scale;   /* DOS 0xf8591 */
extern const float reactor_secondary_tick_min;          /* DOS 0xf8599 */
extern const double reactor_secondary_tick_scale;       /* DOS 0xf859d */
extern const double reactor_secondary_condition_scale;  /* DOS 0xf85a5 */
extern const double reactor_secondary_load_threshold;   /* DOS 0xf85ad */
extern const double reactor_secondary_load_offset;      /* DOS 0xf85b5 */
extern const double reactor_secondary_load_scale;       /* DOS 0xf85bd */
extern const double reactor_secondary_delta_scale;      /* DOS 0xf85c5 */
extern const double reactor_secondary_wear_base;        /* DOS 0xf85cd */
extern const double reactor_secondary_wear_scale;       /* DOS 0xf85d5 */
extern const float reactor_secondary_recovery_threshold; /* DOS 0xf85dd */
extern const double reactor_secondary_efficiency_scale; /* DOS 0xf85e1 */
extern const double reactor_gauge_scale;                 /* DOS 0xf85e9 */
void reactor_warning(int channel, int efficiency, unsigned int condition);

/** Update the reactor feeds, reserve, and damage from elapsed game ticks.
 *  @note DOS VA 0x72df2, 1470 bytes. */
void ship_reactor_tick(int ship_address)
{
  ReactorTickFrame frame;
  frame.wear = 0;
  frame.enterprise = 0;
  if (ship_address == DAT_001896a8) {
    frame.reserve_index = 0x20;
    frame.primary_index = 0x22;
    frame.secondary_index = 0x21;
    frame.enterprise = 1;
  }
  else {
    frame.reserve_index = 0x11;
    frame.primary_index = 0x13;
    frame.secondary_index = 0x12;
  }

  frame.state = (ShipReactorState *)(ship_address + 0x58);

  /* Integrate the primary feed and adjust its condition under load. */
  frame.tick_delta = (int)g_game_clock - frame.state->primary_tick;
  frame.elapsed = (float)frame.tick_delta;
  if (frame.elapsed > reactor_primary_tick_min) {
    frame.elapsed = frame.elapsed / reactor_primary_tick_scale;
    if (1.0 < frame.elapsed) {
      frame.elapsed = 1.0f;
    }
    frame.state->primary_tick = g_game_clock;
    frame.system = (ReactorSystem *)*(int *)(ship_address + 0x20) + frame.primary_index;
    frame.load = (float)frame.system->output / (float)frame.system->max_output;
    frame.condition = frame.system->condition / reactor_primary_condition_scale;
    if (frame.load >= reactor_primary_load_threshold) {
      frame.load = (frame.load + reactor_primary_load_offset) * reactor_primary_load_scale + 1.0;
    }
    frame.state->primary_delta = (int)(frame.load * reactor_primary_delta_scale * frame.condition * frame.elapsed);
    if (frame.load > frame.condition) {
      if (frame.state->primary_wear_tick < (int)g_game_clock) {
        if (frame.state->primary_override == 100) {
          frame.state->primary_override = 99;
          frame.state->primary_wear_tick = (int)g_game_clock + 0x5af;
        }
        else {
          frame.wear = 1;
          --frame.system->condition;
          if (frame.system->condition < 0) {
            frame.system->condition = 0;
          }
          frame.state->primary_wear_tick = (int)g_game_clock + 0x5af - (100 - frame.system->condition) * 4;
        }
      }
    }
    else if (frame.load * reactor_primary_recovery_threshold < frame.condition &&
             frame.state->reserve > 25 && frame.state->primary_wear_tick < (int)g_game_clock) {
      ++frame.system->condition;
      if (frame.system->condition > 95) {
        frame.system->condition = 95;
      }
      frame.state->primary_wear_tick = (int)g_game_clock + 0x110d;
    }

    frame.efficiency = (int)(frame.load * frame.condition * reactor_primary_efficiency_scale);
    if (frame.wear && ship_address == DAT_001896a8 && (frame.system->condition <= 0x32 || frame.efficiency < 0x36)) {
      reactor_warning(0, frame.efficiency, frame.system->condition);
    }
  }
  else {
    frame.state->primary_delta = 0;
  }

  /* The secondary feed uses its own scaling and wear curve. */
  frame.tick_delta = (int)g_game_clock - frame.state->secondary_tick;
  frame.elapsed = (float)frame.tick_delta;
  if (frame.elapsed > reactor_secondary_tick_min) {
    frame.elapsed = frame.elapsed / reactor_secondary_tick_scale;
    if (1.0 < frame.elapsed) {
      frame.elapsed = 1.0f;
    }
    frame.state->secondary_tick = g_game_clock;
    frame.system = (ReactorSystem *)*(int *)(ship_address + 0x20) + frame.secondary_index;
    frame.load = (float)frame.system->output / (float)frame.system->max_output;
    frame.condition = frame.system->condition / reactor_secondary_condition_scale;
    if (frame.load >= reactor_secondary_load_threshold) {
      frame.load = (frame.load + reactor_secondary_load_offset) * reactor_secondary_load_scale + 1.0;
    }
    frame.state->secondary_delta = (int)(frame.load * reactor_secondary_delta_scale * frame.condition * frame.elapsed);
    if (frame.load > frame.condition) {
      if (frame.state->secondary_wear_tick < (int)g_game_clock) {
        if (frame.state->secondary_override == 100) {
          frame.state->secondary_override = 99;
          frame.state->secondary_wear_tick = (int)g_game_clock + 0x5af;
        }
        else {
          frame.wear = 1;
          --frame.system->condition;
          if (frame.system->condition < 0) {
            frame.system->condition = 0;
          }
          frame.tick_delta = (int)((reactor_secondary_wear_base - frame.system->condition) * reactor_secondary_wear_scale);
          frame.state->secondary_wear_tick = (int)g_game_clock + 0x5af - frame.tick_delta;
        }
      }
    }
    else if (frame.load * reactor_secondary_recovery_threshold < frame.condition &&
             frame.state->reserve > 25 && frame.state->secondary_wear_tick < (int)g_game_clock) {
      ++frame.system->condition;
      if (frame.system->condition > 95) {
        frame.system->condition = 95;
      }
      frame.state->secondary_wear_tick = (int)g_game_clock + 0x110d;
    }

    frame.efficiency = (int)(frame.load * frame.condition * reactor_secondary_efficiency_scale);
    if (frame.wear && (frame.system->condition <= 0x32 || frame.efficiency < 0x36) && ship_address == DAT_001896a8) {
      reactor_warning(1, frame.efficiency, frame.system->condition);
    }
  }
  else {
    frame.state->secondary_delta = 0;
  }

  /* Blend the two feeds and cap the reserve by the damage-adjusted capacity. */
  frame.system = (ReactorSystem *)*(int *)(ship_address + 0x20) + frame.reserve_index;
  frame.damage = (float)frame.system->damage;
  frame.damage_capacity = (float)frame.system->damage_capacity;
  if (frame.system->damage) {
    frame.reserve_capacity = (int)((frame.damage_capacity - frame.damage) / frame.damage_capacity * (float)frame.system->max_output);
  }
  else {
    frame.reserve_capacity = frame.system->max_output;
  }

  frame.state->reserve += (frame.state->secondary_delta + frame.state->primary_delta) >> 1;
  frame.capped_reserve = frame.state->reserve < frame.reserve_capacity ? frame.state->reserve : frame.reserve_capacity;
  frame.state->reserve = frame.capped_reserve;
  frame.positive_reserve = frame.state->reserve > 0 ? frame.state->reserve : 0;
  frame.state->reserve = frame.positive_reserve;

  if (frame.system->damage && frame.system->repair_remaining && (int)g_game_clock > frame.state->repair_tick) {
    if (frame.state->secondary_delta + frame.state->primary_delta > 0 || frame.state->reserve) {
      --frame.system->damage;
      --frame.system->repair_remaining;
    }
    frame.state->repair_tick = (int)g_game_clock + 0x123;
  }

  frame.system->output = frame.state->reserve;
  if (frame.system->gauge) {
    frame.gauge = frame.system->gauge;
    frame.gauge->percentage = (int)((float)frame.system->output / (float)frame.system->max_output * reactor_gauge_scale);
    if (frame.gauge->percentage > 97) {
      frame.gauge->percentage = 100;
    }
  }
}

/** @brief (not yet identified)
 *  @note DOS VA 0x733b0, 162 bytes. */
void gl_733b0(uint *param_1)

{
  uint local_18;
  int *local_14;
  
  for (local_18 = 0; local_18 < *param_1; local_18++) {
    if (*(int *)(param_1[1] + local_18 * 0x54 + 0x1c) == 4) {
      local_14 = *(int **)(param_1[1] + local_18 * 0x54 + 0x20);
      if (((local_14[2] != *local_14) || (local_14[3] != local_14[1])) || ((*(unsigned *)((char *)local_14 + 0x19) & 2) != 0)) {
        awayteam_3228c(local_14);
      }
      local_14[2] = *local_14;
      local_14[3] = local_14[1];
    }
  }
  return;
}

/** One tick of an engineering unit's damage (unit +0x60, displayed +0x64, target +0x94, maximum +0x70): the display
 *  steps towards the target, both are clamped; on the player's ship (with the engineering screen's flag +0xac) the
 *  display follows the damage at once and the unit's gauges (+0x8c: damage %, display %) are updated.  While damaged,
 *  every second (timer +0x5c) the unit repairs by up to 5 at the cost of the first non-empty ship power pool (ship
 *  +0x58: +0x38, +4, +0x20), and an undamaged unit's power gauge (+0x88) shows +0x34 against +0x38.  The displayed
 *  damage is added to the ship totals (+0xbc, +0xb8).
 *  @note DOS VA 0x73452 [asm]. */
void gl_unit_damage_tick(int ship, char *unit)
{
  int *gauge;
  int *power_gauge;
  char *pools;
  int step;
  char player;

  player = 0;
  pools = (char *)(ship + 0x58);
  gauge = *(int **)(unit + 0x8c);
  power_gauge = *(int **)(unit + 0x88);
  if (ship == DAT_001896a8)
    player = 1;
  if (ship != DAT_001896a8 || *(char *)(g_engineering_env + 0xac) != (char)0)
  if (*(int *)(unit + 0x94) != *(int *)(unit + 0x60)) {
    *(int *)(unit + 0x64) > *(int *)(unit + 0x94) ? (*(int *)(unit + 0x64))-- :
      *(int *)(unit + 0x64) < *(int *)(unit + 0x94) ? (*(int *)(unit + 0x64))++ : *(int *)(unit + 0x64);
    *(int *)(unit + 0x64) = *(int *)(unit + 0x64) > 0 ? *(int *)(unit + 0x64) : 0;
    *(int *)(unit + 0x64) = *(int *)(unit + 0x64) < *(int *)(unit + 0x70) ? *(int *)(unit + 0x64) : *(int *)(unit + 0x70);
  }
  if (*(int *)(unit + 0x64) > *(int *)(unit + 0x60))
    *(int *)(unit + 0x64) = *(int *)(unit + 0x60);
  if (*(int *)(unit + 0x60) > *(int *)(unit + 0x70))
    *(int *)(unit + 0x60) = *(int *)(unit + 0x70);
  if (player) {
    if (*(char *)(g_engineering_env + 0xac) != (char)0) {
      *(int *)(unit + 0x64) = *(int *)(unit + 0x60);
      if (gauge != 0) {
        gauge[1] = (float)*(int *)(unit + 0x60) / *(int *)(unit + 0x70) * 100.0;
        gauge[0] = (float)*(int *)(unit + 0x64) / *(int *)(unit + 0x70) * 100.0;
      }
    }
  } else {
    *(int *)(unit + 0x64) = *(int *)(unit + 0x60);
  }
  if (*(int *)(unit + 0x64) > 0) {
    if ((int)g_game_clock > *(int *)(unit + 0x5c) &&
        (*(int *)(pools + 0x38) > 0 || *(int *)(pools + 4) > 0 || *(int *)(pools + 0x20) > 0)) {
      step = (int)(g_game_clock - *(int *)(unit + 0x5c)) / 291.3f + 0.5;
      ++step;
      step = step < 5 ? step : 5;
      *(int *)(unit + 0x64) -= step;
      *(int *)(unit + 0x60) -= step;
      *(int *)(unit + 0x64) = *(int *)(unit + 0x64) > 0 ? *(int *)(unit + 0x64) : 0;
      *(int *)(unit + 0x60) = *(int *)(unit + 0x60) > 0 ? *(int *)(unit + 0x60) : 0;
      if (*(int *)(pools + 0x38) != 0)
        *(int *)(pools + 0x38) -= step;
      else if (*(int *)(pools + 4) != 0)
        *(int *)(pools + 4) -= step;
      else if (*(int *)(pools + 0x20) != 0)
        *(int *)(pools + 0x20) -= step;
      *(int *)(pools + 0x38) = *(int *)(pools + 0x38) > 0 ? *(int *)(pools + 0x38) : 0;
      *(int *)(pools + 4) = *(int *)(pools + 4) > 0 ? *(int *)(pools + 4) : 0;
      *(int *)(pools + 0x20) = *(int *)(pools + 0x20) > 0 ? *(int *)(pools + 0x20) : 0;
      if (*(int *)(unit + 0x60) == 0 && power_gauge != 0)
        *power_gauge = (float)*(int *)(unit + 0x34) / *(int *)(unit + 0x38) * 100.0;
      *(int *)(unit + 0x5c) = g_game_clock + 0x123;
    }
  }
  if (gauge != 0) {
    gauge[1] = (float)*(int *)(unit + 0x60) / *(int *)(unit + 0x70) * 100.0;
    gauge[0] = (float)*(int *)(unit + 0x64) / *(int *)(unit + 0x70) * 100.0;
  }
  *(int *)(pools + 0x64) += *(int *)(unit + 0x64);
  *(int *)(pools + 0x60) += *(int *)(unit + 0x64);
}

/** @brief (not yet identified)
 *  @note DOS VA 0x7382e, 718 bytes. */
#define U(o) (*(int *)(unit + (o)))

/** Step one engineering unit's power by one unit toward its setting. Unless the unit is disabled (+0x60 > 0,
 *  which zeroes its gauge), once its step time (+0x58) has passed: an enemy ship (or ours with auto power on,
 *  DOS 0x1896a0 +0xac) moves its setting (+0x34) one toward its request (+0x98, capped by +0x90 when set), within
 *  0..maximum (+0x38). Raising power (+0x30) takes 25 from the first reserve that has it (reactor pool +0x38,
 *  then +4, then +0x20) and one from the pool's free count (+0x48); lowering returns 20 to +0x38. The next step
 *  is +0x40 game ticks away (half that when lowering). The unit's gauge (+0x88) shows power and setting in tenths
 *  of the maximum.
 *  @note DOS VA 0x7382e [asm]. */
void gl_unit_power_tick(int ship, char *unit)
{
  int *gauge;
  int *pool;

  pool = (int *)(ship + 0x58);
  gauge = *(int **)(unit + 0x88);
  if (U(0x60) > 0) {
    if (gauge != 0) {
      gauge[0] = 0;
      gauge[1] = 0;
    }
    return;
  }
  if (ship != DAT_001896a8 || *(char *)(g_engineering_env + 0xac) != (char)0) {
    if ((int)g_game_clock > U(0x58)) {
      if (U(0x98) != U(0x30)) {
        if (U(0x90) != 0)
          U(0x98) = U(0x98) < U(0x90) ? U(0x98) : U(0x90);
        U(0x34) > U(0x98) ? U(0x34)-- : U(0x34) < U(0x98) ? U(0x34)++ : U(0x34);
        U(0x34) = U(0x34) > 0 ? U(0x34) : 0;
        U(0x34) = U(0x34) < U(0x38) ? U(0x34) : U(0x38);
      }
    }
  }
  if (U(0x34) > U(0x30)) {
    if (pool[0x12] > 0) {
      if ((int)g_game_clock > U(0x58)) {
        if (pool[0xe] >= 0x19) {
          pool[0x12]--;
          pool[0xe] -= 0x19;
          U(0x30)++;
          U(0x58) = g_game_clock + U(0x40);
        }
        else if (pool[1] >= 0x19) {
          pool[0x12]--;
          pool[1] -= 0x19;
          U(0x30)++;
          U(0x58) = g_game_clock + U(0x40);
        }
        else if (pool[8] >= 0x19) {
          pool[0x12]--;
          pool[8] -= 0x19;
          U(0x30)++;
          U(0x58) = g_game_clock + U(0x40);
        }
      }
    }
  }
  else if (U(0x34) < U(0x30)) {
    if ((int)g_game_clock > U(0x58)) {
      pool[0x12]++;
      pool[0xe] += 0x14;
      U(0x30)--;
      U(0x58) = g_game_clock + (U(0x40) >> 1);
    }
  }
  if (gauge != 0) {
    gauge[1] = (float)U(0x30) / U(0x38) * 10.0;
    if (*(char *)(g_engineering_env + 0xac) != (char)0)
      gauge[0] = (float)U(0x34) / U(0x38) * 10.0;
  }
}
#undef U

/** One tick of an engineering unit's power (level +0x30, display +0x34, maximum +0x38, request +0x98, cap +0x90): a
 *  damaged unit (+0x60) just clears its gauge.  Otherwise, in the tactical or engineering view, a unit with a drain
 *  (+0x4c) takes it once a second from the ship's free pool (ship +0x58: +0x38) or, when that is short, from its own
 *  level; the display steps towards the request; and every +0x40 ticks the level moves 1-5 towards the display,
 *  to or from the free pool (a lowered level may first draw on the unit at pools +0x44).  The ship totals (+0xb8,
 *  +0xbc) get the difference and the level.
 *  @note DOS VA 0x73afc [asm]. */
void gl_unit_power_step(int ship, char *unit)
{
  int *gauge;
  char *pools;
  int step;
  char player;

  player = 0;
  pools = (char *)(ship + 0x58);
  gauge = *(int **)(unit + 0x88);
  if (ship == DAT_001896a8)
    player = 1;
  if (*(int *)(unit + 0x60) > 0) {
    if (gauge != 0) {
      gauge[0] = 0;
      gauge[1] = 0;
    }
    return;
  }
  if (!player)
    *(int *)(unit + 0x34) = *(int *)(unit + 0x38);
  if (*(int *)(unit + 0x4c) != 0 && (g_ui_mode == 7 || g_ui_mode == 9)) {
    float drain = (int)(g_game_clock - *(int *)(unit + 0x48)) / 291.3;

    drain = drain < 1.0 ? drain : 1.0;
    drain = *(int *)(unit + 0x4c) * drain;
    if (drain >= 1.0) {
      if (*(int *)(pools + 0x38) >= drain) {
        *(int *)(pools + 0x38) -= (int)drain;
      } else {
        *(int *)(unit + 0x30) -= (int)drain;
        *(int *)(unit + 0x30) = *(int *)(unit + 0x30) > 0 ? *(int *)(unit + 0x30) : 0;
      }
      *(int *)(unit + 0x48) = g_game_clock;
    }
  }
  if (ship != DAT_001896a8 || *(char *)(g_engineering_env + 0xac) != (char)0)
  if ((int)g_game_clock > *(int *)(unit + 0x58)) {
    if (*(int *)(unit + 0x98) != *(int *)(unit + 0x30)) {
      if (*(int *)(unit + 0x90) != 0)
        *(int *)(unit + 0x98) = *(int *)(unit + 0x98) < *(int *)(unit + 0x90) ? *(int *)(unit + 0x98) : *(int *)(unit + 0x90);
      *(int *)(unit + 0x34) > *(int *)(unit + 0x98) ? (*(int *)(unit + 0x34))-- :
        *(int *)(unit + 0x34) < *(int *)(unit + 0x98) ? (*(int *)(unit + 0x34))++ : *(int *)(unit + 0x34);
      *(int *)(unit + 0x34) = *(int *)(unit + 0x34) > 0 ? *(int *)(unit + 0x34) : 0;
      *(int *)(unit + 0x34) = *(int *)(unit + 0x34) < *(int *)(unit + 0x38) ? *(int *)(unit + 0x34) : *(int *)(unit + 0x38);
    }
    if (*(int *)(unit + 0x88) != 0)
      units_74703(unit, *(int *)(unit + 0x88));
  }
  if (*(int *)(unit + 0x34) > *(int *)(unit + 0x30)) {
    if (*(int *)(pools + 0x38) > 0)
    if ((int)g_game_clock > *(int *)(unit + 0x58)) {
      step = (int)(g_game_clock - *(int *)(unit + 0x58)) / (float)*(int *)(unit + 0x40) + 0.5;
      ++step;
      step = step < 5 ? step : 5;
      *(int *)(unit + 0x30) += step;
      *(int *)(pools + 0x38) -= step;
      *(int *)(unit + 0x58) = g_game_clock + *(int *)(unit + 0x40);
    }
  } else if (*(int *)(unit + 0x34) < *(int *)(unit + 0x30)) {
    if ((int)g_game_clock > *(int *)(unit + 0x58)) {
      if (*(int *)(pools + 0x44) != 0) {
        char *donor = *(char **)(pools + 0x44);
        if (*(int *)(donor + 0x60) != 0 && *(int *)(donor + 0x64) != 0) {
          (*(int *)(donor + 0x60))--;
          (*(int *)(donor + 0x64))--;
          *(int *)(pools + 0x40) = g_game_clock + 0x123;
        } else {
          (*(int *)(pools + 0x38))++;
        }
      } else {
        (*(int *)(pools + 0x38))++;
      }
      (*(int *)(unit + 0x30))--;
      *(int *)(unit + 0x58) = g_game_clock + (*(int *)(unit + 0x40) >> 1);
    }
  }
  if (gauge != 0)
    units_74653(unit, gauge);
  *(int *)(pools + 0x60) += *(int *)(unit + 0x34) - *(int *)(unit + 0x30);
  *(int *)(pools + 0x64) += *(int *)(unit + 0x30);
}
