/** @file fx.cpp */

#define NOPROTO_fx_free_alert_levels
#define NOPROTO_fx_free_ship_explosions
#define NOPROTO_fx_detonation_countdown
#define NOPROTO_fx_free_tactics
#define NOPROTO_fx_raise_shields_full
#define NOPROTO_fx_load_explosions
#define NOPROTO_fx_free_explosions
#define NOPROTO_fx_update_ship_explosions
#define NOPROTO_fx_update_self_destruct
#define NOPROTO_fx_morph_step
#define NOPROTO_fx_free_damage_textures
#define NOPROTO_units_control_audio

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "combat_env.h"
#include "draft_compat.h"

/** Current ship object compared against in the damage_* routines. [asm] Was Ghidra DAT_001896a8 (DOS 0x1896a8). */
#define g_player_ship (DAT_001896a8)

/** Linked list of loaded tactics scripts (tactics_load pushes onto it). [dec] Was Ghidra DAT_00210d98 (DOS 0x210d98). */
#define g_tactics_scripts (DAT_00210d98)

/** Flag set to 1 in flight_combined_reactor_output. [inf] Was Ghidra DAT_00210e04 (DOS 0x210e04). */
#define g_flight_flag_c (DAT_00210e04)

/** Set to 1 by reactor_warning while the warning is showing. [inf] Was Ghidra DAT_00210df8 (DOS 0x210df8). */
#define g_reactor_warning_active (DAT_00210df8)

/** Space effect mode passed to fx_set_alert_level; 4 = none. [inf] Was Ghidra DAT_00210d5c (DOS 0x210d5c). */
#define g_space_fx_mode (DAT_00210d5c)

/** Space animation byte (passed to anim_set_shields, saved with the combat state). [inf] Was Ghidra DAT_00210d61 (DOS 0x210d61). */
#define g_space_anim_b (DAT_00210d61)

/** Set to 3 during space initialisation. [inf] Was Ghidra DAT_00210e18 (DOS 0x210e18). */
#define g_space_init_mode (DAT_00210e18)

/** Cleared during space initialisation. [inf] Was Ghidra DAT_00210d58 (DOS 0x210d58). */
#define g_space_init_flag_b (DAT_00210d58)

/** Table of loaded effect resources (freed by fx_set_alert_level/7a2cc/7a497). [inf] Was Ghidra DAT_00210d64 (DOS 0x210d64). */
#define g_fx_texture_table (DAT_00210d64)

/** Linked list of active effects, walked and freed by fx_free_ship_explosions. [inf] Was Ghidra DAT_00210d88 (DOS 0x210d88). */
#define g_fx_list_a (DAT_00210d88)

/** Second linked list of effects freed by fx_free_tactics. [inf] Was Ghidra DAT_00210dac (DOS 0x210dac). */
#define g_fx_list_b (DAT_00210dac)

/** Table of animated explosion textures (T3DANIM*), picked at random for ship destruction. [inf] Was Ghidra DAT_00210d78 (DOS 0x210d78). */
#define g_explosion_anim_table (DAT_00210d78)

/** Non-zero while ship explosions need updating. [inf] Was Ghidra DAT_00167f90 (DOS 0x167f90). */
#define g_ship_explosion_active (DAT_00167f90)

/** Double divisor in the fx_update_self_destruct distance scale. [inf] Was Ghidra DAT_000f9af7 (DOS 0xf9af7). */
#define g_fx_scale_divisor (DAT_000f9af7)

/** Double threshold compared against the scaled value in fx_update_self_destruct. [inf] Was Ghidra DAT_000f9aff (DOS 0xf9aff). */
#define g_fx_threshold (DAT_000f9aff)

/** Float upper bound of effect band 1 (fx_update_self_destruct). [inf] Was Ghidra DAT_000f9b1d (DOS 0xf9b1d). */
#define g_fx_band1_hi (DAT_000f9b1d)

/** Float lower bound of effect band 1. [inf] Was Ghidra DAT_000f9b21 (DOS 0xf9b21). */
#define g_fx_band1_lo (DAT_000f9b21)

/** Float upper bound of effect band 2. [inf] Was Ghidra DAT_000f9b25 (DOS 0xf9b25). */
#define g_fx_band2_hi (DAT_000f9b25)

/** Float lower bound of effect band 2. [inf] Was Ghidra DAT_000f9b29 (DOS 0xf9b29). */
#define g_fx_band2_lo (DAT_000f9b29)

/** Float upper bound of effect band 3. [inf] Was Ghidra DAT_000f9b2d (DOS 0xf9b2d). */
#define g_fx_band3_hi (DAT_000f9b2d)

/** Float lower bound of effect band 3. [inf] Was Ghidra DAT_000f9b31 (DOS 0xf9b31). */
#define g_fx_band3_lo (DAT_000f9b31)
int model_release(...);
void fx_free_alert_levels(void);
void fx_free_ship_explosions(void);
void fx_detonation_countdown(int ship);
void fx_free_tactics(void);

int crt_sprintf(...);
int crt_itoa(...);
int model_load(...);
int model_flag_set(...);
int model_flag_clear(...);
int object_draw(...);
int vec_to_renderer(...);
int object_set_angles(...);
void fx_raise_shields_full(void);
void fx_load_explosions(void);
void fx_free_explosions(void);
void fx_free_damage_textures(int *dmg_tex, char verbose);
void fx_update_ship_explosions(void);
void fx_update_self_destruct(void);
void fx_morph_step(int ship, char reverse);
void units_control_audio(char *name, int a, int b, unsigned char c, int d);

#define DAT_001896a4 (*(int **)&DAT_001896a4)

/** @brief Frees the five alert level tables (level0.dat to level4.dat).
 *  @note DOS VA 0x7a497, 93 bytes. */
void fx_free_alert_levels(void)

{
  int local_14;
  
  for (local_14 = 0; local_14 < 5; local_14++) {
    if (*(int *)(&g_fx_texture_table + local_14 * 4) != 0) {
      resmgr_free(*(Menu **)(&g_fx_texture_table + local_14 * 4));
    }
    *(undefined4 *)(&g_fx_texture_table + local_14 * 4) = 0;
  }
  return;
}

enum {
  FX_TICKS_PER_SECOND      = 0x123, /**< game clock rate: 291 ticks/sec */
  FX_COUNTDOWN_WINDOW      = 0x24,  /**< announce only in first 36 ticks of each second */
  FX_SHIP_FLAG_DESTROYED   = 0x08
};
/** @brief Updates a ship's self-destruct / detonation timer: destroys the ship once
 *  @c ship+0x7a8 passes @c g_game_clock, or posts scanner warnings at 7, 5, 3, and 1 seconds.
 *  @param ship  pointer to the combat ship record (detonation tick at +0x7a8, flags at +0x2a,
 *               scanner label handle at +0x1c).
 *  @note [asm] DOS VA 0x7ca4d, 284 bytes. */
void fx_detonation_countdown(int ship)

{
  int ticks_remaining;
  int ship_label;

  if (*(int *)(ship + 0x7a8) < (int)g_game_clock) {
    *(byte *)(ship + 0x2a) |= FX_SHIP_FLAG_DESTROYED;
    fx_ship_destroyed(ship);
    return;
  }
  ticks_remaining = *(int *)(ship + 0x7a8) - g_game_clock;
  if (ticks_remaining % FX_TICKS_PER_SECOND > FX_COUNTDOWN_WINDOW) {
    return;
  }
  ship_label = *(int *)(ship + 0x1c);
  ticks_remaining = ticks_remaining / FX_TICKS_PER_SECOND;
  switch (ticks_remaining) {
  case 7:
    scanner_add_message(ship_label, "7 seconds until detonation");
    break;
  case 5:
    scanner_add_message(ship_label, "5 seconds until detonation");
    break;
  case 3:
    scanner_add_message(ship_label, "3 seconds until detonation");
    break;
  case 1:
    scanner_add_message(ship_label, "1 seconds until detonation");
    break;
  default:
    break;
  }
}

