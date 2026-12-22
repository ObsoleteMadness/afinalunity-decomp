/** @file phasanim.cpp */

#define NOPROTO_phasanim_42ee4

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
#include "screen_point.h"

/** Scratch planet/moon globe generator record (first byte set to 1 before fractal_generate_planet; address passed to the fractal_* and astro_50a* setters). [inf] Was Ghidra DAT_0021035c (DOS 0x21035c). */
#define g_globe_gen_params (DAT_0021035c)

/** Framebuffer width in pixels (used for the clip span in result_general/result_ship). [asm] Was Ghidra DAT_00105340 (DOS 0x105340). */
#define g_screen_width (DAT_00105340)

/** Framebuffer height in pixels. [asm] Was Ghidra DAT_00105344 (DOS 0x105344). */
#define g_screen_height (DAT_00105344)

/** Main screen window record pumped by newwins_run_window_events (boot legal screen, energize effect, ...). [inf] Was Ghidra DAT_0018aa44 (DOS 0x18aa44). */
#define g_main_window (DAT_0018aa44)

/** Global object constructed by the static initialiser phasanim_42ee4 (runtime_b58b5). Unrelated to phaser animation: C++ static-initialisation code placed in this module. [inf] Was Ghidra DAT_00159d5c (DOS 0x159d5c). */
#define g_static_obj_a (DAT_00159d5c)

/** Static-initialisation progress counter (1..3) written by phasanim_42ee4 (CRT-style init guard; unrelated to phaser animation). [inf] Was Ghidra DAT_00159d64 (DOS 0x159d64). */
#define g_static_init_stage (DAT_00159d64)

/** Global astromap_pos built by the static initialiser phasanim_42ee4. [inf] Was Ghidra DAT_002102f0 (DOS 0x2102f0). */
#define g_static_astromap_pos_a (DAT_002102f0)

/** Second global astromap_pos built by phasanim_42ee4. [inf] Was Ghidra DAT_00210310 (DOS 0x210310). */
#define g_static_astromap_pos_b (DAT_00210310)

/** Global coordinate pair (astro_coord_pair_init_defaults) built by phasanim_42ee4. [inf] Was Ghidra DAT_00210338 (DOS 0x210338). */
#define g_static_coord_pair (DAT_00210338)

int runtime_b58b5(...);
int runtime_b7100(...);
void phasanim_42ee4(void);

/** @brief (not yet identified)
 *  @note DOS VA 0x41d43, 374 bytes. */
int * phasanim_41d43(Menu *param_1,Menu *param_2)

