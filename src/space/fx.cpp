/** @file fx.cpp */

#define NOPROTO_fx_7a497
#define NOPROTO_fx_7c45d
#define NOPROTO_fx_detonation_countdown
#define NOPROTO_fx_7ce40
#define NOPROTO_fx_7a560
#define NOPROTO_fx_problem_creating_explosion
#define NOPROTO_fx_7a9d3
#define NOPROTO_fx_update_ship_explosions
#define NOPROTO_fx_7c834
#define NOPROTO_fx_7cb69
#define NOPROTO_fx_skipping_instanced_textures
#define NOPROTO_units_control_audio

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"

/** Current ship object compared against in the damage_* routines. [asm] Was Ghidra DAT_001896a8 (DOS 0x1896a8). */
#define g_player_ship (DAT_001896a8)

/** Linked list of loaded tactics scripts (tactics_load pushes onto it). [dec] Was Ghidra DAT_00210d98 (DOS 0x210d98). */
#define g_tactics_scripts (DAT_00210d98)

/** Flag set to 1 in flight_combined_reactor_output. [inf] Was Ghidra DAT_00210e04 (DOS 0x210e04). */
#define g_flight_flag_c (DAT_00210e04)

/** Set to 1 by reactor_warning while the warning is showing. [inf] Was Ghidra DAT_00210df8 (DOS 0x210df8). */
#define g_reactor_warning_active (DAT_00210df8)

/** Space effect mode passed to fx_7a025; 4 = none. [inf] Was Ghidra DAT_00210d5c (DOS 0x210d5c). */
#define g_space_fx_mode (DAT_00210d5c)

/** Space animation byte (passed to anim_79303, saved with the combat state). [inf] Was Ghidra DAT_00210d61 (DOS 0x210d61). */
#define g_space_anim_b (DAT_00210d61)

/** Set to 3 during space initialisation. [inf] Was Ghidra DAT_00210e18 (DOS 0x210e18). */
#define g_space_init_mode (DAT_00210e18)

/** Cleared during space initialisation. [inf] Was Ghidra DAT_00210d58 (DOS 0x210d58). */
#define g_space_init_flag_b (DAT_00210d58)

/** Table of loaded effect resources (freed by fx_7a025/7a2cc/7a497). [inf] Was Ghidra DAT_00210d64 (DOS 0x210d64). */
#define g_fx_texture_table (DAT_00210d64)

/** Linked list of active effects, walked and freed by fx_7c45d. [inf] Was Ghidra DAT_00210d88 (DOS 0x210d88). */
#define g_fx_list_a (DAT_00210d88)

/** Second linked list of effects freed by fx_7ce40. [inf] Was Ghidra DAT_00210dac (DOS 0x210dac). */
#define g_fx_list_b (DAT_00210dac)

/** Table of animated explosion textures (T3DANIM*), picked at random for ship destruction. [inf] Was Ghidra DAT_00210d78 (DOS 0x210d78). */
#define g_explosion_anim_table (DAT_00210d78)

/** Non-zero while ship explosions need updating. [inf] Was Ghidra DAT_00167f90 (DOS 0x167f90). */
#define g_ship_explosion_active (DAT_00167f90)

/** Double divisor in the fx_7c834 distance scale. [inf] Was Ghidra DAT_000f9af7 (DOS 0xf9af7). */
#define g_fx_scale_divisor (DAT_000f9af7)

/** Double threshold compared against the scaled value in fx_7c834. [inf] Was Ghidra DAT_000f9aff (DOS 0xf9aff). */
#define g_fx_threshold (DAT_000f9aff)

/** Float upper bound of effect band 1 (fx_7c834). [inf] Was Ghidra DAT_000f9b1d (DOS 0xf9b1d). */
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
int runtime_ba96c(...);
void fx_7a497(void);
void fx_7c45d(void);
void fx_detonation_countdown(int ship);
void fx_7ce40(void);

int runtime_b0b03(...);
int runtime_b70af(...);
int runtime_ba4a4(...);
int runtime_bb498(...);
int runtime_bb4cc(...);
int runtime_bb504(...);
int runtime_bb658(...);
int runtime_bb69c(...);
void fx_7a560(void);
void fx_problem_creating_explosion(void);
void fx_7a9d3(void);
void fx_skipping_instanced_textures(int *dmg_tex, char verbose);
void fx_update_ship_explosions(void);
void fx_7c834(void);
void fx_7cb69(int param_1,undefined4 param_2);
void units_control_audio(char *name, int a, int b, unsigned char c, int d);

#define DAT_001896a4 (*(int **)&DAT_001896a4)

/** @brief (not yet identified)
 *  @note DOS VA 0x7a497, 93 bytes. */
void fx_7a497(void)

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
    scanner_92bc8(ship_label, "7 seconds until detonation");
    break;
  case 5:
    scanner_92bc8(ship_label, "5 seconds until detonation");
    break;
  case 3:
    scanner_92bc8(ship_label, "3 seconds until detonation");
    break;
  case 1:
    scanner_92bc8(ship_label, "1 seconds until detonation");
    break;
  default:
    break;
  }
}

/** @brief (not yet identified)
 *  @note DOS VA 0x7c45d, 247 bytes. */