/** @brief Frees all running ship explosions.
 *  @note DOS VA 0x7c45d, 247 bytes. */
void fx_free_ship_explosions(void)

{
  int iVar1;
  Menu *local_18;
  int local_14;
  
  for (local_18 = (Menu *)(g_fx_list_a); local_18 != (Menu *)0x0;
      local_18 = *(Menu **)((int)&local_18->field5_0x6 + 2)) {
    iVar1 = *(int *)local_18;
    for (local_14 = 0; local_14 < 6; local_14++) {
      geoload_free_billboard(*(undefined4 *)(local_14 * 4 + iVar1 + 0x2e8),0);
      *(undefined4 *)(local_14 * 4 + iVar1 + 0x2e8) = 0;
      *(undefined4 *)(*(int *)(*(int *)(local_14 * 0x7c + iVar1 + 0x18) + 8) + 0xc) = 0;
      model_release(*(undefined4 *)(*(int *)(local_14 * 0x7c + iVar1 + 0x18) + 8));
      mem_free(*(undefined4 *)(local_14 * 0x7c + iVar1 + 0x18),"..\\space\\fx.cpp",0x411);
    }
    mem_free(iVar1,"..\\space\\fx.cpp",0x414);
  }
  lists_free(g_fx_list_a,0);
  g_fx_list_a = (undefined4)((Menu *)0x0);
  return;
}

/** @brief Runs fx_apply_damage_texture on every part of a ship's model.
 *  @note DOS VA 0x7cddc, 86 bytes. */
void fx_break_off_all_parts(int param_1)

{
  int iStack_18;
  int local_14;
  
  if (*(int *)(param_1 + 0x11c) != 0) {
    local_14 = **(int **)(param_1 + 0x11c);
    for (iStack_18 = 0; iStack_18 < local_14; iStack_18++) {
      fx_apply_damage_texture(param_1,iStack_18);
    }
  }
  return;
}

/** @brief Frees every ship's tactics and the script lists.
 *  @note DOS VA 0x7ce40, 228 bytes. */
void fx_free_tactics(void)

{
  uint local_14;
  
  for (local_14 = 0; local_14 < *(uint *)g_Combat_211380; local_14++) {
    if (*(int *)(&g_Combat_211380->field_0x10 + local_14 * 4) != 0) {
      if (*(int *)(*(int *)(&g_Combat_211380->field_0x10 + local_14 * 4) + 0x550) != 0) {
        tactics_free(*(undefined4 *)(*(int *)(&g_Combat_211380->field_0x10 + local_14 * 4) + 0x550)) ;
      }
      *(undefined4 *)(*(int *)(&g_Combat_211380->field_0x10 + local_14 * 4) + 0x550) = 0;
    }
  }
  exit_reset();
  if (g_fx_list_b != 0) {
    lists_free(g_fx_list_b,0);
  }
  if (g_tactics_scripts != 0) {
    lists_free(g_tactics_scripts,0);
  }
  g_tactics_scripts = (undefined4)((Menu *)0x0);
  g_fx_list_b = (undefined4)((Menu *)0x0);
  return;
}

/** @brief Changes to an alert level: loads its unit powers, plays its cue, raises shields for level 4 and lights its box. */
void fx_set_alert_level(int param_1)

{
  int iVar1;
  undefined1 *puVar2;
  int local_30;
  signed char local_2c [16];
  int local_1c;
  int local_18;
  signed char local_14 [4];
  
  if (param_1 >= 0 && param_1 <= 4) {
    if (g_player_ship != 0) {
      if (param_1 != g_space_fx_mode) {
      if (*(int *)(&g_fx_texture_table + param_1 * 4) != 0) {
        local_1c = *(int *)(&g_fx_texture_table + param_1 * 4);
      }
      else {
        crt_itoa(param_1,local_14,10);
        strcpy(local_2c,"level");
        strcat(local_2c,local_14);
        strcat(local_2c,".dat");
        *(undefined4 *)(&g_fx_texture_table + param_1 * 4) = resmgr_load(local_2c,(SCRIPT *)resource_size_unused());
        if (*(int *)(&g_fx_texture_table + param_1 * 4) == 0) {
          return;
        }
        local_1c = *(int *)(&g_fx_texture_table + param_1 * 4);
      }
      for (local_30 = 0; local_30 < *(int *)(g_player_ship + 0x24); local_30++) {
        local_18 = *(int *)(g_player_ship + 0x20) + local_30 * 0x9c;
        *(undefined4 *)(local_18 + 0x98) = *(undefined4 *)(local_30 * 4 + local_1c);
        *(undefined4 *)(local_18 + 0x90) = *(undefined4 *)(local_30 * 4 + local_1c);
      }
      switch(param_1) {
      case 0:
        sound_cue_play(0,0);
        break;
      case 1:
        sound_cue_play(1,0);
        break;
      case 2:
        sound_cue_play(2,0);
        break;
      case 3:
        sound_cue_play(3,0);
        break;
      case 4:
        fx_raise_shields_full();
        sound_cue_play(4,0);
        break;
      }
      if ((param_1 < 4)) {
        g_space_anim_b = 0;
        if ((*DAT_001896a4 == 0)) {
          iVar1 = *(int *)(DAT_001896a4[0x12] + 0xa4c);
          *(undefined1 *)(iVar1 + 1) = 0;
          if ((g_space_init_mode == 3) && (g_ui_mode == 7)) {
            panel_button_draw(iVar1);
          }
              }
      }
    }
    if (*DAT_001896a4 == 0) {
      for (local_30 = 0; local_30 < 5; local_30++) {
        puVar2 = *(undefined1 **)((local_30 + 0x23) * 0x54 + DAT_001896a4[0x12] + 0x20);
        *puVar2 = 0;
      }
      puVar2 = *(undefined1 **)((param_1 + 0x23) * 0x54 + DAT_001896a4[0x12] + 0x20);
      *puVar2 = 1;
      if ((g_space_init_mode == 3) && (g_ui_mode == 7)) {
        color_box_draw(puVar2);
      }
    }
    g_space_fx_mode = param_1;
    }
  }
  return;
}
#undef DAT_001896a4


#define DAT_001896a4 (*(int **)&DAT_001896a4)
/** @brief Same as fx_set_alert_level without the voice cue. */
void fx_set_alert_level_quiet(int param_1)

{
  undefined1 *puVar1;
  int local_30;
  signed char local_2c [16];
  int local_1c;
  int local_18;
  signed char local_14 [4];
  
  if (param_1 >= 0 && param_1 <= 4) {
    if (*(int *)(&g_fx_texture_table + param_1 * 4) != 0) {
      local_1c = *(int *)(&g_fx_texture_table + param_1 * 4);
    }
    else {
      crt_itoa(param_1,local_14,10);
      strcpy(local_2c,"level");
      strcat(local_2c,local_14);
      strcat(local_2c,".dat");
      *(undefined4 *)(&g_fx_texture_table + param_1 * 4) = resmgr_load(local_2c,(SCRIPT *)resource_size_unused());
      if (*(int *)(&g_fx_texture_table + param_1 * 4) == 0) {
        return;
      }
      local_1c = *(int *)(&g_fx_texture_table + param_1 * 4);
    }
    for (local_30 = 0; local_30 < *(int *)(g_player_ship + 0x24); local_30++) {
      local_18 = *(int *)(g_player_ship + 0x20) + local_30 * 0x9c;
      *(undefined4 *)(local_18 + 0x98) = *(undefined4 *)(local_30 * 4 + local_1c);
      *(undefined4 *)(local_18 + 0x90) = *(undefined4 *)(local_30 * 4 + local_1c);
    }
    if ((param_1 == 4) && (!(g_space_anim_b))) {
      fx_raise_shields_full();
    }
    if (*DAT_001896a4 == 0) {
      for (local_30 = 0; local_30 < 5; local_30++) {
        puVar1 = *(undefined1 **)((local_30 + 0x23) * 0x54 + DAT_001896a4[0x12] + 0x20);
        *puVar1 = 0;
      }
      puVar1 = *(undefined1 **)((param_1 + 0x23) * 0x54 + DAT_001896a4[0x12] + 0x20);
      *puVar1 = 1;
      if ((g_space_init_mode == 3) && (g_ui_mode == 7)) {
        color_box_draw(puVar1);
      }
    }
    g_space_fx_mode = param_1;
  }
  return;
}
#undef DAT_001896a4