{
  int iVar2;
  int local_68;
  undefined1 local_64 [12];
  undefined4 local_58;
  code *local_54;
  int *local_50;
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
  int local_24;
  int local_20;
  int *local_1c;
  void *local_18;
  void *local_14;
  
  local_20 = (int)phasanim_42e30(param_1);
  local_24 = (int)phasanim_42e10(param_1);
  local_28 = (int)phasanim_42e30(param_2);
  local_68 = phasanim_42e10(param_2);
  local_44 = local_20;
  local_4c = local_24;
  iVar2 = (int)local_68;
  local_30 = local_20;
  local_34 = local_24;
  if (local_28 < local_20) {
    local_38 = local_20;
    local_20 = local_28;
    local_28 = local_44;
  }
  local_2c = iVar2;
  if (iVar2 < local_24) {
    local_3c = local_24;
    local_2c = local_24;
    local_24 = iVar2;
  }
  local_40 = local_44 + -0x38;
  local_44 = local_44 + 0x38;
  local_48 = local_4c + -0x30;
  local_4c = local_4c + 0x30;
  if (local_40 < local_20) {
    local_20 = local_40;
  }
  if (local_28 < local_44) {
    local_28 = local_44;
  }
  if (local_48 < local_24) {
    local_24 = local_48;
  }
  if (local_2c < local_4c) {
    local_2c = local_4c;
  }
  local_18 = util_alloc_zeroed(0x38,"..\\movement\\phasanim.cpp",0x1b8);
  local_14 = local_18;
  if (local_18 != (void *)0x0) {
    local_50 = newwins_1ae45(local_18,&g_main_window,local_20 + -1,local_24 + -1,local_28 + 1, local_2c + 1,1);
  }
  else {
    local_50 = (int *)0x0;
  }
  local_1c = local_50;
  local_64[0] = 8;
  local_58 = 0;
  local_54 = (code *)(tricord_41b22);
  newwins_add_item(local_50,local_64);
  return local_1c;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x41eb9, 91 bytes. */
undefined2 * phasanim_41eb9(int param_1)

{
  undefined2 *puVar1;
  
  puVar1 = phasanim_42e6c(param_1 + 0x1c);
  puVar1 = phasanim_42e6c(puVar1 + 2);
  *(undefined1 *)(puVar1 + -8) = 0;
  *(undefined1 *)(puVar1 + -3) = 0;
  *(undefined1 *)(puVar1 + 0x24) = 0;
  return puVar1 + -0x10;
}

void phasanim_phaseranimcl_initialize_blast(int param_1)

{
  short sVar1;
  void *pvVar3;
  int local_24;
  
  if (*(signed char *)(param_1 + 0x10) == (signed char)'\0') {
    pvVar3 = util_alloc_zeroed(0x10,"..\\movement\\phasanim.cpp",0x1d9);
    if (pvVar3 != (void *)0x0) {
      local_24 = resmgr_21aa9(pvVar3,"phaser.anm");
    }
    else {
      local_24 = 0;
    }
    *(undefined2 *)(param_1 + 0x18) = phasanim_42d80(local_24);
    pvVar3 = util_alloc_zeroed_b((*(int *)(param_1 + 0x16) >> 0x10) << 2, "..\\movement\\phasanim.cpp",0x1dd);
    *(void **)(param_1 + 0x14) = pvVar3;
    if (*(int *)(param_1 + 0x14) == 0) {
      sttng_fatal_error(6,"Initialize() - blast_bm_table",config_error_exit_code());
    }
    for (sVar1 = 0; sVar1 < *(short *)(param_1 + 0x18); sVar1++) {
      *(int *)(*(int *)(param_1 + 0x14) + sVar1 * 4) = resmgr_entry_ptr(local_24,(int)sVar1);
    }
    *(undefined1 *)(param_1 + 0x10) = 1;
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x4201e, 907 bytes. */
void phasanim_4201e(int *param_1,Menu *param_2,Menu *param_3)

{
  short sVar1;
  int iVar2;
  void *pvVar3;
  short local_18;
  
  param_1[0x16] = 0;
  param_1[0x17] = 0;
  param_1[0x18] = g_screen_width + -1;
  param_1[0x19] = g_screen_height + -1;
  awayteam_35064(param_1 + 0x16);
  phasanim_42da0(param_1 + 7,param_2);
  phasanim_42da0(param_1 + 8,param_3);
  *(short *)param_1 = phasanim_42e30((Menu *)(param_1 + 7));
  *(short *)((char *)param_1 + 2) = phasanim_42e10((Menu *)(param_1 + 7));
  *(short *)(param_1 + 1) = phasanim_42e30((Menu *)(param_1 + 8));
  *(short *)((char *)param_1 + 6) = phasanim_42e10((Menu *)(param_1 + 8));
  if ((short)*param_1 < (short)param_1[1]) {
    local_18 = (short)param_1[1] - (short)*param_1;
    param_1[0xd] = (int)(short)*param_1;
    param_1[0x10] = *(int *)((char *)param_1 + 2) >> 0x10;
  }
  else {
    local_18 = (short)*param_1 - (short)param_1[1];
    param_1[0xd] = *(int *)((char *)param_1 + 2) >> 0x10;
    param_1[0x10] = (int)(short)*param_1;
  }
  if (*(short *)((char *)param_1 + 2) < *(short *)((char *)param_1 + 6)) {
    sVar1 = *(short *)((char *)param_1 + 6) - *(short *)((char *)param_1 + 2);
    param_1[0xe] = *param_1 >> 0x10;
    param_1[0xf] = param_1[1] >> 0x10;
  }
  else {
    sVar1 = *(short *)((char *)param_1 + 2) - *(short *)((char *)param_1 + 6);
    param_1[0xe] = param_1[1] >> 0x10;
    param_1[0xf] = *param_1 >> 0x10;
  }
  local_18 = local_18 + sVar1;
  param_1[0x11] = param_1[0x10] - param_1[0xd];
  param_1[0x12] = param_1[0xf] - param_1[0xe];
  if (param_1[0x12] < param_1[0x11]) {
    *(short *)(param_1 + 2) = 0;
    *(short *)((char *)param_1 + 10) = 1;
  }
  else {
    *(short *)(param_1 + 2) = 1;
    *(short *)((char *)param_1 + 10) = 0;
  }
  if (local_18 > 0x1e0) {
    *(short *)((char *)param_1 + 0xe) = 0x40;
  }
  else {
    if (local_18 > 0xf0) {
      *(short *)((char *)param_1 + 0xe) = 0x20;
    }
    else {
      if (local_18 > 0x78) {
        *(short *)((char *)param_1 + 0xe) = 0x10;
      }
      else {
        *(short *)((char *)param_1 + 0xe) = 8;
      }
    }
  }
  iVar2 = (param_1[3] >> 0x10) + 1;
  pvVar3 = util_alloc_zeroed_b(iVar2 * 4,"..\\movement\\phasanim.cpp",0x235);
  iVar2 = runtime_b7100(pvVar3,iVar2,phasanim_42d20);
  param_1[9] = iVar2;
  for (sVar1 = 0; sVar1 <= *(short *)((char *)param_1 + 0xe); sVar1++) {
    phasanim_42df4(sVar1 * 4 + param_1[9], (int)(short)((short)((((*(int *)((char *)param_1 + 2) >> 0x10) - (int)(short)*param_1) * (int)sVar1) / (param_1[3] >> 0x10)) + (short)*param_1));
    phasanim_42dd8(sVar1 * 4 + param_1[9], (int)(short)((short)(((int)sVar1 * ((param_1[1] >> 0x10) - (*param_1 >> 0x10))) / (param_1[3] >> 0x10)) + (short)((uint)*param_1 >> 0x10)));
  }
  param_1[0xb] = 0;
  param_1[0xc] = 0;
  param_1[10] = g_game_clock;
  *(undefined1 *)((char *)param_1 + 0x1a) = 1;
  return;
}

/** Screen coordinates and animation state for an active phaser beam. */
struct PhaserBeam {
  int start_xy;                   /**< Signed 16-bit X and Y packed into one word. */
  int end_xy;
  int line_offset_xy;
  int sampling;                   /**< Sample count in the high word. */
  int image_initialized;
  Menu **impact_images;
  unsigned short impact_image_count;
  bool active;
  unsigned char reserved_1b;
  ScreenPoint source;
  ScreenPoint target;
  ScreenPoint *samples;
  unsigned int start_tick;
  int pulse;
  int cycle;
  int dirty_left;
  int dirty_top;
  int dirty_bottom;
  int dirty_right;
  int dirty_width;
  int dirty_height;
  int impact_blend;
  char reserved_50[8];
  int clipping_bounds[4];
  bool skip_next_draw;
};

/* The DOS code extracts these signed coordinates from overlapping packed words. */
#define BEAM_END_X(beam) (*(int *)((char *)(beam) + 2) >> 16)
#define BEAM_OFFSET_X(beam) (*(int *)((char *)(beam) + 6) >> 16)
#define BEAM_IMPACT_COUNT(beam) (*(int *)((char *)(beam) + 0x16) >> 16)

/** Draw one phaser pulse and advance its four-step beam and impact animation.
 *  @note DOS VA 0x423a9, 2366 bytes. */
void phasanim_draw_beam(PhaserBeam *beam, char defer_next_draw)
{
  int impact_frame;
  int segment;
  
  if (beam->active) {
    if (beam->skip_next_draw) {
      beam->skip_next_draw = 0;
    }
    else {
      awayteam_35064(beam->clipping_bounds);
      /* Alternate solid beam strokes and offset highlights every pulse. */
      switch (beam->pulse) {
      case 0:
        awayteam_clip_rect_contains(
          (int)(short)beam->start_xy - BEAM_OFFSET_X(beam), - (beam->line_offset_xy >> 0x10) + (beam->start_xy >> 0x10),
          BEAM_END_X(beam) - BEAM_OFFSET_X(beam), (beam->end_xy >> 0x10) - (beam->line_offset_xy >> 0x10), 0xa6);
        awayteam_clip_rect_contains(
          (int)(short)beam->start_xy, beam->start_xy >> 0x10,
          BEAM_END_X(beam), beam->end_xy >> 0x10, 0xcd);
        awayteam_clip_rect_contains(
          (int)(short)beam->start_xy + BEAM_OFFSET_X(beam), (beam->line_offset_xy >> 0x10) + (beam->start_xy >> 0x10),
          BEAM_END_X(beam) + BEAM_OFFSET_X(beam), (beam->end_xy >> 0x10) + (beam->line_offset_xy >> 0x10), 0xa6);
        for (segment = 0; (short)segment <= (beam->sampling >> 0x10) + -2; segment = segment + 4) {
          awayteam_clip_rect_contains(
            beam->samples[(short)segment].get_x() - BEAM_OFFSET_X(beam), beam->samples[(short)segment].get_y() - (beam->line_offset_xy >> 0x10),
            beam->samples[(short)segment + 1].get_x() - BEAM_OFFSET_X(beam), beam->samples[(short)segment + 1].get_y() - (beam->line_offset_xy >> 0x10), 0xa7);
          awayteam_clip_rect_contains(
            beam->samples[(short)segment].get_x(), beam->samples[(short)segment].get_y(),
            beam->samples[(short)segment + 1].get_x(), beam->samples[(short)segment + 1].get_y(), 0xa5);
          awayteam_clip_rect_contains(
            beam->samples[(short)segment].get_x() + BEAM_OFFSET_X(beam), beam->samples[(short)segment].get_y() + (beam->line_offset_xy >> 0x10),
            BEAM_OFFSET_X(beam) + beam->samples[(short)segment + 1].get_x(), beam->samples[(short)segment + 1].get_y() + (beam->line_offset_xy >> 0x10), 0xa7);
        }
        break;
      case 1:
        awayteam_clip_rect_contains(
          (int)(short)beam->start_xy, beam->start_xy >> 0x10,
          BEAM_END_X(beam), beam->end_xy >> 0x10, 0xcd);
        for (segment = 1; (short)segment <= (beam->sampling >> 0x10) + -2; segment = segment + 4) {
          awayteam_clip_rect_contains(
            beam->samples[(short)segment].get_x(), beam->samples[(short)segment].get_y(),
            beam->samples[(short)segment + 1].get_x(), beam->samples[(short)segment + 1].get_y(), 0xa5);
        }
        break;
      case 2:
        awayteam_clip_rect_contains(
          (int)(short)beam->start_xy - BEAM_OFFSET_X(beam), - (beam->line_offset_xy >> 0x10) + (beam->start_xy >> 0x10),
          BEAM_END_X(beam) - BEAM_OFFSET_X(beam), (beam->end_xy >> 0x10) - (beam->line_offset_xy >> 0x10), 0xa6);
        awayteam_clip_rect_contains(
          (int)(short)beam->start_xy, beam->start_xy >> 0x10,
          BEAM_END_X(beam), beam->end_xy >> 0x10, 0xcd);
        awayteam_clip_rect_contains(
          (int)(short)beam->start_xy + BEAM_OFFSET_X(beam), (beam->line_offset_xy >> 0x10) + (beam->start_xy >> 0x10),
          BEAM_END_X(beam) + BEAM_OFFSET_X(beam), (beam->end_xy >> 0x10) + (beam->line_offset_xy >> 0x10), 0xa6);
        for (segment = 2; (short)segment <= (beam->sampling >> 0x10) + -2; segment = segment + 4) {
          awayteam_clip_rect_contains(
            beam->samples[(short)segment].get_x() - BEAM_OFFSET_X(beam), beam->samples[(short)segment].get_y() - (beam->line_offset_xy >> 0x10),
            beam->samples[(short)segment + 1].get_x() - BEAM_OFFSET_X(beam), beam->samples[(short)segment + 1].get_y() - (beam->line_offset_xy >> 0x10), 0xa7);
          awayteam_clip_rect_contains(
            beam->samples[(short)segment].get_x(), beam->samples[(short)segment].get_y(),
            beam->samples[(short)segment + 1].get_x(), beam->samples[(short)segment + 1].get_y(), 0xa5);
          awayteam_clip_rect_contains(
            beam->samples[(short)segment].get_x() + BEAM_OFFSET_X(beam), beam->samples[(short)segment].get_y() + (beam->line_offset_xy >> 0x10),
            BEAM_OFFSET_X(beam) + beam->samples[(short)segment + 1].get_x(), beam->samples[(short)segment + 1].get_y() + (beam->line_offset_xy >> 0x10), 0xa7);
        }
        break;
      case 3:
        awayteam_clip_rect_contains(
          (int)(short)beam->start_xy, beam->start_xy >> 0x10,
          BEAM_END_X(beam), beam->end_xy >> 0x10, 0xcd);
        for (segment = 3; (short)segment <= (beam->sampling >> 0x10) + -2; segment = segment + 4) {
          awayteam_clip_rect_contains(
            beam->samples[(short)segment].get_x(), beam->samples[(short)segment].get_y(),
            beam->samples[(short)segment + 1].get_x(), beam->samples[(short)segment + 1].get_y(), 0xa5);
        }
      }
      /* Draw the impact sprite and mark both touched rectangles for refresh. */
      impact_frame = ((beam->cycle * 4 + beam->pulse) * BEAM_IMPACT_COUNT(beam)) / 16;
      cpputils_14840(0,0,g_screen_width - 1,g_screen_height - 1);
      awayteam_32c44((int)(short)beam->start_xy,beam->start_xy >> 0x10,beam->impact_images[(short)impact_frame], beam->impact_blend,0x80, -0x38, -0x30);
      awayteam_update_span_bounds ((short)beam->start_xy + -0x38,(beam->start_xy >> 0x10) + -0x30,(short)beam->start_xy + 0x38, (beam->start_xy >> 0x10) + 0x30);
      awayteam_update_span_bounds(beam->dirty_left,beam->dirty_top,beam->dirty_right,beam->dirty_bottom);
      if (*(bool *)&defer_next_draw) {
        beam->skip_next_draw = 1;
      }
      ++beam->pulse;
      if (beam->pulse >= 4) {
        beam->pulse = 0;
        ++beam->cycle;
      }
      if (beam->cycle >= 4) {
        beam->active = 0;
        util_free((Menu *)beam->samples);
      }
    }
  }
  return;
}

#undef BEAM_END_X
#undef BEAM_OFFSET_X
#undef BEAM_IMPACT_COUNT

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x42d34, 74 bytes. */
int phasanim_42d34(int param_1)

{
  
  return phasanim_42e50(phasanim_42e50(param_1 + 0x20,0) + -4,0) + -0x1c;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x42d80, 32 bytes. */
undefined2 phasanim_42d80(int param_1)

{
  return *(undefined2 *)(param_1 + 4);
}

/** @brief (not yet identified)
 *  @note DOS VA 0x42da0, 54 bytes. */
undefined2 * phasanim_42da0(undefined2 *param_1,Menu *param_2)

{
  *param_1 = *(undefined2 *)param_2;
  param_1[1] = param_2->field2_0x2;
  return param_1;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x42dd8, 27 bytes. */
void phasanim_42dd8(int param_1,undefined4 param_2)

{
  *(undefined2 *)(param_1 + 2) = (undefined2)param_2;
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x42df4, 26 bytes. */
void phasanim_42df4(undefined2 *param_1,undefined4 param_2)

{
  *param_1 = (undefined2)param_2;
  return;
}

/** @brief (not yet identified)
 *  @relates Menu
 *  @note DOS VA 0x42e10, 32 bytes. */
short phasanim_42e10(Menu *self)

{
  return self->field2_0x2;
}

/** @brief (not yet identified)
 *  @relates Menu
 *  @note DOS VA 0x42e30, 31 bytes. */
short phasanim_42e30(Menu *self)

{
  return *(short *)self;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x42e50, 28 bytes. */
undefined4 phasanim_42e50(undefined4 param_1,undefined4 param_2)

{
  return param_1;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x42e6c, 45 bytes. */
undefined2 * phasanim_42e6c(undefined2 *param_1)

{
  *param_1 = 0;
  param_1[1] = 0;
  return param_1;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x42e9c, 34 bytes. */
int phasanim_42e9c(int param_1)

{
  return *(int *)(param_1 + 0x50) >> 0x10;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x42ec0, 34 bytes. */
int phasanim_42ec0(int param_1)

{
  return *(int *)(param_1 + 0x4e) >> 0x10;
}

void phasanim_42ee4(void)

{
  runtime_b58b5(&g_static_obj_a);
  astromap_pos_construct(&g_static_astromap_pos_a);
  g_static_init_stage = 1;
  astromap_pos_construct(&g_static_astromap_pos_b);
  g_static_init_stage = 2;
  astro_coord_pair_init_defaults(&g_static_coord_pair);
  g_static_init_stage = 3;
  encountr_588b0(&g_globe_gen_params);
  return;
}