void fx_7c45d(void)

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
      runtime_ba96c(*(undefined4 *)(*(int *)(local_14 * 0x7c + iVar1 + 0x18) + 8));
      sprite_free(*(undefined4 *)(local_14 * 0x7c + iVar1 + 0x18),"..\\space\\fx.cpp",0x411);
    }
    sprite_free(iVar1,"..\\space\\fx.cpp",0x414);
  }
  lists_free(g_fx_list_a,0);
  g_fx_list_a = (undefined4)((Menu *)0x0);
  return;
}

int fx_7b030(...);
/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x7cddc, 86 bytes. */
void fx_7cddc(int param_1)

{
  int iStack_18;
  int local_14;
  
  if (*(int *)(param_1 + 0x11c) != 0) {
    local_14 = **(int **)(param_1 + 0x11c);
    for (iStack_18 = 0; iStack_18 < local_14; iStack_18++) {
      fx_7b030(param_1,iStack_18);
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x7ce40, 228 bytes. */
void fx_7ce40(void)

{
  uint local_14;
  
  for (local_14 = 0; local_14 < *(uint *)g_Combat_211380; local_14++) {
    if (*(int *)(&g_Combat_211380->field_0x10 + local_14 * 4) != 0) {
      if (*(int *)(*(int *)(&g_Combat_211380->field_0x10 + local_14 * 4) + 0x550) != 0) {
        tactics_7cf24(*(undefined4 *)(*(int *)(&g_Combat_211380->field_0x10 + local_14 * 4) + 0x550)) ;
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

void fx_7a025(int param_1)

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
        runtime_b70af(param_1,local_14,10);
        strcpy(local_2c,"level");
        strcat(local_2c,local_14);
        strcat(local_2c,".dat");
        *(undefined4 *)(&g_fx_texture_table + param_1 * 4) = resmgr_2160c(local_2c,(SCRIPT *)fvfaudio_16894());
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
        fx_7a560();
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
void fx_7a2cc(int param_1)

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
      runtime_b70af(param_1,local_14,10);
      strcpy(local_2c,"level");
      strcat(local_2c,local_14);
      strcat(local_2c,".dat");
      *(undefined4 *)(&g_fx_texture_table + param_1 * 4) = resmgr_2160c(local_2c,(SCRIPT *)fvfaudio_16894());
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
      fx_7a560();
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
  
  picture = (Menu *)resmgr_2160c(picture_name,(SCRIPT *)fvfaudio_16894());
  cpputils_set_palette(picture,0x80,0,(signed char)fractal_5b1f0());
  memcpy(PTR_DAT_0010534c,&picture->field_0x300,0x4b000);
  resmgr_free(picture);
  return;
}

#define DAT_001896a4 (*(int **)&DAT_001896a4)
/** @brief Raises player ship shields to 100%, updates engineering shield units, and plays shield-up cues.
 *  @note [asm] DOS VA 0x7a560, 371 bytes. */
void fx_7a560(void)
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
      scanner_92bc8(2, "Shields raised to 100%");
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
    audio_7515c(0x18, 0x1b4, 0);
    audio_7515c(0x60, 0x2d7, 0);
  }
  g_space_anim_b = 1;
  g_space_init_flag_b = 1;
}
#undef DAT_001896a4

/** @brief Starts an animated billboard explosion on a ship and triggers a random explosion sound.
 *  @note [asm] DOS VA 0x7a6e0, 326 bytes. */
void fx_could_create_animated(int ship)
{
  char *snd_name;

  snd_name = "1_EXPLO.MAC";
  if (*(signed char *)(ship + 0x708) == (signed char)'\0') {
    *(byte *)(ship + 0x28) |= 8;
    *(byte *)(ship + 0x28) |= 0x10;
    *(int **)(*(int *)(ship + 0x704) + 0x30) = texture_could_create_animtexture(*(int **)(&g_explosion_anim_table + util_random_below(3) * 4), (size_t)"e->brd->txtr");
    if (*(int *)(*(int *)(ship + 0x704) + 0x30) == 0) {
      mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Could not create animated texture\n", "..\\space\\fx.cpp", 0xc3);
      *(undefined1 *)(ship + 0x708) = 0;
    } else {
      texture_8927c(*(undefined4 *)(*(int *)(ship + 0x704) + 0xb0), *(undefined4 *)(*(int *)(ship + 0x704) + 0x30), "BOOM.LBM");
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
void fx_explosion_texture_null(int ship)
{
  if (*(int *)(*(int *)(ship + 0x704) + 0x30) == 0) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Explosion texture is NULL!\n", "..\\space\\fx.cpp", 0xdb);
    *(undefined1 *)(ship + 0x708) = 0;
  } else {
    if (texture_cannot_play_null(*(undefined4 *)(*(int *)(ship + 0x704) + 0x30)) == 0) {
      texture_tried_free_null(*(undefined4 *)(*(int *)(ship + 0x704) + 0x30));
      *(undefined4 *)(*(int *)(ship + 0x704) + 0x30) = 0;
      *(undefined1 *)(ship + 0x708) = 0;
    } else {
      if (*(int *)(**(int **)(*(int *)(ship + 0x704) + 0x30) + 0xc) - 1 == *(int *)(*(int *)(*(int *)(ship + 0x704) + 0x30) + 0x14)) {
        if (*(int *)(ship + 0x11c) != 0) {
          fx_invalid_texture_id(ship, util_random_below(**(int **)(ship + 0x11c) - 1));
        }
      }
      texture_8c45b(*(undefined4 *)(ship + 0x704));
      if (g_ui_mode == 7) {
        runtime_bb504(*(undefined4 *)(*(int *)(ship + 0x704) + 0xb0));
      }
    }
  }
}

extern char * PTR_s___BOOM_SPR_00165874;
/** @brief Loads and decompresses the four explosion sprite animations into g_explosion_anim_table.
 *  @note [asm] DOS VA 0x7a941, 146 bytes. */
void fx_problem_creating_explosion(void)
{
  uint idx;

  for (idx = 0; idx < 4; idx++) {
    *(T3DANIM **)(&g_explosion_anim_table + idx * 4) = anim_error_reading_anim((&PTR_s___BOOM_SPR_00165874)[idx]);
    if (*(int *)(&g_explosion_anim_table + idx * 4) == 0) {
      mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Problem creating explosion animation.\n", "..\\space\\fx.cpp", 0x10c);
    }
    anim_animation_already_decompressed(*(undefined4 *)(&g_explosion_anim_table + idx * 4), "EXPLODE");
  }
}

/** @brief Frees all active explosion debris and the four explosion sprite animations.
 *  @note [asm] DOS VA 0x7a9d3, 98 bytes. */
void fx_7a9d3(void)
{
  uint idx;

  fx_7c45d();
  for (idx = 0; idx < 4; idx++) {
    if (*(int *)(&g_explosion_anim_table + idx * 4) != 0) {
      anim_tried_delete_nonexistent(*(undefined4 *)(&g_explosion_anim_table + idx * 4));
    }
    *(undefined4 *)(&g_explosion_anim_table + idx * 4) = 0;
  }
}

Damage * fx_texture_info(undefined4 param_1)

{
  void *pvVar3;
  Damage *local_2c;
  void *pvVar1;
  int local_1c;
  size_t local_18;
  int local_14;

  local_14 = 0;
  local_1c = sttng3d_file_handle_has(param_1,"rb");
  if (local_1c == 0) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n","No damage material file found.\n", "..\\space\\fx.cpp",0x13d);
    local_2c = (Damage *)0x0;
  }
  else {
    local_2c = (Damage *)(_ncalloc(0x10,"Damage","..\\space\\fx.cpp",0x141));
    sttng3d_read(&local_18,4);
    pvVar1 = _ncalloc(local_18,"tmp","..\\space\\fx.cpp",0x145);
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
    *(int *)local_2c = local_14;
    pvVar3 = _ncalloc(local_14 << 2,"GoodTxt","..\\space\\fx.cpp",0x157);
    *(void **)&local_2c->field_0x4 = pvVar3;
    pvVar3 = _ncalloc(local_14 << 2,"BadTxt","..\\space\\fx.cpp",0x158);
    *(void **)&local_2c->field_0x8 = pvVar3;
    pvVar3 = _ncalloc(local_14 << 2,"TxtPtr","..\\space\\fx.cpp",0x159);
    *(void **)&local_2c->field_0xc = pvVar3;
    for (local_1c = 0; local_1c < local_14; local_1c++) {
      if (*(signed char *)((int)pvVar1 + local_1c * 0x24 + 0x10) != (signed char)'\0') {
        *(undefined4 **)(*(int *)&local_2c->field_0x4 + local_1c * 4) = texture_88da0((char *)((int)pvVar1 + local_1c * 0x24 + 0x10));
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
    sprite_free(pvVar1,"..\\space\\fx.cpp",0x16d);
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
void fx_7acea(int ship)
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
void fx_7adc9(int ship)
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
void fx_skipping_instanced_textures(int *dmg_tex, char verbose)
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
        texture_88f50(*(undefined4 *)(dmg_tex[1] + idx * 4));
      }
    }
    sprite_free(dmg_tex[1], "..\\space\\fx.cpp", 0x1c9);
    sprite_free(dmg_tex[2], "..\\space\\fx.cpp", 0x1ca);
    sprite_free(dmg_tex[3], "..\\space\\fx.cpp", 0x1cb);
    sprite_free(dmg_tex, "..\\space\\fx.cpp", 0x1cc);
  }
}

/** @brief Swaps a damaged texture onto a ship's material slot by index.
 *  @note [asm] DOS VA 0x7b030, 407 bytes. */
void fx_invalid_texture_id(int ship, int tex_idx)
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
struct ShipDestructionFrame {
  int shield_damage;
  int distance;
  int shield_index;
  unsigned int target_systems;
  unsigned int damages_target;
  union {
    int random_sample;
    float shockwave_range;
  } velocity_or_range;
  double inherited_velocity;
  char debris_file[16];
  char fragment_suffix[8];
  char debris_prefix[12];
  unsigned int use_ship_debris;
  unsigned int enterprise_intact;
  unsigned int enterprise_marker_inactive;
  int *destroyed_script;
  DestructionScriptEvent event;
  unsigned int event_bit;
  int event_flags;
  unsigned int event_index;
  unsigned int script_result;
  int current_ship;
  unsigned int may_notify_attacker;
  unsigned int piece;
  unsigned int mesh_owner;
  unsigned int already_destroyed;
  float model_scale;
  ShipExplosion *effect;
  undefined4 *mesh_resource;
  undefined4 *mesh_info;
  int material;
  char fragment_digit;
  char reserved_digit[3];
  char delayed_for_cutscene;
  char reserved_delay[3];
};

typedef char CheckShipExplosionSize[sizeof(ShipExplosion) == 0x430 ? 1 : -1];

extern ShipExplosionNode *active_ship_explosions; /* DOS 0x210d88 */
extern const float debris_inherited_speed;        /* DOS 0xf9a82 */
extern const double debris_velocity_offset;      /* DOS 0xf9a86 */
extern unsigned int destruction_event_state;      /* DOS 0x211581 */
void *_ncalloc(size_t size, const char *tag, const char *file, int line);


/** Runs destruction scripts and starts timed debris and shockwave effects.
 *  @note DOS VA 0x7b1c7, 3023 bytes.
 */
void fx_ship_destroyed(int ship)
{
  void sound_cue_play(int cue, unsigned char channel);
  int runtime_b81ec(float *position, float *target);
  ShipDestructionFrame frame;

  frame.fragment_digit = '1';
  frame.delayed_for_cutscene = '\0';
  frame.model_scale = 0.0;
  frame.material = 0;
  if (ship == 0) {
    return;
  }
  if (*(unsigned *)(ship + 0x28) & 0x80) {
    frame.already_destroyed = 1;
  }
  else {
    frame.already_destroyed = 0;
  }
  if (frame.already_destroyed != 0) {
    return;
  }
  if (*(int *)(ship + 0x24) != 0) {
    return;
  }
  camera_8f3d6(ship,0xc);
  if (*(int *)(ship + 0x110) != 0) {
    frame.material = *(int *)(*(int *)(*(int *)(*(int *)(ship + 0xc4) + 0x18) + 8) + 0xc);
    for (frame.piece = 0; (int)frame.piece < *(int *)(ship + 0x118); frame.piece++) {
      if (frame.material != 0) {
        *(undefined4 *)(frame.material + 4) = 0;
      }
      frame.material = frame.material + 0x24;
    }
    *(undefined4 *)(ship + 0x110) = 0;
  }
  if (*(int *)(ship + 0x15) >> 0x18 == 2) {
    if (*(int *)(ship + 0x548) != 0) {
      if ((*(unsigned *)(ship + 0x28) & 0x80) == 0) {
        frame.may_notify_attacker = 1;
      }
      else {
        frame.may_notify_attacker = 0;
      }
      if (frame.may_notify_attacker)
        ai_770b2(*(undefined4 *)(ship + 0x548),7);
    }
    for (frame.piece = 0; frame.piece < *(uint *)g_Combat_211380; frame.piece++) {
      frame.current_ship = *(int *)(&g_Combat_211380->field_0x10 + frame.piece * 4);
      if (*(int *)(frame.current_ship + 0x15) >> 0x18 == 9) {
        fx_7cb69(frame.current_ship,1);
      }
    }
  }
  else {
    frame.script_result = 0;
    frame.event_index = 0xb;
    if ((*(int *)(ship + 0xcc) != 0) && (*(int *)(ship + 0xd0 + frame.event_index * 4) != 0)) {
      frame.event_flags = *(int *)(ship + 0x564) + 0xc0;
      frame.event_bit = 1U << frame.event_index;
      if ((*(uint *)(frame.event_flags + 8) & frame.event_bit) == 0) {
        *(uint *)(frame.event_flags + 8) |= frame.event_bit;
        frame.event.kind = 2;
        frame.event.ship_object = *(undefined4 *)(ship + 0xcc);
        frame.event.source = 0xffffffff;
        frame.event.value = 0;
        frame.event.target = 0xffffffff;
        frame.event.timer = 0xffffffff;
        frame.destroyed_script = *(int **)(ship + 0xd0 + frame.event_index * 4);
        if (*frame.destroyed_script != 0) {
          frame.script_result |= result_check_condition(&frame.event,*frame.destroyed_script);
          if ((frame.script_result & 0xffff5fff) == 0) {
            screen_run_entry_results(&frame.event,frame.destroyed_script[1]);
          }
        }
        else {
          screen_run_entry_results(&frame.event,frame.destroyed_script[1]);
        }
        if ((int)destruction_event_state >> 24 == 7) {
          frame.delayed_for_cutscene = '\x01';
        }
        ai_76ca6();
        if ((*(unsigned int *)(*(int *)(*(int *)&g_Combat_211380->field_0xc + 0xcc) + 4) & 0x20) == 0) {
          frame.enterprise_marker_inactive = 1;
        }
        else {
          frame.enterprise_marker_inactive = 0;
        }
        if (frame.enterprise_marker_inactive) {
          if ((*(unsigned *)(*(int *)&g_Combat_211380->field_0xc + 0x28) & 0x80) == 0) {
            frame.enterprise_intact = 1;
          }
          else {
            frame.enterprise_intact = 0;
          }
          if (frame.enterprise_intact && *(int *)(ship + 0x7a8) == 0) {
            camera_8f3d6(ship,0xc);
            *(int *)(ship + 0x7a8) = g_game_clock + 0xb5e;
            return;
          }
        }
        if (frame.delayed_for_cutscene && *(int *)(ship + 0x7c4) == 0) {
          camera_8f3d6(ship,0xc);
          *(int *)(ship + 0x7c4) = g_game_clock + 0x5af;
          return;
        }
      }
    }
  }
  if (*(unsigned *)(ship + 0x29) & 0x10) {
    frame.use_ship_debris = 1;
  }
  else {
    frame.use_ship_debris = 0;
  }
  if (frame.use_ship_debris != 0) {
    strcpy(frame.debris_prefix,ship_debris_prefixes[*(int *)(ship + 0x15) >> 0x18]);
  }
  else {
    strcpy(frame.debris_prefix,"generic");
    frame.model_scale = *(float *)(ship + 0x2c) / *(float *)(*(int *)&g_Combat_211380->field_0xc + 0x2c);
  }
  strcpy(frame.fragment_suffix,".pc1");
  frame.effect = (ShipExplosion *)_ncalloc(sizeof(ShipExplosion),"Debris","..\\space\\fx.cpp",0x29d);
  camera_try_increasing_camera(ship,2,*(uint *)(ship + 200) | 0x40000);
  *(undefined4 *)(ship + 0x24) = 1;
  if (*(int *)(ship + 0xcc) != 0) {
    *(byte *)(*(int *)(ship + 0xcc) + 4) &= 0xdf;
    *(undefined4 *)(*(int *)(ship + 0xcc) + 0x104) = 2;
  }
  fx_could_create_animated(ship);
  sound_cue_play(0x70,1);
  frame.mesh_owner = *(undefined4 *)(*(int *)(*(int *)(ship + 0xc4) + 0x18) + 4);
  for (frame.piece = 0; (int)frame.piece < 6; frame.piece++) {
    frame.fragment_suffix[3] = frame.fragment_digit + (signed char)frame.piece;
    strcpy(frame.debris_file,frame.debris_prefix);
    strcat(frame.debris_file,frame.fragment_suffix);
    frame.mesh_resource = (undefined4 *)(runtime_ba4a4(frame.debris_file));
    if (frame.mesh_resource == 0) {
      strcpy(frame.debris_prefix,"DAMAGE");
      strcpy(frame.debris_file,"DAMAGE");
      strcat(frame.debris_file,".pcn");
      frame.mesh_resource = (undefined4 *)(runtime_ba4a4(frame.debris_file));
      if (frame.mesh_resource == 0) {
        mono_print("%s\n","No default damage file.");
        mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\fx.cpp",0x2c1);
        sttng_fatal_error(0,"No default damage file.",config_error_exit_code());
      }
    }
    frame.mesh_info = (undefined4 *)_ncalloc(0x68,"OBJLIST","..\\space\\fx.cpp",0x2c4);
    *frame.mesh_info = 0x5b8d8;
    frame.mesh_info[1] = frame.mesh_owner;
    frame.mesh_info[2] = (undefined4)(frame.mesh_resource);
    frame.mesh_info[0xd] = 0;
    frame.mesh_info[0xe] = 0;
    frame.mesh_info[0xf] = (undefined4)(frame.mesh_resource);
    frame.effect->parts[frame.piece].sprite = (int)frame.mesh_info;
    if (*(int *)(*(int *)(*(int *)(*(int *)(ship + 0xc4) + 0x18) + 8) + 0xc) != 0) {
      *(undefined4 *)(*(int *)(frame.effect->parts[frame.piece].sprite + 8) + 0xc) =
           *(undefined4 *)(*(int *)(*(int *)(*(int *)(ship + 0xc4) + 0x18) + 8) + 0xc);
    }
    else {
      mono_print("%s\n","No material.");
      mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\fx.cpp",0x2d7);
      sttng_fatal_error(0,"No material.",config_error_exit_code());
    }
    frame.effect->spin[frame.piece][0] = util_random_below(0xa80) - 0x564;
    frame.effect->spin[frame.piece][1] = util_random_below(0xa80) - 0x564;
    frame.effect->spin[frame.piece][2] = util_random_below(0xa80) - 0x564;
    frame.effect->rotations[frame.piece][0] = *(undefined4 *)(ship + 0x150);
    frame.effect->rotations[frame.piece][1] = *(undefined4 *)(ship + 0x154);
    frame.effect->rotations[frame.piece][2] = *(undefined4 *)(ship + 0x158);
    frame.effect->positions[frame.piece][0] = *(float *)(ship + 0x12c);
    frame.effect->positions[frame.piece][1] = *(float *)(ship + 0x130);
    frame.effect->positions[frame.piece][2] = *(float *)(ship + 0x134);
    frame.inherited_velocity = *(float *)(ship + 0x138) * debris_inherited_speed;
    frame.velocity_or_range.random_sample = util_random_below(500);
    frame.effect->velocities[frame.piece][0] =
         (double)frame.velocity_or_range.random_sample + debris_velocity_offset + frame.inherited_velocity;
    frame.inherited_velocity = *(float *)(ship + 0x13c) * debris_inherited_speed;
    frame.velocity_or_range.random_sample = util_random_below(500);
    frame.effect->velocities[frame.piece][1] =
         (double)frame.velocity_or_range.random_sample + debris_velocity_offset + frame.inherited_velocity;
    frame.inherited_velocity = *(float *)(ship + 0x140) * debris_inherited_speed;
    frame.velocity_or_range.random_sample = util_random_below(500);
    frame.effect->velocities[frame.piece][2] =
         (double)frame.velocity_or_range.random_sample + debris_velocity_offset + frame.inherited_velocity;
    runtime_bb658(&frame.effect->parts[frame.piece],ship + 0x12c);
    runtime_bb69c(&frame.effect->parts[frame.piece], frame.effect->rotations[frame.piece][0], frame.effect->rotations[frame.piece][1], frame.effect->rotations[frame.piece][2]);
    if (*(unsigned int *)&frame.model_scale & 0x7fffffff) {
      menu_96c73((int)&frame.effect->parts[frame.piece],frame.model_scale);
    }
    if (g_ui_mode == 7) {
      runtime_bb504(&frame.effect->parts[frame.piece]);
    }
    frame.effect->billboards[frame.piece] = (ExplosionBillboard *)geoload_base_name("bboard");
    frame.effect->billboards[frame.piece]->animation = (int)texture_could_create_animtexture(*(int **)(&g_explosion_anim_table + util_random_below(3) * 4),(size_t)"dbrs->txt");
    frame.effect->billboards[frame.piece]->visible = 0;
    frame.effect->billboards[frame.piece]->appear_tick = util_random_below(0x246) + g_game_clock;
    texture_8927c(frame.effect->billboards[frame.piece]->model, frame.effect->billboards[frame.piece]->animation,"BOOM.LBM");
    frame.effect->billboards[frame.piece]->position[0] =
         frame.effect->positions[frame.piece][0];
    frame.effect->billboards[frame.piece]->position[1] =
         frame.effect->positions[frame.piece][1];
    frame.effect->billboards[frame.piece]->position[2] =
         frame.effect->positions[frame.piece][2];
  }
  frame.effect->fade_tick = g_game_clock + 0x246;
  frame.effect->expire_tick = g_game_clock + 0xb5e;
  frame.effect->fade_count = *(undefined4 *)(ship + 0x118);
  frame.effect->ship = (char *)ship;
  active_ship_explosions = (ShipExplosionNode *)lists_push_front(active_ship_explosions,frame.effect);
  audio_7515c(0x6c,0x246,0);
  audio_7515c(0x6d,0x369,0);
  audio_7515c(0x6e,0x48c,1);
  audio_7515c(0x6f,0x5af,0);
  *(byte *)(ship + 0x28) |= 0x80;
  if (*(unsigned int *)(ship + 0x2a) & 8) {
    frame.damages_target = 1;
  }
  else {
    frame.damages_target = 0;
  }
  if (frame.damages_target && *(int *)(ship + 0x548) != 0) {
    frame.target_systems = *(unsigned int *)(*(int *)(ship + 0x548) + 0x564);
    frame.shield_index = texture_8aac1(ship,*(int *)(ship + 0x548) + 300);
    if (*(int *)(*(int *)(ship + 0x548) + 0x15) >> 0x18 != 2) {
      if (frame.shield_index == 6) {
        frame.shield_index = 5;
      }
      else if (frame.shield_index == 7) {
        frame.shield_index = 1;
      }
    }
    // The DOS distance helper returns the float bits in EAX.
    frame.velocity_or_range.random_sample = runtime_b81ec((float *)(ship + 0x12c),(float *)(*(int *)(ship + 0x548) + 0x12c));
    frame.distance = (int)frame.velocity_or_range.shockwave_range;
    frame.distance >>= 1;
    frame.shield_damage = weapons_beam_damage(frame.distance,ship_total_power_percent(*(undefined4 *)(ship + 0x564)) << 6);
    damage_shield_holding_at(frame.target_systems,frame.shield_index,frame.shield_damage);
    damage_shield_holding_at(frame.target_systems,frame.shield_index,frame.shield_damage);
    damage_shield_holding_at(frame.target_systems,frame.shield_index,frame.shield_damage);
  }
  scanner_92bc8(*(undefined4 *)(ship + 0x1c),"SHIP DESTROYED");
  scanner_set_flag(*(undefined4 *)(ship + 0x1c));
  return;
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
struct ExplosionUpdateFrame {
  ExplosionRemovalEvent removal;
  unsigned int sound_branch;  /**< Stack slot for the DOS sound dispatch. */
  unsigned char sound_kind;
  unsigned char reserved_1f[3];
  unsigned int preserve_model;
  int ship_role;
  int rotation_step;
  int fade_mesh;
  ShipExplosionNode *node;
  ShipExplosion *effect;
  unsigned int piece;
};

extern float ship_explosion_step;                  /* DOS 0x210e00 */
extern int ship_explosion_tick;                    /* DOS 0x159554 */

/** Advance debris and fire effects, then retire expired ships from combat.
 *  @note DOS VA 0x7bd96, 1735 bytes. */
void fx_update_ship_explosions(void)
{
  void sound_cue_play(int cue, unsigned char channel);
  ExplosionUpdateFrame frame;

  frame.fade_mesh = 0;
  frame.node = active_ship_explosions;
  for (; frame.node != 0; frame.node = frame.node->next) {
    while (1) {
      frame.effect = frame.node->effect;
      /* Move and rotate each fragment, then update its timed billboard. */
      for (frame.piece = 0; frame.piece < 6; frame.piece++) {
        frame.rotation_step = (int)((float)frame.effect->spin[frame.piece][0] * ship_explosion_step);
        frame.effect->rotations[frame.piece][0] += frame.rotation_step;
        frame.rotation_step = (int)((float)frame.effect->spin[frame.piece][1] * ship_explosion_step);
        frame.effect->rotations[frame.piece][1] += frame.rotation_step;
        frame.rotation_step = (int)((float)frame.effect->spin[frame.piece][2] * ship_explosion_step);
        frame.effect->rotations[frame.piece][2] += frame.rotation_step;
        frame.effect->positions[frame.piece][0] += ship_explosion_step * frame.effect->velocities[frame.piece][0];
        frame.effect->positions[frame.piece][1] += ship_explosion_step * frame.effect->velocities[frame.piece][1];
        frame.effect->positions[frame.piece][2] += ship_explosion_step * frame.effect->velocities[frame.piece][2];
        runtime_bb658(&frame.effect->parts[frame.piece],frame.effect->positions[frame.piece] );
        runtime_bb69c(&frame.effect->parts[frame.piece], frame.effect->rotations[frame.piece][0], frame.effect->rotations[frame.piece][1], frame.effect->rotations[frame.piece][2]);
        if (g_ui_mode == 7) {
          runtime_bb504(&frame.effect->parts[frame.piece]);
        }
        if (frame.effect->billboards[frame.piece]->visible) {
          if (frame.effect->billboards[frame.piece]->animation) {
            if (!texture_cannot_play_null(frame.effect->billboards[frame.piece]->animation)) {
              texture_tried_free_null(frame.effect->billboards[frame.piece]->animation);
              frame.effect->billboards[frame.piece]->animation = 0;
            }
            else {
              frame.effect->billboards[frame.piece]->position[0] = frame.effect->positions[frame.piece][0];
              frame.effect->billboards[frame.piece]->position[1] = frame.effect->positions[frame.piece][1];
              frame.effect->billboards[frame.piece]->position[2] = frame.effect->positions[frame.piece][2];
              texture_8c45b(frame.effect->billboards[frame.piece]);
              if (g_ui_mode == 7) {
                runtime_bb504(frame.effect->billboards[frame.piece]->model);
              }
            }
          }
        }
        else if (frame.effect->billboards[frame.piece]->appear_tick < ship_explosion_tick) {
          frame.effect->billboards[frame.piece]->visible = true;
          audio_7515c(0x6e,0x48,(char)1);
        }
      }
      if ((frame.effect->fade_tick < ship_explosion_tick)) {
        frame.fade_mesh = *(int *)(*(int *)(frame.effect->parts[0].sprite + 8) + 0xc);
        if ((frame.fade_mesh != 0)) {
          for (frame.piece = 0; frame.piece < frame.effect->fade_count; frame.piece++) {
            if (((frame.fade_mesh != 0) && (*(int *)(frame.fade_mesh + 4) < 0x3dde))) {
              *(int *)(frame.fade_mesh + 4) = *(int *)(frame.fade_mesh + 4) + 0x222;
            }
            else {
              *(undefined4 *)(frame.fade_mesh + 4) = 0x4000;
            }
            frame.fade_mesh = frame.fade_mesh + 0x24;
          }
        }
      }
      /* Retire parts once their effect expires, then notify targeting and AI. */
      if (frame.effect->expire_tick >= ship_explosion_tick) break;
      frame.ship_role = *(int *)(frame.effect->ship + 0x15) >> 0x18;
      frame.preserve_model = geoload_type_has_several(frame.ship_role) & 0xff;
      if (((frame.ship_role == 5) || (frame.ship_role == 4)) || (frame.ship_role == 8)) {
        frame.ship_role = 5;
      }
      for (frame.piece = 0; frame.piece < 6; frame.piece++) {
        geoload_free_billboard(frame.effect->billboards[frame.piece],frame.preserve_model);
        frame.effect->billboards[frame.piece] = 0;
        if (frame.preserve_model == 0) {
          *(undefined4 *)(*(int *)(frame.effect->parts[frame.piece].sprite + 8) + 0xc) = 0;
          runtime_ba96c(*(undefined4 *)(frame.effect->parts[frame.piece].sprite + 8));
        }
        sprite_free(frame.effect->parts[frame.piece].sprite,"..\\space\\fx.cpp",0x3a1);
      }
      if (*(char **)&g_Combat_211380->field_0x4 == frame.effect->ship) {
        geoload_cycle_target(1);
      }
      if (*(int *)g_Combat_211380 == 1) {
        *(undefined4 *)&g_Combat_211380->field_0x4 = 0;
        *(undefined4 *)(*(int *)(DAT_001896a4 + 0x98) + 0x30) = 0;
        *(undefined4 *)(*(int *)(DAT_001896a4 + 0x98) + 0x34) = 0;
        g_flight_flag_c = 1;
      }
      frame.sound_kind = frame.effect->ship[0x18];
      switch(frame.sound_kind) {
      case 0:
        if (!!(g_ship_explosion_active)) {
          sound_cue_play(0x50,(unsigned char)1);
        }
        break;
      case 1:
        sound_cue_play(0x54,(unsigned char)1);
        break;
      default:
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
      }
      if ((*(int *)(frame.effect->ship + 0xcc) != 0) && (*(int *)(*(int *)(frame.effect->ship + 0xcc) + 0x44) != 0)) {
        frame.removal.kind = 6;
        frame.removal.ship = *(undefined4 *)(frame.effect->ship + 0xcc);
        frame.removal.source = 0xffffffff;
        frame.removal.value = 0;
        frame.removal.target = 0xffffffff;
        frame.removal.timer = 0xffffffff;
        ai_76fb9(&frame.removal);
      }
      geoload_instance_skipped(frame.effect->ship);
      frame.effect->ship = 0;
      if (frame.ship_role == 2) {
        sounds_fade(2,3);
        *(undefined4 *)&g_Combat_211380->field_0xc = 0;
        g_space_mode = 0x1fe;
        g_reactor_warning_active = 1;
      }
      frame.node = frame.node->next;
      active_ship_explosions = (ShipExplosionNode *)lists_remove(active_ship_explosions, frame.effect);
      sprite_free(frame.effect,"..\\space\\fx.cpp",0x3f1);
      if (frame.node == 0) return;
    }
  }
}

/** @brief Begins cloaking a ship if it has a cloaking device and is not yet fully cloaked.
 *  @note [asm] DOS VA 0x7c554, 91 bytes. */
void fx_7c554(int ship)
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
void fx_7c5af(int ship)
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
    camera_91368(ship);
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
void fx_7c78b(int ship)
{
  int eng;
  int unit;
  uint idx;

  if (*(int *)(ship + 0x7c0) <= (int)g_game_clock) {
    fx_7c5af(ship);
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
void fx_7c834(void)
{
  signed char digits[12];
  int idx;
  float secs;

  secs = (float)(int)(g_countdown_deadline - g_game_clock);
  secs = secs / *(double *)&g_fx_scale_divisor;
  if (secs >= *(double *)&g_fx_threshold) {
    runtime_b0b03(digits, "%03.05f", (double)secs);
  } else {
    runtime_b0b03(digits, "0%02.05f", (double)secs);
  }
  if ((int)g_game_clock > (int)g_countdown_deadline) {
    *(byte *)(*(int *)&g_Combat_211380->field_0xc + 0x2a) |= 8;
    fx_ship_destroyed(*(undefined4 *)&g_Combat_211380->field_0xc);
    g_countdown_deadline = 0;
    runtime_b0b03(digits, "%08d", 0);
  }
  if (secs < (*(float *)&g_fx_band1_hi) && secs > (*(float *)&g_fx_band1_lo)) {
    audio_7515c(0x58, 0x123, 0);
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
    awayteam_update_span_bounds(0x91, 0x1aa, 0xff, 0x1be);
  }
}

/** @brief Steps a ship's multi-part animated sub-mesh (e.g., morphing/opening hull) forward or backward.
 *  @note [asm] DOS VA 0x7cb69, 505 bytes. */
void fx_7cb69(int ship, undefined4 reverse)
{
  int idx;
  int base;

  if (*(int *)(ship + 0x110) == 0) {
    if (*(int *)(ship + 0x7e4) < 0 || *(int *)(ship + 0x7e4) > 6) {
      *(undefined4 *)(ship + 0x7e4) = 0;
    }
    if (*(int *)(ship + 0x7e8) <= (int)g_game_clock) {
      camera_8f3d6(ship, 0xc);
      *(int *)(ship + 0x7e8) = ((int)g_game_clock + 0x91) >> 1;
      if ((byte)reverse == 0) {
        if (*(int *)(ship + 0x7e4) == 6) {
          *(byte *)(ship + 0x2b) &= 0xef;
          return;
        }
        base = (*(int *)(ship + 0x7e4))++ * 9 + 0xc;
        for (idx = 0; idx < 9; idx++) {
          runtime_bb498(*(undefined4 *)(*(int *)(*(int *)(ship + 0xc4) + 0x18) + 8), idx + base);
        }
        base = *(int *)(ship + 0x7e4) * 9 + 0xc;
        for (idx = 0; idx < 9; idx++) {
          runtime_bb4cc(*(undefined4 *)(*(int *)(*(int *)(ship + 0xc4) + 0x18) + 8), idx + base);
        }
      } else {
        if (*(int *)(ship + 0x7e4) == 0) {
          *(byte *)(ship + 0x2b) &= 0xef;
          return;
        }
        base = (*(int *)(ship + 0x7e4))-- * 9 + 0xc;
        for (idx = 0; idx < 9; idx++) {
          runtime_bb498(*(undefined4 *)(*(int *)(*(int *)(ship + 0xc4) + 0x18) + 8), idx + base);
        }
        base = *(int *)(ship + 0x7e4) * 9 + 0xc;
        for (idx = 0; idx < 9; idx++) {
          runtime_bb4cc(*(undefined4 *)(*(int *)(*(int *)(ship + 0xc4) + 0x18) + 8), idx + base);
        }
      }
      *(byte *)(ship + 0x2b) |= 0x10;
    }
  }
}

/** @brief Resets a ship's morphing sub-mesh visibility to its initial frame (parts 0x0c..0x14).
 *  @note [asm] Mac TrekGame.ppc: 0x143060; DOS VA 0x7cd62, 122 bytes. */
void fx_7cd62(int ship)
{
  int idx;

  for (idx = 0xc; idx <= 0x4a; idx++) {
    runtime_bb498(*(undefined4 *)(*(int *)(*(int *)(ship + 0xc4) + 0x18) + 8), idx);
  }
  for (idx = 0; idx < 9; idx++) {
    runtime_bb4cc(*(undefined4 *)(*(int *)(*(int *)(ship + 0xc4) + 0x18) + 8), idx + 0xc);
  }
}