/** @brief Loads the space background palette and copies the pixels into the rendering buffer.
 *  @note DOS VA 0x7a4f4, 108 bytes. */
void fx_load_space_background(const char *picture_name)
{
  Menu *picture;
  
  picture = (Menu *)resmgr_load(picture_name,(SCRIPT *)resource_size_unused());
  cpputils_set_palette(picture,0x80,0,(signed char)fractal_no_fade());
  memcpy(PTR_DAT_0010534c,&picture->field_0x300,0x4b000);
  resmgr_free(picture);
  return;
}

#define DAT_001896a4 (*(int **)&DAT_001896a4)
/** @brief Raises player ship shields to 100%, updates engineering shield units, and plays shield-up cues.
 *  @note [asm] DOS VA 0x7a560, 371 bytes. */
void fx_raise_shields_full(void)
{
  int ship;
  int btn;
  int unit;
  int idx;

  ship = g_player_ship;
  if (DAT_001896a4 != (int *)0 && *DAT_001896a4 == 0) {
    btn = *(int *)(DAT_001896a4[0x12] + 0xa4c);
    *(undefined1 *)(btn + 1) = 1;
    if (g_space_init_mode == 3 && g_ui_mode == 7) {
      panel_button_draw(btn);
    }
    if (g_ui_mode == 7) {
      scanner_add_message(2, "Shields raised to 100%");
    }
  }
  for (idx = 0; idx < *(int *)(ship + 0x24); idx++) {
    unit = *(int *)(ship + 0x20) + idx * 0x9c;
    if (*(int *)(unit + 0x20) == 7) {
      if (*(int *)(unit + 0x60) == 0) {
        if ((byte)g_space_init_flag_b == 0) {
          *(undefined4 *)(unit + 0x30) = *(undefined4 *)(unit + 0x38);
        }
        *(undefined4 *)(unit + 0x34) = *(undefined4 *)(unit + 0x38);
        *(undefined4 *)(unit + 0x98) = *(undefined4 *)(unit + 0x38);
        *(undefined4 *)(unit + 0x90) = 0;
        if (*(int *)(unit + 0x88) != 0) {
          **(undefined4 **)(unit + 0x88) = 100;
        }
      }
    }
  }
  if (!g_space_anim_b && (g_ui_mode == 7 || g_ui_mode == 9)) {
    audio_cue_schedule(0x18, 0x1b4, 0);
    audio_cue_schedule(0x60, 0x2d7, 0);
  }
  g_space_anim_b = 1;
  g_space_init_flag_b = 1;
}
#undef DAT_001896a4

/** @brief Starts an animated billboard explosion on a ship and triggers a random explosion sound.
 *  @note [asm] DOS VA 0x7a6e0, 326 bytes. */
void fx_explosion_start(int ship)
{
  char *snd_name;

  snd_name = "1_EXPLO.MAC";
  if (*(signed char *)(ship + 0x708) == (signed char)'\0') {
    *(byte *)(ship + 0x28) |= 8;
    *(byte *)(ship + 0x28) |= 0x10;
    *(int **)(*(int *)(ship + 0x704) + 0x30) = texture_anim_create(*(int **)(&g_explosion_anim_table + util_random_below(3) * 4), (size_t)"e->brd->txtr");
    if (*(int *)(*(int *)(ship + 0x704) + 0x30) == 0) {
      mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Could not create animated texture\n", "..\\space\\fx.cpp", 0xc3);
      *(undefined1 *)(ship + 0x708) = 0;
    } else {
      texture_bind_animation(*(undefined4 *)(*(int *)(ship + 0x704) + 0xb0), *(undefined4 *)(*(int *)(ship + 0x704) + 0x30), "BOOM.LBM");
      snd_name[0] = (char)util_random_below(4) + '0';
      units_control_audio(snd_name, 2, 8, (unsigned char)1, shiploop_get_dat_102ac4());
      *(float *)(*(int *)(ship + 0x704) + 4) = *(float *)(ship + 300);
      *(float *)(*(int *)(ship + 0x704) + 8) = *(float *)(ship + 0x130);
      *(float *)(*(int *)(ship + 0x704) + 0xc) = *(float *)(ship + 0x134);
      *(undefined1 *)(ship + 0x708) = 1;
    }
  }
}

/** @brief Advances a ship's billboard explosion animation, freeing it when complete.
 *  @note [asm] DOS VA 0x7a826, 283 bytes. */
void fx_explosion_step(int ship)
{
  if (*(int *)(*(int *)(ship + 0x704) + 0x30) == 0) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Explosion texture is NULL!\n", "..\\space\\fx.cpp", 0xdb);
    *(undefined1 *)(ship + 0x708) = 0;
  } else {
    if (texture_anim_step(*(undefined4 *)(*(int *)(ship + 0x704) + 0x30)) == 0) {
      texture_anim_free(*(undefined4 *)(*(int *)(ship + 0x704) + 0x30));
      *(undefined4 *)(*(int *)(ship + 0x704) + 0x30) = 0;
      *(undefined1 *)(ship + 0x708) = 0;
    } else {
      if (*(int *)(**(int **)(*(int *)(ship + 0x704) + 0x30) + 0xc) - 1 == *(int *)(*(int *)(*(int *)(ship + 0x704) + 0x30) + 0x14)) {
        if (*(int *)(ship + 0x11c) != 0) {
          fx_apply_damage_texture(ship, util_random_below(**(int **)(ship + 0x11c) - 1));
        }
      }
      texture_move_billboard(*(undefined4 *)(ship + 0x704));
      if (g_ui_mode == 7) {
        object_draw(*(undefined4 *)(*(int *)(ship + 0x704) + 0xb0));
      }
    }
  }
}

extern char * PTR_s___BOOM_SPR_00165874;
/** @brief Loads and decompresses the four explosion sprite animations into g_explosion_anim_table.
 *  @note [asm] DOS VA 0x7a941, 146 bytes. */
void fx_load_explosions(void)
{
  uint idx;

  for (idx = 0; idx < 4; idx++) {
    *(T3DANIM **)(&g_explosion_anim_table + idx * 4) = anim_load((&PTR_s___BOOM_SPR_00165874)[idx]);
    if (*(int *)(&g_explosion_anim_table + idx * 4) == 0) {
      mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Problem creating explosion animation.\n", "..\\space\\fx.cpp", 0x10c);
    }
    anim_decompress_frames(*(undefined4 *)(&g_explosion_anim_table + idx * 4), "EXPLODE");
  }
}

/** @brief Frees all active explosion debris and the four explosion sprite animations.
 *  @note [asm] DOS VA 0x7a9d3, 98 bytes. */
void fx_free_explosions(void)
{
  uint idx;

  fx_free_ship_explosions();
  for (idx = 0; idx < 4; idx++) {
    if (*(int *)(&g_explosion_anim_table + idx * 4) != 0) {
      anim_free(*(undefined4 *)(&g_explosion_anim_table + idx * 4));
    }
    *(undefined4 *)(&g_explosion_anim_table + idx * 4) = 0;
  }
}

/** @brief Loads a ship's damaged-hull materials. */
Damage * fx_load_damage_textures(undefined4 param_1)

{
  void *materials;
  Damage *local_2c;
  void *pvVar1;
  int local_1c;
  size_t local_18;
  int local_14;

  local_14 = 0;
  local_1c = sttng3d_file_handle_has(param_1,"rb");
  if (local_1c == 0) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n","No damage material file found.\n", "..\\space\\fx.cpp",0x13d);
    return 0;
  }
  else {
    local_2c = (Damage *)(mem_alloc(0x10,"Damage","..\\space\\fx.cpp",0x141));
    sttng3d_read(&local_18,4);
    pvVar1 = mem_alloc(local_18,"tmp","..\\space\\fx.cpp",0x145);
    if (pvVar1 == (void *)0x0) {
      mono_print("%s\n","Couldn\'t create buffer for material.\n");
      mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\fx.cpp",0x146);
      sttng_fatal_error(0,"Couldn\'t create buffer for material.\n",config_error_exit_code());
    }
    sttng3d_read(&local_14,4);
    sttng3d_read(&local_1c,2);
    sttng3d_seek(0x1e,0);
    sttng3d_read(pvVar1,local_18);
    sttng3d_close();
    materials = pvVar1;
    *(int *)local_2c = local_14;
    *(void **)&local_2c->field_0x4 = mem_alloc(local_14 << 2,"GoodTxt","..\\space\\fx.cpp",0x157);
    *(void **)&local_2c->field_0x8 = mem_alloc(local_14 << 2,"BadTxt","..\\space\\fx.cpp",0x158);
    *(void **)&local_2c->field_0xc = mem_alloc(local_14 << 2,"TxtPtr","..\\space\\fx.cpp",0x159);
    for (local_1c = 0; local_1c < local_14; local_1c++) {
      if (*(signed char *)((int)materials + local_1c * 0x24 + 0x10) != (signed char)'\0') {
        *(undefined4 **)(*(int *)&local_2c->field_0x4 + local_1c * 4) = texture_load_file((char *)((int)materials + local_1c * 0x24 + 0x10));
        *(undefined4 *)(*(int *)&local_2c->field_0x8 + local_1c * 4) = 0;
        *(undefined4 *)(*(int *)&local_2c->field_0xc + local_1c * 4) = 0;
        mono_print("Texture info:   %d\n", **(undefined4 **)(*(int *)&local_2c->field_0x4 + local_1c * 4));
      }
      else {
        *(undefined4 *)(*(int *)&local_2c->field_0x4 + local_1c * 4) = 0;
        *(undefined4 *)(*(int *)&local_2c->field_0x8 + local_1c * 4) = 0;
        *(undefined4 *)(*(int *)&local_2c->field_0xc + local_1c * 4) = 0;
      }
    }
    mem_free(pvVar1,"..\\space\\fx.cpp",0x16d);
    dbgmenu_tools_memory_sanity_check();
  }
  return local_2c;
}

struct FxMaterialPart {
  byte reserved_00[4];
  undefined4 cloak_level;
  byte reserved_08[0x1c];
};

/** @brief Restores original ship textures and resets material cloak levels to 0.
 *  @note [asm] Mac TrekGame.ppc: 0x140e28; DOS VA 0x7acea, 223 bytes. */
void fx_restore_textures(int ship)
{
  int *dmg_tex;
  FxMaterialPart *mat;
  int idx;

  if (*(int *)(ship + 0x11c) != 0) {
    dmg_tex = *(int **)(ship + 0x11c);
    for (idx = 0; idx < *dmg_tex; idx++) {
      if (*(int *)(dmg_tex[2] + idx * 4) != 0 && *(int *)(dmg_tex[3] + idx * 4) != 0) {
        **(undefined4 **)(dmg_tex[3] + idx * 4) = ((undefined4 **)dmg_tex)[2][idx];
      }
    }
  }
  mat = *(FxMaterialPart **)(*(int *)(*(int *)(*(int *)(ship + 0xc4) + 0x18) + 8) + 0xc);
  for (idx = 0; idx < *(int *)(ship + 0x118); idx++) {
    if (mat != (FxMaterialPart *)0) {
      mat->cloak_level = 0;
    }
    mat++;
  }
}

/** @brief Applies damaged ship textures and current ship cloak level to all mesh materials.
 *  @note [asm] DOS VA 0x7adc9, 317 bytes. */
void fx_apply_damage_textures(int ship)
{
  FxMaterialPart *mat;
  int *dmg_tex;
  int idx;

  if (*(int *)(ship + 0x11c) != 0) {
    dmg_tex = *(int **)(ship + 0x11c);
    for (idx = 0; idx < *dmg_tex; idx++) {
      if (*(int *)(dmg_tex[1] + idx * 4) != 0 && *(int *)(dmg_tex[3] + idx * 4) != 0) {
        **(undefined4 **)(dmg_tex[3] + idx * 4) = ((undefined4 **)dmg_tex)[1][idx];
      }
    }
  }
  if (*(int *)(ship + 0x110) != 0) {
    mat = *(FxMaterialPart **)(*(int *)(*(int *)(*(int *)(ship + 0xc4) + 0x18) + 8) + 0xc);
    if (mat == (FxMaterialPart *)0) {
      mono_print("%s\n", "No material.");
      mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\space\\fx.cpp", 0x1a8);
      sttng_fatal_error(0, "No material.", config_error_exit_code());
    }
    for (idx = 0; idx < *(int *)(ship + 0x118); idx++) {
      if (mat != (FxMaterialPart *)0) {
        mat->cloak_level = *(undefined4 *)(ship + 0x110);
      }
      mat++;
    }
  }
}

/** @brief Restores swapped textures and frees a ship's damage-texture descriptor.
 *  @note [asm] DOS VA 0x7af06, 298 bytes. */
void fx_free_damage_textures(int *dmg_tex, char verbose)
{
  int idx;

  if (dmg_tex != (int *)0) {
    if (verbose) {
      mono_print("Skipping instanced textures\n");
    }
    for (idx = 0; idx < *dmg_tex; idx++) {
      if (*(int *)(dmg_tex[2] + idx * 4) != 0 && *(int *)(dmg_tex[3] + idx * 4) != 0) {
        **(undefined4 **)(dmg_tex[3] + idx * 4) = ((undefined4 **)dmg_tex)[2][idx];
      }
      if (*(int *)(dmg_tex[1] + idx * 4) != 0) {
        texture_free(*(undefined4 *)(dmg_tex[1] + idx * 4));
      }
    }
    mem_free(dmg_tex[1], "..\\space\\fx.cpp", 0x1c9);
    mem_free(dmg_tex[2], "..\\space\\fx.cpp", 0x1ca);
    mem_free(dmg_tex[3], "..\\space\\fx.cpp", 0x1cb);
    mem_free(dmg_tex, "..\\space\\fx.cpp", 0x1cc);
  }
}

/** @brief Swaps a damaged texture onto a ship's material slot by index.
 *  @note [asm] DOS VA 0x7b030, 407 bytes. */
void fx_apply_damage_texture(int ship, int tex_idx)
{
  int mat;
  int *dmg_tex;

  mat = 0;
  if (((*(unsigned *)(ship + 0x29) & 8) == 0) ? 1 : 0) {
    return;
  }
  dmg_tex = *(int **)(ship + 0x11c);
  if (dmg_tex == (int *)0) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "No damage texture available.\n", "..\\space\\fx.cpp", 0x1df);
  } else if (tex_idx >= *dmg_tex) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Invalid texture id for swap.\n", "..\\space\\fx.cpp", 0x1e5);
  } else {
    mat = *(int *)(*(int *)(*(int *)(*(int *)(ship + 0xc4) + 0x18) + 8) + 0xc);
    if (mat == 0) {
      mono_print("%s\n", "No material.");
      mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\space\\fx.cpp", 0x1eb);
      sttng_fatal_error(0, "No material.", config_error_exit_code());
    }
    if (*(int *)(dmg_tex[1] + tex_idx * 4) != 0) {
      if (*(int *)(dmg_tex[2] + tex_idx * 4) == 0) {
        *(undefined4 *)(dmg_tex[2] + tex_idx * 4) = *(undefined4 *)(tex_idx * 0x24 + mat + 0xc);
        *(undefined4 *)(tex_idx * 0x24 + mat + 0xc) = *(undefined4 *)(dmg_tex[1] + tex_idx * 4);
        *(int *)(dmg_tex[3] + tex_idx * 4) = mat + tex_idx * 0x24 + 0xc;
        dbgmenu_tools_memory_sanity_check();
        mono_print("Swapped %s\n", tex_idx * 0x24 + mat + 0x10);
      }
    }
  }
}

extern const char *ship_debris_prefixes[]; /* DOS 0x165840 */
/** Ship debris mesh and the sprite that owns its rendered parts. */
struct ExplosionPart {
  char reserved_00[0x18];
  int sprite;
  char reserved_1c[0x60];
};

/** Animation state for each particle billboard used by an explosion. */
struct ExplosionBillboard {
  unsigned char reserved_00;
  bool visible;
  char reserved_02[2];
  float position[3];
  char reserved_10[0x18];
  int appear_tick;
  char reserved_2c[4];
  int animation;
  char reserved_34[0x7c];
  int model;
};

/** Six moving debris fragments and their timers, models, and owner. */
struct ShipExplosion {
  ExplosionPart parts[6];
  ExplosionBillboard *billboards[6];
  float positions[6][3];
  float velocities[6][3];
  int rotations[6][3];
  int spin[6][3];
  unsigned int fade_count;
  int fade_tick;
  int expire_tick;
  char *ship;
};

/** Linked-list entry for an active ship explosion. */
struct ShipExplosionNode {
  ShipExplosion *effect;
  ShipExplosionNode *previous;
  ShipExplosionNode *next;
};

/** Script context sent with a ship's destruction condition and result. */
struct DestructionScriptEvent {
  unsigned char kind;
  unsigned char reserved[3];
  int ship_object;
  int source;
  int value;
  int target;
  int timer;
};

/** Debris setup, scripted destruction, and shield damage for one destroyed ship. */

/** One entry of a ship's fading material list. */
struct FadeMaterial { int unknown_00; int level; char unknown_08[0x1c]; };

typedef char CheckShipExplosionSize[sizeof(ShipExplosion) == 0x430 ? 1 : -1];

extern ShipExplosionNode *active_ship_explosions; /* DOS 0x210d88 */
extern const float debris_inherited_speed;        /* DOS 0xf9a82 */
extern const double debris_velocity_offset;      /* DOS 0xf9a86 */
extern unsigned int destruction_event_state;      /* DOS 0x211581 */
void *mem_alloc(size_t size, const char *tag, const char *file, int line);


struct FxMesh { byte unknown_00[0xc]; struct FadeMaterial *materials; };
struct FxModelNode { byte unknown_00[4]; unsigned int owner; FxMesh *mesh; };
struct FxModel { byte unknown_00[0x18]; FxModelNode *node; };
struct FxShipSystems { byte unknown_00[0xc0]; int event_state[2]; unsigned int events_seen; /* +0xc8 bit per script event */ };
/** A ship of the battle, as far as its destruction needs it. */
struct FxShip {
  byte unknown_000[0x18];
  signed char ship_class;        /**< +0x18 2 = the Enterprise's class, 9 = its saucer section [inf] */
  byte unknown_019[3];
  int name;                      /**< +0x1c */
  int units;                     /**< +0x20 */
  int destroyed;                 /**< +0x24 */
  unsigned int flags;            /**< +0x28 0x80 = already blown up */
  float size;                    /**< +0x2c */
  byte unknown_030[0x94];
  FxModel *model;                /**< +0xc4 */
  unsigned int view_flags;       /**< +0xc8 */
  char *object;                  /**< +0xcc the story object, 0 if none */
  int *scripts[16];              /**< +0xd0 by event; 11 = destroyed */
  int fading;                    /**< +0x110 */
  int unknown_114;
  int material_count;            /**< +0x118 */
  byte unknown_11c[0x10];
  float position[3];             /**< +0x12c */
  float velocity[3];             /**< +0x138 */
  byte unknown_144[0xc];
  int rotation[3];               /**< +0x150 */
  byte unknown_15c[0x3ec];
  FxShip *target;                /**< +0x548 */
  byte unknown_54c[0x18];
  FxShipSystems *systems;        /**< +0x564 */
  byte unknown_568[0x240];
  int explode_tick;              /**< +0x7a8 */
  byte unknown_7ac[0x18];
  int cutscene_tick;             /**< +0x7c4 */
};

/** Runs destruction scripts and starts timed debris and shockwave effects.
 *  @note DOS VA 0x7b1c7, 3023 bytes.
 */
void fx_ship_destroyed(FxShip *ship)
{
  char debris_file[16];
  char debris_prefix[12];
  char fragment_suffix[8];
  int piece;
  char fragment_digit;
  char delayed_for_cutscene;
  float model_scale;
  ShipExplosion *effect;
  undefined4 *mesh_resource;
  undefined4 *mesh_info;
  FadeMaterial *material;
  unsigned int mesh_owner;

  void sound_cue_play(int cue, unsigned char channel);
  float vec_distance(float *position, float *target);
  fragment_digit = '1';
  delayed_for_cutscene = '\0';
  model_scale = 0.0;
  material = 0;
  if (ship != 0 && !(ship->flags & 0x80 ? 1 : 0) && ship->destroyed == 0) {
    camera_cut_to(ship,0xc);
    if (ship->fading != 0) {
      material = ship->model->node->mesh->materials;
      for (piece = 0; piece < ship->material_count; piece++) {
        if (material != 0) {
          material->level = 0;
        }
        material++;
      }
      ship->fading = 0;
    }
    if (ship->ship_class == 2) {
      if (ship->target != 0 && ((ship->flags & 0x80) == 0 ? 1 : 0)) {
        ai_run_battle_script(ship->target,7);
      }
      for (piece = 0; piece < *(uint *)g_Combat_211380; piece++) {
        FxShip *current_ship = (FxShip *)g_combat->ships[piece];
        if (current_ship->ship_class == 9) {
          fx_morph_step((int)current_ship,(char)1);
        }
      }
    }
    else {
      unsigned int script_result;
      unsigned int event_index;
      int event_flags;
      unsigned int event_bit;
      DestructionScriptEvent event;
      int *destroyed_script;

      script_result = 0;
      event_index = 0xb;
      if ((ship->object != 0) && (ship->scripts[event_index] != 0)) {
        event_flags = (int)ship->systems + 0xc0;
        event_bit = 1U << event_index;
        if ((*(uint *)(event_flags + 8) & event_bit) == 0) {
          *(uint *)(event_flags + 8) |= event_bit;
          event.kind = 2;
          event.ship_object = (int)ship->object;
          event.source = 0xffffffff;
          event.value = 0;
          event.target = 0xffffffff;
          event.timer = 0xffffffff;
          destroyed_script = ship->scripts[event_index];
          if (*destroyed_script != 0) {
            script_result |= result_check_condition(&event,*destroyed_script);
            if ((script_result & 0xffff5fff) == 0) {
              screen_run_entry_results(&event,destroyed_script[1]);
            }
          }
          else {
            screen_run_entry_results(&event,destroyed_script[1]);
          }
          if ((int)destruction_event_state >> 24 == 7) {
            delayed_for_cutscene = '\x01';
          }
          ai_handle_pending_screen();
          if (((*(unsigned int *)(*(int *)(*(int *)&g_Combat_211380->field_0xc + 0xcc) + 4) & 0x20) == 0 ? 1 : 0) &&
            ((*(unsigned *)(*(int *)&g_Combat_211380->field_0xc + 0x28) & 0x80) == 0 ? 1 : 0) && ship->explode_tick == 0) {
            camera_cut_to(ship,0xc);
            ship->explode_tick = g_game_clock + 0xb5e;
            return;
          }
          if (delayed_for_cutscene && ship->cutscene_tick == 0) {
            camera_cut_to(ship,0xc);
            ship->cutscene_tick = g_game_clock + 0x5af;
            return;
          }
        }
      }
    }
    if (*(unsigned *)((char *)&ship->flags + 1) & 0x10 ? 1 : 0) {
      strcpy(debris_prefix,ship_debris_prefixes[ship->ship_class]);
    }
    else {
      strcpy(debris_prefix,"generic");
      model_scale = ship->size / *(float *)(*(int *)&g_Combat_211380->field_0xc + 0x2c);
    }
    strcpy(fragment_suffix,".pc1");
    effect = (ShipExplosion *)mem_alloc(sizeof(ShipExplosion),"Debris","..\\space\\fx.cpp",0x29d);
    camera_request(ship,2,ship->view_flags | 0x40000);
    ship->destroyed = 1;
    if (ship->object != 0) {
      *(byte *)(ship->object + 4) &= 0xdf;
      *(undefined4 *)(ship->object + 0x104) = 2;
    }
    fx_explosion_start(ship);
    sound_cue_play(0x70,1);
    mesh_owner = ship->model->node->owner;
    for (piece = 0; piece < 6; piece++) {
      fragment_suffix[3] = fragment_digit + (signed char)piece;
      strcpy(debris_file,debris_prefix);
      strcat(debris_file,fragment_suffix);
      mesh_resource = (undefined4 *)(model_load(debris_file));
      if (mesh_resource == 0) {
        strcpy(debris_prefix,"DAMAGE");
        strcpy(debris_file,"DAMAGE");
        strcat(debris_file,".pcn");
        mesh_resource = (undefined4 *)(model_load(debris_file));
        if (mesh_resource == 0) {
          mono_print("%s\n","No default damage file.");
          mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\fx.cpp",0x2c1);
          sttng_fatal_error(0,"No default damage file.",config_error_exit_code());
        }
      }
      mesh_info = (undefined4 *)mem_alloc(0x68,"OBJLIST","..\\space\\fx.cpp",0x2c4);
      *mesh_info = 0x5b8d8;
      mesh_info[1] = mesh_owner;
      mesh_info[2] = (undefined4)(mesh_resource);
      mesh_info[0xd] = 0;
      mesh_info[0xe] = 0;
      mesh_info[0xf] = (undefined4)(mesh_resource);
      effect->parts[piece].sprite = (int)mesh_info;
      if (ship->model->node->mesh->materials != 0) {
        ((FxModelNode *)effect->parts[piece].sprite)->mesh->materials =
           ship->model->node->mesh->materials;
      }
      else {
        mono_print("%s\n","No material.");
        mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\fx.cpp",0x2d7);
        sttng_fatal_error(0,"No material.",config_error_exit_code());
      }
      effect->spin[piece][0] = util_random_below(0xa80) - 0x564;
      effect->spin[piece][1] = util_random_below(0xa80) - 0x564;
      effect->spin[piece][2] = util_random_below(0xa80) - 0x564;
      effect->rotations[piece][0] = ship->rotation[0];
      effect->rotations[piece][1] = ship->rotation[1];
      effect->rotations[piece][2] = ship->rotation[2];
      effect->positions[piece][0] = ship->position[0];
      effect->positions[piece][1] = ship->position[1];
      effect->positions[piece][2] = ship->position[2];
      effect->velocities[piece][0] = ship->velocity[0] * debris_inherited_speed + ((float)(int)util_random_below(500) - 250.0);
      effect->velocities[piece][1] = ship->velocity[1] * debris_inherited_speed + ((float)(int)util_random_below(500) - 250.0);
      effect->velocities[piece][2] = ship->velocity[2] * debris_inherited_speed + ((float)(int)util_random_below(500) - 250.0);
      vec_to_renderer(&effect->parts[piece],ship->position);
      object_set_angles(&effect->parts[piece], effect->rotations[piece][0], effect->rotations[piece][1], effect->rotations[piece][2]);
      if (*(unsigned int *)&model_scale & 0x7fffffff) {
        menu_scale_model((int)&effect->parts[piece],model_scale);
      }
      if (g_ui_mode == 7) {
        object_draw(&effect->parts[piece]);
      }
      effect->billboards[piece] = (ExplosionBillboard *)geoload_base_name("bboard");
      effect->billboards[piece]->animation = (int)texture_anim_create(*(int **)(&g_explosion_anim_table + util_random_below(3) * 4),(size_t)"dbrs->txt");
      effect->billboards[piece]->visible = 0;
      effect->billboards[piece]->appear_tick = util_random_below(0x246) + g_game_clock;
      texture_bind_animation(effect->billboards[piece]->model, effect->billboards[piece]->animation,"BOOM.LBM");
      effect->billboards[piece]->position[0] =
         effect->positions[piece][0];
      effect->billboards[piece]->position[1] =
         effect->positions[piece][1];
      effect->billboards[piece]->position[2] =
         effect->positions[piece][2];
    }
    effect->fade_tick = g_game_clock + 0x246;
    effect->expire_tick = g_game_clock + 0xb5e;
    effect->fade_count = ship->material_count;
    effect->ship = (char *)ship;
    active_ship_explosions = (ShipExplosionNode *)lists_push_front(active_ship_explosions,effect);
    audio_cue_schedule(0x6c,0x246,0);
    audio_cue_schedule(0x6d,0x369,0);
    audio_cue_schedule(0x6e,0x48c,1);
    audio_cue_schedule(0x6f,0x5af,0);
    ship->flags |= 0x80;
    if (*(unsigned int *)((char *)&ship->flags + 2) & 8 ? 1 : 0) {
      if (ship->target != 0) {
        unsigned int target_systems;
        int shield_index;
        int distance;
        int shield_damage;

        target_systems = (unsigned int)ship->target->systems;
        shield_index = texture_ship_side_of_point(ship,ship->target->position);
        if (ship->target->ship_class != 2) {
          if (shield_index == 6) {
            shield_index = 5;
          }
          else if (shield_index == 7) {
            shield_index = 1;
          }
        }
        distance = (int)vec_distance(ship->position,ship->target->position);
        distance >>= 1;
        shield_damage = weapons_beam_damage(distance,ship_total_power_percent(ship->systems) << 6);
        damage_apply_beam_hit(target_systems,shield_index,shield_damage);
        damage_apply_beam_hit(target_systems,shield_index,shield_damage);
        damage_apply_beam_hit(target_systems,shield_index,shield_damage);
      }
    }
    scanner_add_message(ship->name,"SHIP DESTROYED");
    scanner_set_flag(ship->name);
  }
}

/** Ship-removal notification passed to the AI event handler. */
struct ExplosionRemovalEvent {
  char kind;
  char reserved_01[3];
  int ship;
  int source;
  int value;
  int target;
  int timer;
};

/** Per-update storage for timed fade, rotation, and the removal notification. */

extern float ship_explosion_step;                  /* DOS 0x210e00 */
extern int ship_explosion_tick;                    /* DOS 0x159554 */

/** Advance debris and fire effects, then retire expired ships from combat.
 *  @note DOS VA 0x7bd96, 1735 bytes. */
void fx_update_ship_explosions(void)
{
  void sound_cue_play(int cue, unsigned char channel);
  FadeMaterial *fade_mesh;
  ShipExplosionNode *node;
  ShipExplosion *effect;
  unsigned int piece;

  fade_mesh = 0;
  node = active_ship_explosions;
  for (; node != 0; node = node->next) {
update_effect:
      effect = node->effect;
      /* Move and rotate each fragment, then update its timed billboard. */
      for (piece = 0; piece < 6; piece++) {
        effect->rotations[piece][0] += (int)((float)effect->spin[piece][0] * ship_explosion_step);
        effect->rotations[piece][1] += (int)((float)effect->spin[piece][1] * ship_explosion_step);
        effect->rotations[piece][2] += (int)((float)effect->spin[piece][2] * ship_explosion_step);
        effect->positions[piece][0] += ship_explosion_step * effect->velocities[piece][0];
        effect->positions[piece][1] += ship_explosion_step * effect->velocities[piece][1];
        effect->positions[piece][2] += ship_explosion_step * effect->velocities[piece][2];
        vec_to_renderer(&effect->parts[piece],effect->positions[piece] );
        object_set_angles(&effect->parts[piece], effect->rotations[piece][0], effect->rotations[piece][1], effect->rotations[piece][2]);
        if (g_ui_mode == 7) {
          object_draw(&effect->parts[piece]);
        }
        if (effect->billboards[piece]->visible) {
          if (!effect->billboards[piece]->animation) continue;
          { if (!texture_anim_step(effect->billboards[piece]->animation)) {
              texture_anim_free(effect->billboards[piece]->animation);
              effect->billboards[piece]->animation = 0;
            }
            else {
              effect->billboards[piece]->position[0] = effect->positions[piece][0];
              effect->billboards[piece]->position[1] = effect->positions[piece][1];
              effect->billboards[piece]->position[2] = effect->positions[piece][2];
              texture_move_billboard(effect->billboards[piece]);
              if (g_ui_mode == 7) {
                object_draw(effect->billboards[piece]->model);
              }
            }
          }
        }
        else if (effect->billboards[piece]->appear_tick < ship_explosion_tick) {
          effect->billboards[piece]->visible = true;
          audio_cue_schedule(0x6e,0x48,(char)1);
        }
      }
      if ((effect->fade_tick < ship_explosion_tick)) {
        fade_mesh = (FadeMaterial *)*(int *)(*(int *)(effect->parts[0].sprite + 8) + 0xc);
        if ((fade_mesh != 0)) {
          for (piece = 0; piece < effect->fade_count; piece++) {
            if (((fade_mesh != 0) && (fade_mesh->level < 0x3dde))) {
              fade_mesh->level += 0x222;
            }
            else {
              fade_mesh->level = 0x4000;
            }
            fade_mesh++;
          }
        }
      }
      /* Retire parts once their effect expires, then notify targeting and AI. */
      if (effect->expire_tick < ship_explosion_tick) {
      unsigned int preserve_model;
      int ship_role;

      ship_role = *(int *)(effect->ship + 0x15) >> 0x18;
      preserve_model = geoload_type_has_several(ship_role) & 0xff;
      if (((ship_role == 5) || (ship_role == 4)) || (ship_role == 8)) {
        ship_role = 5;
      }
      for (piece = 0; piece < 6; piece++) {
        geoload_free_billboard(effect->billboards[piece],preserve_model);
        effect->billboards[piece] = 0;
        if (preserve_model == 0) {
          *(undefined4 *)(*(int *)(effect->parts[piece].sprite + 8) + 0xc) = 0;
          model_release(*(undefined4 *)(effect->parts[piece].sprite + 8));
        }
        mem_free(effect->parts[piece].sprite,"..\\space\\fx.cpp",0x3a1);
      }
      if (*(char **)&g_Combat_211380->field_0x4 == effect->ship) {
        geoload_cycle_target(1);
      }
      if (*(int *)g_Combat_211380 == 1) {
        *(undefined4 *)&g_Combat_211380->field_0x4 = 0;
        *(undefined4 *)(*(int *)(DAT_001896a4 + 0x98) + 0x30) = 0;
        *(undefined4 *)(*(int *)(DAT_001896a4 + 0x98) + 0x34) = 0;
        g_flight_flag_c = 1;
      }
      switch (effect->ship[0x18]) {
      case 0:
        if (!!(g_ship_explosion_active)) {
          sound_cue_play(0x50,(unsigned char)1);
        }
        break;
      case 1:
        sound_cue_play(0x54,(unsigned char)1);
        break;
      case 3:
      case 9:
        sound_cue_play(0x53,(unsigned char)1);
        break;
      case 4:
        if (!!(g_ship_explosion_active)) {
          sound_cue_play(0x4f,(unsigned char)1);
        }
        break;
      case 5:
        sound_cue_play(0x51,(unsigned char)1);
        break;
      case 7:
        sound_cue_play(0x52,(unsigned char)1);
        break;
      default:
        break;
      }
      if ((*(int *)(effect->ship + 0xcc) != 0) && (*(int *)(*(int *)(effect->ship + 0xcc) + 0x44) != 0)) {
        ExplosionRemovalEvent removal;

        removal.kind = 6;
        removal.ship = *(undefined4 *)(effect->ship + 0xcc);
        removal.source = 0xffffffff;
        removal.value = 0;
        removal.target = 0xffffffff;
        removal.timer = 0xffffffff;
        ai_run_destroyed_script(&removal);
      }
      geoload_remove_ship(effect->ship);
      effect->ship = 0;
      if (ship_role == 2) {
        sounds_fade(2,3);
        *(undefined4 *)&g_Combat_211380->field_0xc = 0;
        g_space_mode = 0x1fe;
        g_reactor_warning_active = 1;
      }
      node = node->next;
      active_ship_explosions = (ShipExplosionNode *)lists_remove(active_ship_explosions, effect);
      mem_free(effect,"..\\space\\fx.cpp",0x3f1);
      if (node != 0) goto update_effect;
      return;
      }
  }
}

/** @brief Begins cloaking a ship if it has a cloaking device and is not yet fully cloaked.
 *  @note [asm] DOS VA 0x7c554, 91 bytes. */
void fx_cloak_begin(int ship)
{
  if (*(int *)(ship + 0x110) != 0x4000) {
    if (((*(unsigned *)(ship + 0x29) & 0x20) != 0) ? 1 : 0) {
      *(undefined4 *)(ship + 0x114) = 0x444;
      sound_cue_play(0x3e, 0);
    }
  }
}

/** @brief Begins decloaking a ship and clears its cloak-expiration timer.
 *  @note [asm] DOS VA 0x7c5af, 101 bytes. */
void fx_decloak_begin(int ship)
{
  if (*(int *)(ship + 0x110) != 0) {
    if (((*(unsigned *)(ship + 0x29) & 0x20) != 0) ? 1 : 0) {
      *(undefined4 *)(ship + 0x114) = 0xfffffbbc;
      sound_cue_play(0x3f, 0);
    }
    *(undefined4 *)(ship + 0x7c0) = 0;
  }
}

/** The cloak level stored in each ship mesh part. */
struct CloakMeshPart {
  byte reserved_00[4];
  undefined4 cloak_level;
  byte reserved_08[0x1c];
};

/** @brief Advances the ship cloak transition and updates its mesh parts.
 *  @note DOS VA 0x7c614, 263 bytes. */
void fx_update_cloak(int ship)
{
  int part_index;
  CloakMeshPart *part;

  part = 0;
  
  *(int *)(ship + 0x110) += *(int *)(ship + 0x114);
  if (*(int *)(ship + 0x110) >= 0x4000) {
    *(undefined4 *)(ship + 0x114) = 0;
    *(undefined4 *)(ship + 0x110) = 0x4000;
    *(int *)(ship + 0x7c0) = g_game_clock + 0x16bc;
  }
  if (*(int *)(ship + 0x110) <= 0) {
    *(undefined4 *)(ship + 0x114) = 0;
    *(undefined4 *)(ship + 0x110) = 0;
    *(undefined4 *)(ship + 0x7c0) = 0;
    camera_bind_scanner_ship(ship);
    anim_select_target(*(undefined4 *)&g_Combat_211380->field_0xc);
  }
  part = *(CloakMeshPart **)(*(int *)(*(int *)(*(int *)(ship + 0xc4) + 0x18) + 8) + 0xc);
  for (part_index = 0; part_index < *(int *)(ship + 0x118); part_index++) {
    if (part != 0) {
      part->cloak_level = *(undefined4 *)(ship + 0x110);
    }
    part++;
  }
  return;
}

/** @brief Sets the ship's cloak level and applies it to each mesh part.
 *  @note DOS VA 0x7c71b, 112 bytes. */
void fx_set_cloak_level(int ship, undefined4 cloak_level)
{
  int part_index;
  CloakMeshPart *part;

  part = 0;
  part = *(CloakMeshPart **)(*(int *)(*(int *)(*(int *)(ship + 0xc4) + 0x18) + 8) + 0xc);
  for (part_index = 0; part_index < *(int *)(ship + 0x118); part_index++) {
    if (part != 0) {
      part->cloak_level = cloak_level;
    }
    part++;
  }
  *(undefined4 *)(ship + 0x110) = cloak_level;
}

/** @brief Forces a ship to decloak and drains its shields once its cloak timer expires.
 *  @note [asm] DOS VA 0x7c78b, 169 bytes. */
void fx_cloak_expire(int ship)
{
  int eng;
  int unit;
  uint idx;

  if (*(int *)(ship + 0x7c0) <= (int)g_game_clock) {
    fx_decloak_begin(ship);
    eng = *(int *)(ship + 0x564);
    for (idx = 0; idx < *(uint *)(eng + 0x24); idx++) {
      unit = *(int *)(eng + 0x20) + idx * 0x9c;
      if (*(int *)(unit + 0x20) == 7) {
        do {
          *(uint *)(unit + 0x30) = util_random_below(0x14);
          ++idx;
          unit = *(int *)(eng + 0x20) + idx * 0x9c;
        } while (*(int *)(unit + 0x20) == 7);
        return;
      }
    }
  }
}

/** @brief Updates the self-destruct digital countdown timer display and triggers warnings/detonation.
 *  @note [asm] DOS VA 0x7c834, 537 bytes. */
void fx_update_self_destruct(void)
{
  signed char digits[12];
  int idx;
  float secs;

  secs = (float)(int)(g_countdown_deadline - g_game_clock);
  secs = secs / *(double *)&g_fx_scale_divisor;
  if (secs >= *(double *)&g_fx_threshold) {
    crt_sprintf(digits, "%03.05f", (double)secs);
  } else {
    crt_sprintf(digits, "0%02.05f", (double)secs);
  }
  if ((int)g_game_clock > (int)g_countdown_deadline) {
    *(byte *)(*(int *)&g_Combat_211380->field_0xc + 0x2a) |= 8;
    fx_ship_destroyed(*(undefined4 *)&g_Combat_211380->field_0xc);
    g_countdown_deadline = 0;
    crt_sprintf(digits, "%08d", 0);
  }
  if (secs < (*(float *)&g_fx_band1_hi) && secs > (*(float *)&g_fx_band1_lo)) {
    audio_cue_schedule(0x58, 0x123, 0);
  }
  if (secs < (*(float *)&g_fx_band2_hi) && secs > (*(float *)&g_fx_band2_lo)) {
    sound_cue_play(0x57, 0);
  }
  if (secs < (*(float *)&g_fx_band3_hi) && secs > (*(float *)&g_fx_band3_lo)) {
    sound_cue_play(0x59, 0);
  }
  if (g_space_init_mode == 3 && g_ui_mode == 7) {
    for (idx = 0; idx < 8; idx++) {
      digits[idx] -= '0';
      if (digits[idx] >= 0 && digits[idx] <= 9) {
        screen_draw_image_clipped(idx * 0xe + 0x96, 0x1b7, *(undefined4 *)(*(int *)(DAT_001896a4 + 0xc) + digits[idx] * 4 + 0x1cc));
      } else {
        screen_draw_image_clipped(idx * 0xe + 0x96, 0x1b7, *(undefined4 *)(*(int *)(DAT_001896a4 + 0xc) + 0x200));
      }
    }
    screen_mark_dirty(0x91, 0x1aa, 0xff, 0x1be);
  }
}

/** @brief Steps a ship's multi-part animated sub-mesh (e.g., morphing/opening hull) forward or backward.
 *  @note [asm] DOS VA 0x7cb69, 505 bytes. */
void fx_morph_step(int ship, char reverse)
{
  int idx;
  int base;

  if (*(int *)(ship + 0x110) == 0) {
    if (*(int *)(ship + 0x7e4) < 0 || *(int *)(ship + 0x7e4) > 6) {
      *(undefined4 *)(ship + 0x7e4) = 0;
    }
    if (*(int *)(ship + 0x7e8) <= (int)g_game_clock) {
      camera_cut_to(ship, 0xc);
      *(int *)(ship + 0x7e8) = ((int)g_game_clock + 0x91) >> 1;
      if ((byte)reverse == 0) {
        if (*(int *)(ship + 0x7e4) == 6) {
          *(byte *)(ship + 0x2b) &= 0xef;
          return;
        }
        base = (*(int *)(ship + 0x7e4))++ * 9 + 0xc;
        for (idx = 0; idx < 9; idx++) {
          model_flag_set(*(undefined4 *)(*(int *)(*(int *)(ship + 0xc4) + 0x18) + 8), idx + base);
        }
        base = *(int *)(ship + 0x7e4) * 9 + 0xc;
        for (idx = 0; idx < 9; idx++) {
          model_flag_clear(*(undefined4 *)(*(int *)(*(int *)(ship + 0xc4) + 0x18) + 8), idx + base);
        }
      } else {
        if (*(int *)(ship + 0x7e4) == 0) {
          *(byte *)(ship + 0x2b) &= 0xef;
          return;
        }
        base = (*(int *)(ship + 0x7e4))-- * 9 + 0xc;
        for (idx = 0; idx < 9; idx++) {
          model_flag_set(*(undefined4 *)(*(int *)(*(int *)(ship + 0xc4) + 0x18) + 8), idx + base);
        }
        base = *(int *)(ship + 0x7e4) * 9 + 0xc;
        for (idx = 0; idx < 9; idx++) {
          model_flag_clear(*(undefined4 *)(*(int *)(*(int *)(ship + 0xc4) + 0x18) + 8), idx + base);
        }
      }
      *(byte *)(ship + 0x2b) |= 0x10;
    }
  }
}

/** @brief Resets a ship's morphing sub-mesh visibility to its initial frame (parts 0x0c..0x14).
 *  @note [asm] Mac TrekGame.ppc: 0x143060; DOS VA 0x7cd62, 122 bytes. */
void fx_morph_reset(int ship)
{
  int idx;

  for (idx = 0xc; idx <= 0x4a; idx++) {
    model_flag_set(*(undefined4 *)(*(int *)(*(int *)(ship + 0xc4) + 0x18) + 8), idx);
  }
  for (idx = 0; idx < 9; idx++) {
    model_flag_clear(*(undefined4 *)(*(int *)(*(int *)(ship + 0xc4) + 0x18) + 8), idx + 0xc);
  }
}
