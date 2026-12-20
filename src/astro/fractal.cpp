/** @file fractal.cpp */

#define NOPROTO_fractal_5b1f0
#define NOPROTO_fractal_58a35
#define NOPROTO_fractal_5abf4
#define NOPROTO_fractal_5b20c

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
undefined1 fractal_5b1f0(void);

int crt_rand(...);
int runtime_b1b79(...);
int runtime_b700e(...);
void fractal_58a35(int param_1,undefined4 param_2);
short * fractal_5abf4(int param_1,undefined4 param_2);
void fractal_5b20c(undefined4 param_1,undefined4 param_2,undefined4 param_3,float *param_4);

#define DAT_00210808 (*(int **)&DAT_00210808)

void fractal_588fb(int param_1)

{
  uint uVar1;
  
  DAT_002107fc = (int)ROUND(__CHP(g_x87_lost));
  DAT_00210800 = 0x12;
  uVar1 = crt_rand();
  *DAT_00210808 =
       (signed char)(((int)uVar1 / DAT_0015a4c8) * (DAT_0015a4c8 + -1) >> ((signed char)DAT_00210800 - 0xbU & 0x1f)) + '\x01';
  DAT_00210808[(*(int *)(param_1 + 8) >> 0x10) * 0x100 + -0x100] = (signed char)(((int)crt_rand() / DAT_0015a4c8) * (DAT_0015a4c8 + -1) >> ((signed char)DAT_00210800 - 0xbU & 0x1f)) + '\x01';
  DAT_00210808[(*(int *)(param_1 + 8) >> 0x10) + -1] = *DAT_00210808;
  DAT_00210808[(*(int *)(param_1 + 8) >> 0x10) + (*(int *)(param_1 + 8) >> 0x10) * 0x100 + -0x101] = DAT_00210808[(*(int *)(param_1 + 8) >> 0x10) * 0x100 + -0x100];
  awayteam_3bc19(1);
  encountr_58614(0,0,(*(int *)(param_1 + 8) >> 0x10) + -1,(*(int *)(param_1 + 8) >> 0x10) + -1);
  awayteam_3bc19(1);
  return;
}
#undef DAT_00210808

void fractal_58a35(int param_1,undefined4 param_2)

{
  byte *pbVar1;
  int iVar4;
  void *pvVar5;
  int local_28;
  byte *local_24;
  
  *(undefined2 *)(param_1 + 10) = 0x100;
  *(undefined2 *)(param_1 + 0xc) = 0xa8;
  *(undefined2 *)(param_1 + 0xe) = 3;
  (*(undefined2 *)((char *)&DAT_00210802 + 2)) = *(undefined2 *)(param_1 + 10);
  DAT_00210806 = *(undefined2 *)(param_1 + 0xc);
  *(int *)(param_1 + 0x10) =
       (*(int *)(param_1 + 6) >> 0x10) + (*(int *)(param_1 + 4) >> 0x10) * 0x100 + (*(int *)(param_1 + 2) >> 0x10) * 0x1000;
  iVar4 = (*(int *)(param_1 + 0x10) >> 8) * 0x14;
  DAT_0015a4cc = (float)((float10)*(double *)(&DAT_0015b0f4 + iVar4) * (float10)(*(double *)&DAT_000f64dc));
  fractal_58de8(param_1,(int)*(short *)(&DAT_0015b0f0 + iVar4));
  *(int *)(param_1 + 0x304) = *(int *)(param_1 + 0x14) + 4;
  memset(*(void **)(param_1 + 0x304),0,0x10000);
  DAT_00210808 = *(undefined4 *)(param_1 + 0x304);
  if ((&DAT_0015b0f3)[iVar4] == 's') {
    (&DAT_0015b0f3)[iVar4] = 99;
  }
  if ((&DAT_0015b0f3)[iVar4] != 'n') {
    pvVar5 = _ncalloc((*(int *)(param_1 + 8) >> 0x10) * (*(int *)(param_1 + 8) >> 0x10),0xf64f9);
    *(void **)(param_1 + 0x308) = pvVar5;
    memset(*(void **)(param_1 + 0x308),0,0x10000);
  }
  runtime_b1b79(*(undefined4 *)(param_1 + 0x10));
  if (((&DAT_0015b0f3)[iVar4]) < 0x6d) {
    if (((&DAT_0015b0f3)[iVar4]) < 0x62) {
      if (((&DAT_0015b0f3)[iVar4]) == (byte)0x61) {
        fractal_5a2ff(param_1);
      }
    }
    else if (((&DAT_0015b0f3)[iVar4]) < 99) {
      fractal_5a182(param_1);
    }
    else if (((&DAT_0015b0f3)[iVar4]) == (byte)99) {
      fractal_588fb(param_1);
      fractal_5a6e9(param_1);
    }
  }
  else if (((&DAT_0015b0f3)[iVar4]) < 0x6e) {
    fractal_5999a(param_1);
    fractal_59642(param_1);
  }
  else if (((&DAT_0015b0f3)[iVar4]) < 0x73) {
    if (((&DAT_0015b0f3)[iVar4]) == (byte)0x6e) {
      fractal_588fb(param_1);
      fractal_59642(param_1);
    }
  }
  else if (((&DAT_0015b0f3)[iVar4]) <= 0x73) {
    DAT_00210808 = *(undefined4 *)(param_1 + 0x308);
    fractal_588fb(param_1);
    fractal_shade_terrain(param_1);
  }
  else if (((&DAT_0015b0f3)[iVar4]) == (byte)0x79) {
    fractal_5a569(param_1);
  }
  awayteam_3bc19(1);
  if (*(int *)(param_1 + 0x308) != 0) {
    sprite_free(*(undefined4 *)(param_1 + 0x308),"..\\astro\\fractal.cpp",0x48f);
    *(undefined4 *)(param_1 + 0x308) = 0;
  }
  local_24 = (byte *)(param_1 + 0x184);
  for (local_28 = 0; local_28 < 0x80; local_28 = local_28 + 1) {
    *local_24 = (byte)((int)(uint)*local_24 >> 2);
    pbVar1 = local_24 + 2;
    local_24[1] = (byte)((int)(uint)local_24[1] >> 2);
    local_24 = local_24 + 3;
    *pbVar1 = (byte)((int)(uint)*pbVar1 >> 2);
  }
  if ((signed char)param_2 != '\0') {
    fractal_5b03d(param_1);
  }
  else {
    cpputils_14874(param_1 + 0x187,0x7f,1,(int)fractal_5b1f0());
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x58d9e, 74 bytes. */
void fractal_58d9e(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4,
                 undefined4 param_5)

{
  *(undefined1 *)((short)param_2 * 3 + param_1 + 0x184) = (undefined1)param_3;
  *(undefined1 *)((short)param_2 * 3 + param_1 + 0x185) = (undefined1)param_4;
  *(undefined1 *)((short)param_2 * 3 + param_1 + 0x186) = (undefined1)param_5;
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x58de8, 1084 bytes. */
byte * fractal_58de8(int param_1,undefined4 param_2)

{
  uint uVar4;
  int local_50;
  byte *local_4c;
  int local_48;
  uint local_44;
  byte *local_40;
  uint local_3c;
  uint local_38;
  byte *local_34;
  uint local_30;
  uint local_2c;
  byte *local_28;
  int local_24;
  int local_20;
  int local_1c;
  byte *local_18;
  byte *local_14;
  
  runtime_b1b79(*(undefined4 *)(param_1 + 0x10));
  if ((short)param_2 < 8000) {
    local_14 = (&PTR_DAT_0015b0d0)[(short)param_2];
    local_28 = local_14;
    for (local_18 = (byte *)0x0; (int)local_18 < 0x80; local_18++) {
      local_28 = local_14 + 1;
      local_44 = *local_14;
      local_4c = local_14 + 2;
      local_14 = local_14 + 3;
      (*(undefined2 *)((char *)&local_24 + 0)) = (ushort)*local_4c;
      (*(undefined2 *)((char *)&local_20 + 0)) = (ushort)*local_28;
      (*(undefined2 *)((char *)&local_1c + 0)) = (ushort)local_44;
      fractal_58d9e(param_1,(int)(short)local_18,(int)(short)(ushort)local_1c, (int)(short)(ushort)local_20,(int)(short)(ushort)local_24);
      local_28 = local_18;
    }
  }
  else {
    local_50 = (*(int *)(param_1 + 0x10) >> 8) * 0x14;
    if ((short)param_2 == 8000) {
      local_2c = (uint)*(ushort *)(&DAT_0015b0fc + local_50);
      local_30 = (uint)(byte)(&DAT_0015b0fe)[local_50];
      local_34 = (byte *)(uint)(byte)(&DAT_0015b0ff)[local_50];
      local_38 = (uint)*(ushort *)(&DAT_0015b100 + local_50);
      local_3c = (uint)(byte)(&DAT_0015b102)[local_50];
      local_40 = (byte *)(uint)(byte)(&DAT_0015b103)[local_50];
    }
    else {
      local_2c = crt_rand();
      local_2c = local_2c & 0xff;
      local_30 = crt_rand();
      local_30 = local_30 & 0xff;
      uVar4 = crt_rand();
      local_34 = (byte *)(uVar4 & 0xff);
      local_38 = crt_rand();
      local_38 = local_38 & 0xff;
      local_3c = crt_rand();
      local_3c = local_3c & 0xff;
      uVar4 = crt_rand();
      local_40 = (byte *)(uVar4 & 0xff);
    }
    local_28 = local_34;
    if (0xf0 < local_2c) {
      local_2c = 0xf0;
    }
    if (0xf0 < local_38) {
      local_38 = 0xf0;
    }
    if (local_38 < local_2c) {
      local_38 = local_38 + 0xf0;
    }
    if (local_40 < local_34) {
      local_34 = local_40;
      local_40 = local_28;
    }
    if (local_40 < (byte *)0x14) {
      local_40 = (byte *)0x14;
    }
    for (local_18 = (byte *)0x0; (int)local_18 < 0x80; local_18++) {
      local_48 = local_2c + (int)((local_38 - local_2c) * (int)local_18) / 0x7f;
      local_50 = local_30 + (int)((local_3c - local_30) * (int)local_18) / 0x7f;
      local_28 = local_34 + (((int)local_40 - (int)local_34) * (int)local_18) / 0x7f;
      if (0xf0 < local_48) {
        local_48 = local_48 + -0xf0;
      }
      if (local_48 <= 0x28) {
        local_1c = 0xff;
        local_20 = (local_48 * 0xff) / 0x28;
        local_24 = 0;
      }
      else if (local_48 <= 0x50) {
        local_1c = 0xff - ((local_48 + -0x28) * 0xff) / 0x28;
        local_20 = 0xff;
        local_24 = 0;
      }
      else if (local_48 <= 0x78) {
        local_1c = 0;
        local_20 = 0xff;
        local_24 = ((local_48 + -0x50) * 0xff) / 0x28;
      }
      else if (local_48 <= 0xa0) {
        local_1c = 0;
        local_20 = 0xff - ((local_48 + -0x78) * 0xff) / 0x28;
        local_24 = 0xff;
      }
      else if (local_48 <= 0xc8) {
        local_1c = ((local_48 + -0xa0) * 0xff) / 0x28;
        local_20 = 0;
        local_24 = 0xff;
      }
      else if (local_48 <= 0xf0) {
        local_1c = 0xff;
        local_20 = 0;
        local_24 = 0xff - ((local_48 + -200) * 0xff) / 0x28;
      }
      local_1c = (int)((local_1c + (uint)((0xff - local_50) * (0xff - local_1c)) / 0xff) * (int)local_28) / 0xff;
      local_20 = (int)((local_20 + (uint)((0xff - local_50) * (0xff - local_20)) / 0xff) * (int)local_28) / 0xff;
      local_24 = (int)((local_24 + (uint)((0xff - local_50) * (0xff - local_24)) / 0xff) * (int)local_28) / 0xff;
      fractal_58d9e(param_1,(int)(short)local_18,(int)(short)(ushort)local_1c, (int)(short)(ushort)local_20,(int)(short)(ushort)local_24);
      local_28 = local_18;
    }
  }
  return local_28;
}

/** A packed red, green, blue entry in the source palette. */
struct TerrainPaletteColor {
  unsigned char red;
  unsigned char green;
  unsigned char blue;
};

/** Palette and height samples used to shade a generated planet texture. */
struct TerrainShadeFrame {
  unsigned char *output;
  TerrainPaletteColor palette[128];
  const unsigned char *height_cursor;
  int x;
  int red_headroom;
  int green_headroom;
  int y;
  int height_band;
  int color_index;
  int blue;
  int height;
  int neighbor;
  int shade_band;
  int step_x;
  int step_y;
  int blue_headroom;
  int red;
  int green;
};

extern const unsigned char *terrain_height_map; /* DOS 0x210808 */

/** Converts a planet height map to shaded pixels and builds five palette bands.
 *  @note DOS VA 0x59224, 1054 bytes.
 */
void fractal_shade_terrain(int texture)
{
  TerrainShadeFrame frame;

  for (frame.color_index = 0; (short)frame.color_index < 128; frame.color_index++) {
    frame.palette[(short)frame.color_index].red = *(unsigned char *)((short)frame.color_index * 3 + texture + 0x184);
    frame.palette[(short)frame.color_index].green = *(unsigned char *)((short)frame.color_index * 3 + texture + 0x185);
    frame.palette[(short)frame.color_index].blue = *(unsigned char *)((short)frame.color_index * 3 + texture + 0x186);
  }

  // Sample 25 colors, then build two darker and two lighter copies.
  for (frame.color_index = 0; (short)frame.color_index < 25; frame.color_index++) {
    frame.red = frame.palette[(short)frame.color_index * 5 + 2].red;
    frame.green = frame.palette[(short)frame.color_index * 5 + 2].green;
    frame.blue = frame.palette[(short)frame.color_index * 5 + 2].blue;
    fractal_58d9e(texture, (short)(frame.color_index + 50), (short)frame.red, (short)frame.green, (short)frame.blue);
    fractal_58d9e(texture, (short)frame.color_index,
                  (short)((short)frame.red * 2 / 4),
                  (short)((short)frame.green * 2 / 4),
                  (short)((short)frame.blue * 2 / 4));
    fractal_58d9e(texture, (short)(frame.color_index + 25),
                  (short)((short)frame.red * 3 / 4),
                  (short)((short)frame.green * 3 / 4),
                  (short)((short)frame.blue * 3 / 4));
    frame.red_headroom = 255 - frame.red;
    frame.green_headroom = 255 - frame.green;
    frame.blue_headroom = 255 - frame.blue;
    fractal_58d9e(texture, (short)(frame.color_index + 100),
                  (short)((short)frame.red_headroom / 2 + (short)frame.red),
                  (short)((short)frame.green_headroom / 2 + (short)frame.green),
                  (short)((short)frame.blue_headroom / 2 + (short)frame.blue));
    fractal_58d9e(texture, (short)(frame.color_index + 75),
                  (short)((short)frame.red_headroom / 4 + (short)frame.red),
                  (short)((short)frame.green_headroom / 4 + (short)frame.green),
                  (short)((short)frame.blue_headroom / 4 + (short)frame.blue));
  }

  frame.output = *(unsigned char **)(texture + 0x304);
  frame.height_cursor = (const unsigned char *)terrain_height_map;
  for (frame.y = 0; (short)frame.y < *(short *)(texture + 0xc); frame.y++) {
    for (frame.x = 0; (short)frame.x < *(short *)(texture + 0xa); frame.x++) {
      frame.height = *frame.height_cursor++;
      frame.height_band = (short)frame.height * 24 / 255;

      // Wrap the two-pixel offset at each edge of the height map.
      frame.step_x = 2;
      if ((short)frame.x >= (*(int *)(texture + 8) >> 16) - 2)
        frame.step_x -= *(short *)(texture + 0xa);
      frame.step_y = 2;
      if ((short)frame.y >= (*(int *)(texture + 0xa) >> 16) - 2)
        frame.step_y -= *(short *)(texture + 0xc);
      frame.neighbor = terrain_height_map[((short)frame.y + (short)frame.step_y) * 256 + (short)frame.x + (short)frame.step_x];

      if ((short)frame.neighbor > (short)frame.height + 14)
        frame.shade_band = 100;
      else if ((short)frame.neighbor > (short)frame.height + 7)
        frame.shade_band = 75;
      else if ((short)frame.neighbor < (short)frame.height - 14)
        frame.shade_band = 0;
      else if ((short)frame.neighbor < (short)frame.height - 7)
        frame.shade_band = 25;
      else
        frame.shade_band = 50;

      if ((short)frame.height <= (int)DAT_0015c4f0)
        frame.shade_band = 50;
      frame.height_band += frame.shade_band;
      *frame.output++ = (unsigned char)frame.height_band;
    }
  }
}

/** @brief (not yet identified)
 *  @note DOS VA 0x59642, 104 bytes. */
void fractal_59642(int param_1)

{
  int local_18;
  byte *local_14;
  
  local_14 = (byte *)(DAT_00210808);
  for (local_18 = 0; local_18 < (*(int *)(param_1 + 8) >> 0x10) * (*(int *)(param_1 + 10) >> 0x10);
      local_18 = local_18 + 1) {
    *local_14 = *local_14 >> 1;
    if (*local_14 == 0) {
      *local_14 = *local_14 + 1;
    }
    local_14++;
  }
  awayteam_3bc19(1);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x596aa, 189 bytes. */
void fractal_596aa(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4,
                 undefined4 param_5)

{
  int local_1c;
  int local_18;
  char *local_14;
  
  for (local_18 = -(int)(short)param_4; local_18 < (short)param_4; local_18++) {
    for (local_1c = -(int)(short)param_4; local_1c < (short)param_4; local_1c++) {
      if (local_1c * local_1c + local_18 * local_18 < (int)(short)param_4 * (int)(short)param_4) {
        local_14 = (char *)(((short)param_2 + local_18 + 100) % (*(int *)(param_1 + 8) >> 0x10) + ((local_1c + (short)param_3 + 100) % (*(int *)(param_1 + 10) >> 0x10)) * 0x100 + DAT_00210808);
        *local_14 = *local_14 + -0x10;
      }
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x59767, 281 bytes. */
void fractal_59767(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4,
                 undefined4 param_5)

{
  int local_2c;
  uint local_28;
  byte *local_24;
  int local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  local_14 = (int)(short)param_4 * (int)(short)param_4;
  for (local_18 = (short)param_4 * -2; local_18 < (short)param_4 * 2; local_18++) {
    for (local_1c = -(int)(short)param_4; local_1c < (short)param_4; local_1c++) {
      local_20 = local_18 * local_18 >> 0x1f;
      local_20 = ((int)((local_18 * local_18 + local_20 * -4) - (uint)(local_20 << 1 < 0)) >> 2) + local_1c * local_1c;
      if (local_20 < local_14) {
        local_24 = (byte *)(DAT_00210808 + (local_18 + (short)param_2 + 100) % (*(int *)(param_1 + 8) >> 0x10) + (((short)param_3 + local_1c + 100) % (*(int *)(param_1 + 10) >> 0x10)) * 0x100);
        local_28 = *local_24;
        local_28 += (signed char)((int)(((int)(short)param_5 - (uint)local_28) * (local_14 - local_20)) / (local_14 * 2));
        *local_24 = local_28;
      }
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x59880, 231 bytes. */
void fractal_59880(undefined4 param_1,uint param_2,uint param_3,undefined4 param_4,undefined4 param_5
                 )

{
  uint uVar3;
  int local_20;
  char *local_1c;
  uint local_18;
  uint local_14;
  
  local_18 = param_2;
  local_14 = param_3;
  for (local_20 = 0; local_20 < (short)param_5; local_20++) {
    if (3 < *(byte *)((local_18 & 0xffff) + (local_14 & 0xffff) * 0x100 + DAT_00210808)) {
      local_1c = (char *)((local_18 & 0xffff) + (local_14 & 0xffff) * 0x100 + DAT_00210808);
      *local_1c = *local_1c + -4;
    }
    uVar3 = crt_rand();
    if ((uVar3 & 1) != 0) {
      local_18++;
    }
    else {
      if ((uVar3 & 2) != 0) {
        local_18 = local_18 - 1;
      }
    }
    if ((uVar3 & 4) != 0) {
      local_14++;
    }
    else {
      if ((uVar3 & 8) != 0) {
        local_14 = local_14 - 1;
      }
    }
    local_18 = (local_18 & 0xffff) % (uint)(*(undefined2 *)((char *)&DAT_00210802 + 2));
    local_14 = (local_14 & 0xffff) % (uint)DAT_00210806;
  }
  return;
}

/** @brief (inferred [inf]) contains the string "[dec] trivial body: memset((void *)((short)param_1 * 0x100 + DAT_00210808),(int)"
 *  @note DOS VA 0x59967, 51 bytes. */
void fractal_memset_wrapper(undefined4 param_1,undefined4 param_2,undefined4 param_3)

{
  memset((void *)((short)param_1 * 0x100 + DAT_00210808),(int)(short)param_3,(int)(short)param_2);
  return;
}

#define DAT_00210808 (*(int **)&DAT_00210808)
/** @brief (not yet identified)
 *  @note DOS VA 0x5999a, 973 bytes. */
void fractal_5999a(int param_1)

{
  short sVar1;
  short sVar2;
  uint uVar3;
  uint uVar4;
  undefined1 *local_44;
  int local_3c;
  int local_38;
  ushort local_34;
  int local_30;
  int local_2c;
  int local_28;
  byte *local_1c;
  ushort local_18;
  ushort local_14;
  
  DAT_00210808 = (int *)((undefined4)(*(byte **)(param_1 + 0x304)));
  memset(DAT_00210808,0xf0,(*(int *)(param_1 + 8) >> 0x10) * (*(int *)(param_1 + 10) >> 0x10));
  awayteam_3bc19(1);
  for (local_38 = 0; local_38 < (int)crt_rand() % 0x3c; local_38 = local_38 + 1) {
    local_14 = (ushort)crt_rand() & 0x7fff;
    local_18 = (ushort)crt_rand() & 0x7fff;
    (*(undefined2 *)((char *)&local_3c + 0)) = (ushort)crt_rand() & 0xff;
    local_34 = (ushort)crt_rand() & 0x1f;
    local_18 = (ushort)((int)(short)local_18 % (*(int *)(param_1 + 10) >> 0x10));
    local_14 = (ushort)((int)(short)local_14 % (*(int *)(param_1 + 8) >> 0x10));
    fractal_596aa(param_1,(int)(short)local_14,(int)(short)local_18,(int)(short)local_34, (int)(short)(ushort)local_3c);
  }
  awayteam_3bc19(1);
  crt_rand();
  for (local_38 = 0; local_38 < 0x50; local_38 = local_38 + 1) {
    local_14 = (ushort)crt_rand() & 0x7fff;
    local_18 = (ushort)crt_rand() & 0x7fff;
    (*(undefined2 *)((char *)&local_3c + 0)) = (ushort)crt_rand() & 0xff;
    local_34 = (ushort)crt_rand() & 0xf;
    local_18 = (ushort)((int)(short)local_18 % (*(int *)(param_1 + 10) >> 0x10));
    local_14 = (ushort)((int)(short)local_14 % (*(int *)(param_1 + 8) >> 0x10));
    fractal_596aa(param_1,(int)(short)local_14,(int)(short)local_18,(int)(short)local_34, (int)(short)(ushort)local_3c);
  }
  crt_rand();
  for (local_38 = 0; local_38 < 0x4b0; local_38 = local_38 + 1) {
    local_14 = (ushort)crt_rand() & 0x7fff;
    local_18 = (ushort)crt_rand() & 0x7fff;
    uVar3 = crt_rand();
    uVar4 = crt_rand();
    local_18 = (ushort)((int)(short)local_18 % (*(int *)(param_1 + 10) >> 0x10));
    local_14 = (ushort)((int)(short)local_14 % (*(int *)(param_1 + 8) >> 0x10));
    fractal_596aa(param_1,(int)(short)local_14,(int)(short)local_18,(int)(short)((int)uVar4 % 8), (int)(short)((ushort)uVar3 & 0xff));
  }
  awayteam_3bc19(1);
  local_44 = *(undefined1 **)(param_1 + 0x308);
  local_1c = (byte *)(DAT_00210808);
  for (sVar1 = 0; sVar1 < *(short *)(param_1 + 0xc); sVar1 = sVar1 + 1) {
    for (sVar2 = 0; sVar2 < *(short *)(param_1 + 10); sVar2 = sVar2 + 1) {
      local_30 = 2;
      if ((*(int *)(param_1 + 8) >> 0x10) + -2 <= (int)sVar2) {
        local_30 = 2 - (*(int *)(param_1 + 8) >> 0x10);
      }
      local_2c = 2;
      if ((*(int *)(param_1 + 10) >> 0x10) + -2 <= (int)sVar1) {
        local_2c = 2 - (*(int *)(param_1 + 10) >> 0x10);
      }
      local_28 = (uint)DAT_00210808[(int)sVar2 + (sVar1 + local_2c) * 0x100 + local_30] - (uint)*local_1c;
      if (0 < local_28) {
        local_28 = local_28 >> 1;
      }
      local_3c = local_28 + 0xc0;
      if (0xff < local_3c) {
        local_3c = 0xff;
      }
      if (local_3c < 0) {
        local_3c = 0;
      }
      *local_44 = (undefined1)local_3c;
      local_44 = local_44 + 1;
      local_1c = local_1c + 1;
    }
  }
  DAT_00210808 = (int *)(*(byte **)(param_1 + 0x308));
  fractal_59eb5(param_1,*(undefined4 *)(param_1 + 0x304));
  return;
}
#undef DAT_00210808

/** @brief (not yet identified)
 *  @note DOS VA 0x59d67, 334 bytes. */
void fractal_59d67(int param_1,undefined1 *param_2)

{
  int iVar3;
  int iVar2;
  int iVar1;
  int local_24;
  int local_20;
  int local_1c;
  int local_18;
  undefined1 *local_14;
  
  local_14 = param_2;
  for (local_20 = 0; local_20 < (*(int *)(param_1 + 10) >> 0x10) + -1; local_20++) {
    for (local_24 = 0; local_24 < *(int *)(param_1 + 8) >> 0x10; local_24++) {
      local_1c = local_24 + 2;
      if (*(int *)(param_1 + 8) >> 0x10 <= local_1c) {
        local_1c = local_1c - (*(int *)(param_1 + 8) >> 0x10);
      }
      iVar1 = local_20 * 0x100 + local_1c;
      local_1c--;
      if (local_1c < 0) {
        local_1c = local_1c + (*(int *)(param_1 + 8) >> 0x10);
      }
      iVar2 = local_20 * 0x100 + local_1c;
      local_1c--;
      if (local_1c < 0) {
        local_1c = local_1c + (*(int *)(param_1 + 8) >> 0x10);
      }
      iVar3 = local_1c + local_20 * 0x100;
      if (local_1c < 0) {
        local_1c = local_1c + (*(int *)(param_1 + 8) >> 0x10);
      }
      *local_14 = (signed char)((int)((uint)*(byte *)((int)DAT_00210808 + iVar1) +
                               (uint)*(byte *)(iVar2 + (int)DAT_00210808) + (uint)*(byte *)((int)DAT_00210808 + iVar3) + (uint)*(byte *)((int)DAT_00210808 + local_1c + local_20 * 0x100)) >> 2 );
      local_14++;
    }
  }
  DAT_00210808 = (undefined4)(param_2);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x59eb5, 278 bytes. */
void fractal_59eb5(int param_1,undefined1 *param_2)

{
  int local_24;
  int local_20;
  int local_1c;
  int local_18;
  undefined1 *local_14;
  
  local_14 = param_2;
  for (local_20 = 0; local_20 < (*(int *)(param_1 + 10) >> 0x10) + -1; local_20++) {
    for (local_24 = 0; local_24 < *(int *)(param_1 + 8) >> 0x10; local_24++) {
      local_1c = local_24 + 1;
      if (*(int *)(param_1 + 8) >> 0x10 == local_1c) {
        local_1c = local_1c - (*(int *)(param_1 + 8) >> 0x10);
      }
      *local_14 = (signed char)((int)((uint)*(byte *)((int)DAT_00210808 + local_20 * 0x100 + local_24) +
                               (uint)*(byte *)(local_20 * 0x100 + local_24 + (int)DAT_00210808 + 0x100) + (uint)*(byte *)(local_20 * 0x100 + local_1c + (int)DAT_00210808) + (uint)*(byte *)((int)DAT_00210808 + local_1c + local_20 * 0x100 + 0x100)) >> 2);
      local_14++;
    }
  }
  DAT_00210808 = (undefined4)(param_2);
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x59fcb, 439 bytes. */
void fractal_59fcb(int param_1,undefined1 *param_2)

{
  undefined1 *puStack_2c;
  int iVar10;
  short sVar9;
  short sVar8;
  short sVar7;
  short sVar6;
  short sVar5;
  short sVar4;
  short sVar3;
  short sVar2;
  short sVar1;
  
  puStack_2c = param_2;
  for (sVar8 = 0; (int)sVar8 < (*(int *)(param_1 + 10) >> 0x10) + -1; sVar8 = sVar8 + 1) {
    iVar10 = (int)DAT_00210808 + sVar8 * 0x100;
    for (sVar9 = 0; sVar9 < *(short *)(param_1 + 10); sVar9 = sVar9 + 1) {
      if ((sVar9 + -3) < 0) {
        sVar1 = sVar1 + *(short *)(param_1 + 10);
      }
      if ((sVar1 + -3) < 0) {
        sVar2 = sVar2 + *(short *)(param_1 + 10);
      }
      if ((sVar2 + -3) < 0) {
        sVar3 = sVar3 + *(short *)(param_1 + 10);
      }
      if ((sVar3 + -3) < 0) {
        sVar4 = sVar4 + *(short *)(param_1 + 10);
      }
      if ((sVar4 + -3) < 0) {
        sVar5 = sVar5 + *(short *)(param_1 + 10);
      }
      if ((sVar5 + -3) < 0) {
        sVar6 = sVar6 + *(short *)(param_1 + 10);
      }
      if ((sVar6 + -3) < 0) {
        sVar7 = sVar7 + *(short *)(param_1 + 10);
      }
      *puStack_2c = (signed char)((short)((ushort)*(byte *)(sVar9 + iVar10) +
                                   (ushort)*(byte *)(sVar1 + iVar10) + (ushort)*(byte *)(sVar2 + iVar10) + (ushort)*(byte *)(sVar3 + iVar10) + (ushort)*(byte *)(sVar4 + iVar10) + (ushort)*(byte *)(sVar5 + iVar10) + (ushort)*(byte *)(sVar6 + iVar10) + (ushort)*(byte *)(sVar7 + iVar10)) >> 3);
      puStack_2c = puStack_2c + 1;
    }
  }
  DAT_00210808 = (undefined4)(param_2);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x5a182, 381 bytes. */
void fractal_5a182(int param_1)

{
  uint uVar3;
  int iVar2;
  uint uVar1;
  int local_30;
  int local_2c;
  uint local_28;
  int local_24;
  uint local_20;
  uint local_1c;
  int local_18;
  int local_14;
  
  uVar1 = crt_rand();
  iVar2 = (int)((int)(*(int *)(param_1 + 10) >> 0x10) / 0x18);
  local_1c = uVar1 & 0x7f;
  for (local_2c = 0; local_2c < *(int *)(param_1 + 10) >> 0x10; local_2c = local_2c + iVar2) {
    uVar1 = crt_rand();
    uVar1 = (int)(local_1c * 3 + (uVar1 & 0x7f)) >> 2;
    for (local_24 = 0; local_24 < iVar2; local_24++) {
      fractal_memset_wrapper((int)(short)((short)local_2c + (short)local_24),*(int *)(param_1 + 8) >> 0x10, (int)(short)((int)(uVar1 * local_24 + (iVar2 - local_24) * local_1c) / iVar2));
    }
    local_1c = uVar1;
  }
  for (local_24 = 0; local_24 < 0x28; local_24++) {
    uVar1 = crt_rand();
    uVar3 = crt_rand();
    local_28 = (ushort)crt_rand() & 0x7f;
    local_20 = (ushort)crt_rand() & 7;
    (*(undefined2 *)((char *)&local_2c + 0)) = (short)(((uint)uVar3 & 0xffffffff00007fff) % (*(int *)(param_1 + 10) >> 0x10));
    local_30 = (short)(((uint)uVar1 & 0xffffffff00007fff) % (*(int *)(param_1 + 8) >> 0x10));
    fractal_59767(param_1,(int)local_30,(int)(short)local_2c,(int)(short)local_20, (int)(short)local_28);
  }
  fractal_59d67(param_1,*(undefined4 *)(param_1 + 0x308));
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x5a2ff, 618 bytes. */
void fractal_5a2ff(int param_1)

{
  char *local_40;
  char *local_3c;
  short local_38;
  int local_34;
  uint local_30;
  signed char local_2c;
  short local_28;
  short local_24;
  short local_1c;
  short local_18;
  short local_14;
  short sVar2;
  short sVar3;
  uint uVar4;
  
  local_30 = crt_rand() & 0x3f;
  for (local_34 = 0; (short)local_34 < *(short *)(param_1 + 0xc); local_34 = local_34 + (int)((int)(*(int *)(param_1 + 10) >> 0x10) / 0x18)) {
    local_18 = (ushort)crt_rand() & 0x3f;
    uVar4 = (int)(short)local_18 + (short)local_30 * 3 >> 2;
    for (sVar2 = 0; local_14 = (short)((int)(*(int *)(param_1 + 10) >> 0x10) / 0x18), sVar2 < local_14; sVar2++) {
      local_18 = (ushort)uVar4;
      fractal_memset_wrapper((int)(short)((short)local_34 + sVar2),*(int *)(param_1 + 8) >> 0x10, (int)(short)(((int)(short)local_18 * (int)sVar2 + (int)(short)local_30 * ((int)local_14 - (int)sVar2)) / (int)local_14 ));
    }
    local_30 = uVar4;
  }
  local_40 = (char *)(DAT_00210808);
  local_3c = (char *)(DAT_00210808 + 0x100);
  local_2c = (byte)crt_rand() & 3;
  local_28 = (short)(1 << local_2c) - 1;
  for (sVar2 = 0; (int)sVar2 < (*(int *)(param_1 + 10) >> 0x10) + -1; sVar2++) {
    for (sVar3 = 0; sVar3 < *(short *)(param_1 + 10); sVar3++) {
      uVar4 = crt_rand();
      if (((ushort)uVar4 & local_28) == 0) {
        local_2c = (byte)uVar4;
        *local_40 = *local_40 + (local_2c & 0x1f);
        *local_3c = *local_3c + (local_2c & 0x1f);
      }
      local_3c++;
      local_40++;
    }
  }
  fractal_59eb5(param_1,*(undefined4 *)(param_1 + 0x308));
  for (sVar2 = 0; sVar2 < (short)((ushort)crt_rand() & 0x7f); sVar2++) {
    local_38 = (ushort)crt_rand() & 0x7fff;
    (*(undefined2 *)((char *)&local_34 + 0)) = (ushort)crt_rand() & 0x7fff;
    local_24 = (ushort)crt_rand() & 0x7f;
    local_1c = (ushort)crt_rand() & 7;
    (*(undefined2 *)((char *)&local_34 + 0)) = (ushort)((int)(short)(ushort)local_34 % (*(int *)(param_1 + 10) >> 0x10));
    local_38 = (ushort)((int)(short)local_38 % (*(int *)(param_1 + 8) >> 0x10));
    fractal_59767(param_1,(int)(short)local_38,(int)(short)(ushort)local_34,(int)(short)local_1c, (int)(short)local_24);
  }
  fractal_59d67(param_1,*(undefined4 *)(param_1 + 0x304));
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x5a569, 384 bytes. */
void fractal_5a569(int param_1)

{
  uint uVar3;
  int iVar2;
  uint uVar1;
  int local_30;
  int local_2c;
  uint local_28;
  int local_24;
  uint local_20;
  uint local_1c;
  int local_18;
  int local_14;
  
  uVar1 = crt_rand();
  iVar2 = (int)((int)(*(int *)(param_1 + 10) >> 0x10) / 0x18);
  local_1c = uVar1 & 0x7f;
  for (local_2c = 0; local_2c < *(int *)(param_1 + 10) >> 0x10; local_2c = local_2c + iVar2) {
    uVar1 = crt_rand();
    uVar1 = (int)(local_1c * 3 + (uVar1 & 0x7f)) >> 2;
    for (local_24 = 0; local_24 < iVar2; local_24++) {
      fractal_memset_wrapper((int)(short)((short)local_2c + (short)local_24),*(int *)(param_1 + 8) >> 0x10, (int)(short)((int)(uVar1 * local_24 + (iVar2 - local_24) * local_1c) / iVar2));
    }
    local_1c = uVar1;
  }
  for (local_24 = 0; local_24 < 0xa0; local_24++) {
    uVar1 = crt_rand();
    uVar3 = crt_rand();
    local_20 = (ushort)crt_rand() & 0xf;
    local_28 = (ushort)crt_rand() & 0x7f;
    (*(undefined2 *)((char *)&local_2c + 0)) = (short)(((uint)uVar3 & 0xffffffff00007fff) % (*(int *)(param_1 + 10) >> 0x10));
    local_30 = (short)(((uint)uVar1 & 0xffffffff00007fff) % (*(int *)(param_1 + 8) >> 0x10));
    fractal_59880(param_1,(int)local_30,(int)(short)local_2c,(int)(short)local_28, (int)(short)local_20);
  }
  fractal_59d67(param_1,*(undefined4 *)(param_1 + 0x304));
  return;
}

void fractal_5a6e9(int param_1)

{
  int local_1d0;
  int local_1cc;
  uint local_1c8;
  byte abStack_1c4 [384];
  uint local_44;
  double local_40;
  int local_38;
  int local_34;
  int local_30;
  uint local_2c;
  uint local_28;
  int local_24;
  char *local_20;
  byte *local_1c;
  byte *local_18;
  int local_14;
  
  DAT_0015a4cc = (*(float *)&DAT_0015a4cc) * (float)(*(double *)&DAT_000f6514);
  local_40 = (double)(*(float *)&DAT_0015a4cc);
  *(int *)(param_1 + 0x10) = *(int *)(param_1 + 0x10) + 1;
  runtime_b1b79(*(undefined4 *)(param_1 + 0x10));
  DAT_00210808 = (undefined4)(*(char **)(param_1 + 0x308));
  fractal_588fb(param_1);
  DAT_00210808 = (undefined4)(*(char **)(param_1 + 0x304));
  for (local_44 = 0; (int)local_44 < 0x80; local_44 = local_44 + 1) {
    abStack_1c4[local_44 * 3] = *(byte *)(local_44 * 3 + param_1 + 0x184);
    abStack_1c4[local_44 * 3 + 1] = *(byte *)(local_44 * 3 + param_1 + 0x185);
    abStack_1c4[local_44 * 3 + 2] = *(byte *)(local_44 * 3 + param_1 + 0x186);
  }
  for (local_44 = 0; (int)local_44 < 0x80; local_44 = local_44 + 1) {
    local_1c8 = local_44 & 7;
    local_24 = (int)local_44 >> 3;
    local_1cc = (ushort)abStack_1c4[(local_24 * 8 + 4) * 3] + (short)((int)((0xff - (uint)abStack_1c4[(local_24 * 8 + 4) * 3]) * local_1c8) / 7);
    local_1d0 = (ushort)abStack_1c4[(local_24 * 8 + 4) * 3 + 1] + (short)((int)((0xff - (uint)abStack_1c4[(local_24 * 8 + 4) * 3 + 1]) * local_1c8) / 7);
    local_38 = 0xff - (uint)abStack_1c4[(local_24 * 8 + 4) * 3 + 2];
    local_14 = (uint)abStack_1c4[(local_24 * 8 + 4) * 3 + 2] + (int)(local_38 * local_1c8) / 7;
    fractal_58d9e(param_1,(int)(short)local_44,(int)local_1cc,(int)local_1d0,(int)(short)local_14);
  }
  local_20 = (char *)(DAT_00210808);
  local_1c = *(byte **)(param_1 + 0x304);
  local_18 = *(byte **)(param_1 + 0x308);
  for (local_30 = 0; local_30 < *(int *)(param_1 + 10) >> 0x10; local_30 = local_30 + 1) {
    for (local_34 = 0; local_34 < *(int *)(param_1 + 8) >> 0x10; local_34 = local_34 + 1) {
      local_2c = (uint)*local_1c;
      local_1c = local_1c + 1;
      if (((crt_rand() & 0xf) < (local_2c & 0xf)) && ((int)local_2c < 0xf0)) {
        local_2c = local_2c + 0x10;
      }
      local_2c = ((int)local_2c >> 4) << 3;
      local_28 = (uint)*local_18;
      local_18 = local_18 + 1;
      if (((crt_rand() & 0x1f) < (local_28 & 0x1f)) && ((int)local_28 < 0xe0)) {
        local_28 = local_28 + 0x20;
      }
      local_28 = (int)local_28 >> 5;
      *local_20 = (signed char)local_2c + (signed char)local_28;
      if (*local_20 == '\0') {
        *local_20 = '\x01';
      }
      local_20 = local_20 + 1;
    }
  }
  return;
}

undefined2 * fractal_5a9ea(int param_1)

{
  double local_3c;
  int local_24;
  undefined2 *local_20;
  undefined2 *local_18;
  undefined2 *local_14;
  double dVar1;
  double dVar2;
  void *pvVar3;
  undefined2 *puVar4;
  undefined4 extraout_EAX;
  undefined4 extraout_EDX;
  float10 fVar5;
  float10 fVar6;
  
  local_24 = 0;
  while( true ) {
    if (0x3b < local_24) {
      local_14 = (undefined2 *)(param_1 + 0x1c);
      puVar4 = local_14;
      for (local_20 = (undefined2 *)0xffffffc4; (int)local_20 < 0;
          local_20 = (undefined2 *)((int)local_20 + 1)) {
        local_18 = *(undefined2 **)((int)local_20 * 4 + param_1 + 0x184);
        for (local_24 = -0x3c; local_24 < 0x3c; local_24++) {
          dVar1 = (double)local_24 + (*(double *)&DAT_000f6537);
          dVar2 = (double)(int)local_20 + (*(double *)&DAT_000f6537);
          if ((*(double *)&DAT_000f653f) >= dVar2 * dVar2 + dVar1 * dVar1) {
            local_3c = (double)sqrt(((*(double *)&DAT_000f6547) - dVar1 * dVar1) - dVar2 * dVar2);
            fVar5 = (int)(runtime_b700e());
            sqrt(dVar1 * dVar1 + local_3c * local_3c);
            fVar6 = (int)(runtime_b700e());
            *local_18 = (short)(int)ROUND(fVar5);
            *local_14 = (short)(int)ROUND(fVar6);
          }
          else {
            *local_18 = 0xffff;
          }
          local_18++;
        }
        local_14++;
        puVar4 = local_20;
      }
      return puVar4;
    }
    pvVar3 = _ncalloc(0xf0,0xf6531);
    *(void **)(local_24 * 4 + param_1 + 0x94) = pvVar3;
    puVar4 = (undefined2 *)(local_24 * 4 + param_1);
    if (*(int *)(puVar4 + 0x4a) == 0) break;
    local_24++;
  }
  return puVar4;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x5abf4, 844 bytes. */
short * fractal_5abf4(int param_1,undefined4 param_2)

{
  short *local_30;
  int local_2c;
  int local_28;
  int local_24;
  short *local_20;
  short *local_1c;
  char *local_18;
  short *local_14;
  
  if (*(signed char *)(param_1 + 2) == (signed char)'\0') {
    fractal_5a9ea(param_1);
    *(undefined1 *)(param_1 + 2) = 1;
  }
  local_24 = *(int *)(param_1 + 0x14);
  *(undefined2 *)(local_24 + 0xa804) = 0x78;
  local_18 = (char *)(local_24 + 0xa808);
  *(undefined2 *)(local_24 + 0xa806) = 0x78;
  if ((signed char)param_2 == '\0') {
    local_1c = (short *)(param_1 + 0x1c);
    for (local_20 = (short *)0xffffffc4; (int)local_20 < 0; local_20 = (short *)((int)local_20 + 1)) {
      local_28 = *local_1c;
      local_24 = *(int *)(param_1 + 0x14);
      local_14 = *(short **)((int)local_20 * 4 + param_1 + 0x184);
      for (local_2c = -0x3c; local_2c < 0x3c; local_2c = local_2c + 1) {
        if (*local_14 != -1) {
          *local_18 = *(signed char *)(local_24 + local_28 * 0x100 + 4 +
                               ((int)*local_14 + (*(int *)(param_1 + 0x18) >> 0x10) & 0xffU));
        }
        local_18 = local_18 + 1;
        local_14 = local_14 + 1;
      }
      local_1c = local_1c + 1;
    }
    local_30 = (short *)(param_1 + 0x92);
    local_1c = (short *)(param_1 + 0x92);
    for (local_20 = (short *)0x0; (int)local_20 < 0x3c; local_20 = (short *)((int)local_20 + 1)) {
      local_28 = *local_1c;
      local_24 = *(int *)(param_1 + 0x14);
      local_14 = *(short **)((0x3b - (int)local_20) * 4 + param_1 + 0x94);
      for (local_2c = -0x3c; local_2c < 0x3c; local_2c = local_2c + 1) {
        if (*local_14 != -1) {
          *local_18 = *(signed char *)(local_24 + (0xa8 - local_28) * 0x100 + 4 +
                               ((int)*local_14 + (*(int *)(param_1 + 0x18) >> 0x10) & 0xffU));
        }
        local_18 = local_18 + 1;
        local_14 = local_14 + 1;
      }
      local_30 = local_20;
      local_1c = local_1c + -1;
    }
  }
  else {
    local_1c = (short *)(param_1 + 0x1c);
    for (local_20 = (short *)0xffffffc4; (int)local_20 < 0; local_20 = (short *)((int)local_20 + 1)) {
      local_28 = *local_1c;
      local_24 = *(int *)(param_1 + 0x14);
      local_14 = *(short **)((int)local_20 * 4 + param_1 + 0x184);
      for (local_2c = -0x3c; local_2c < 0x3c; local_2c = local_2c + 1) {
        if (*local_14 == -1) {
          *local_18 = (signed char)param_2;
        }
        else {
          *local_18 = *(signed char *)(local_24 + local_28 * 0x100 + 4 +
                               ((int)*local_14 + (*(int *)(param_1 + 0x18) >> 0x10) & 0xffU));
        }
        local_18 = local_18 + 1;
        local_14 = local_14 + 1;
      }
      local_1c = local_1c + 1;
    }
    local_30 = (short *)(param_1 + 0x92);
    local_1c = (short *)(param_1 + 0x92);
    for (local_20 = (short *)0x0; (int)local_20 < 0x3c; local_20 = (short *)((int)local_20 + 1)) {
      local_28 = *local_1c;
      local_24 = *(int *)(param_1 + 0x14);
      local_14 = *(short **)((0x3b - (int)local_20) * 4 + param_1 + 0x94);
      for (local_2c = -0x3c; local_2c < 0x3c; local_2c = local_2c + 1) {
        if (*local_14 == -1) {
          *local_18 = (signed char)param_2;
        }
        else {
          *local_18 = *(signed char *)(local_24 + (0xa8 - local_28) * 0x100 + 4 +
                               ((int)*local_14 + (*(int *)(param_1 + 0x18) >> 0x10) & 0xffU));
        }
        local_18 = local_18 + 1;
        local_14 = local_14 + 1;
      }
      local_30 = local_20;
      local_1c = local_1c + -1;
    }
  }
  return local_30;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x5af40, 33 bytes. */
void fractal_5af40(int param_1)

{
  *(short *)(param_1 + 0x1a) = (short)(g_game_clock >> 4);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x5af61, 96 bytes. */
void fractal_5af61(int param_1)

{
  void *pvVar2;
  undefined2 *puVar1;
  
  pvVar2 = _ncalloc(0x10004,0xf6584);
  *(void **)(param_1 + 0x14) = pvVar2;
  puVar1 = *(undefined2 **)(param_1 + 0x14);
  *puVar1 = 0x100;
  puVar1[1] = 0xa8;
  return;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x1183cc.
 *  @note DOS VA 0x5afc1, 61 bytes.
 *  @note Merged from the DOS and Mac builds (control flow 97% identical).
 */
void fractal_5afc1(int param_1)

{
  if (*(int *)(param_1 + 0x14) != 0) {
    sprite_free(*(undefined4 *)(param_1 + 0x14),"..\\astro\\fractal.cpp",0x8cf);
    *(undefined4 *)(param_1 + 0x14) = 0;
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x5affe, 36 bytes. */
int fractal_5affe(int param_1)

{
  return *(int *)(param_1 + 0x14) + 0xa804;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x5b022, 27 bytes. */
void fractal_5b022(int param_1,short param_2)

{
  *(short *)(param_1 + 0xe) = *(short *)(param_1 + 0xe) + param_2;
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x5b03d, 399 bytes. */
void fractal_5b03d(int param_1)

{
  byte local_14;
  byte *local_38;
  int local_3c;
  byte abStack_bc [128];
  short sVar7;
  short sVar6;
  short sVar5;
  short sVar4;
  short sVar3;
  short sVar2;
  byte *pbVar1;
  
  for (local_3c = 0; local_3c < 0x80; local_3c++) {
    sVar4 = 16000;
    sVar3 = 0;
    local_38 = &DAT_0020f6e8;
    for (sVar2 = 0; sVar2 < 0x100; sVar2++) {
      sVar5 = (ushort)*(byte *)(local_3c * 3 + param_1 + 0x184) - (ushort)*local_38;
      if (sVar5 < 0) {
        sVar5 = -sVar5;
      }
      pbVar1 = local_38 + 2;
      sVar6 = (ushort)*(byte *)(local_3c * 3 + param_1 + 0x185) - (ushort)local_38[1];
      if (sVar6 < 0) {
        sVar6 = -sVar6;
      }
      local_38 = local_38 + 3;
      sVar7 = (ushort)*(byte *)(local_3c * 3 + param_1 + 0x186) - (ushort)*pbVar1;
      if (sVar7 < 0) {
        sVar7 = -sVar7;
      }
      sVar7 = sVar5 + sVar6 + sVar7;
      if (sVar7 < sVar4) {
        sVar3 = sVar2;
        sVar4 = sVar7;
      }
    }
    local_14 = (byte)sVar3;
    abStack_bc[local_3c] = local_14;
  }
  local_38 = (byte *)(*(int *)(param_1 + 0x14) + 4);
  for (local_3c = 0; local_3c < 0xa800; local_3c++) {
    *local_38 = abStack_bc[*local_38];
    local_38++;
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x5b1f0, 26 bytes. */
undefined1 fractal_5b1f0(void)

{
  return 0;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x5b20c, 238 bytes. */
void fractal_5b20c(undefined4 param_1,undefined4 param_2,undefined4 param_3,float *param_4)

{
  int local_30;
  int local_2c;
  float local_28;
  float local_24;
  float local_20;
  float local_1c;
  float local_18;
  float local_14;
  
  fractal_5b2fa(&local_18,&local_14,(int)(short)param_1);
  fractal_5b2fa(&local_20,&local_1c,(int)(short)param_2);
  fractal_5b2fa(&local_28,&local_24,(int)(short)param_3);
  *param_4 = local_20 * local_18 * local_28 + local_14 * local_24;
  param_4[1] = local_1c * local_28;
  param_4[2] = local_20 * local_14 * local_28 - local_18 * local_24;
  param_4[3] = local_20 * local_18 * local_24 - local_14 * local_28;
  param_4[4] = local_1c * local_24;
  param_4[5] = local_20 * local_14 * local_24 + local_18 * local_28;
  param_4[6] = local_1c * local_18;
  param_4[7] = -local_20;
  param_4[8] = local_1c * local_14;
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x5b2fa, 242 bytes. */
void fractal_5b2fa(float *param_1,float *param_2,undefined4 param_3)

{
  
  (*(undefined2 *)((char *)&param_3 + 0)) = (ushort)param_3 & 0x3fff;
  if ((((ushort)param_3) & 0x1000) == 0) {
    if ((((ushort)param_3) & 0x2000) == 0) {
      *param_1 = *(float *)(&DAT_0015c4f4 + (0x1000 - (short)(ushort)param_3) * 4);
      *param_2 = *(float *)(&DAT_0015c4f4 + (short)(ushort)param_3 * 4);
    }
    else {
      *param_1 = -*(float *)(&DAT_0015c4f4 + (0x3000 - (short)(ushort)param_3) * 4);
      *param_2 = -*(float *)(&DAT_001544f4 + (short)(ushort)param_3 * 4);
    }
  }
  else if ((((ushort)param_3) & 0x2000) == 0) {
    *param_1 = *(float *)(&DAT_001584f4 + (short)(ushort)param_3 * 4);
    *param_2 = -*(float *)(&DAT_0015c4f4 + (0x2000 - (short)(ushort)param_3) * 4);
  }
  else {
    *param_1 = -*(float *)(&DAT_001504f4 + (short)(ushort)param_3 * 4);
    *param_2 = *(float *)(&DAT_0015c4f4 + (0x4000 - (short)(ushort)param_3) * 4);
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x5b3ec, 150 bytes. */
void fractal_5b3ec(float *param_1,float *param_2,float *param_3)

{
  *param_1 = param_2[2] * param_3[6] + *param_2 * *param_3 + param_2[1] * param_3[3];
  param_1[1] = param_2[2] * param_3[7] + *param_2 * param_3[1] + param_2[1] * param_3[4];
  param_1[2] = param_2[2] * param_3[8] + *param_2 * param_3[2] + param_2[1] * param_3[5];
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x5b482, 146 bytes. */
int fractal_5b482(int param_1,int param_2)

{
  int iStack_18;
  
  if (param_1 < param_2) {
    param_2 = (param_1 << 0xe) / param_2;
    iStack_18 = param_2 + ((0x4000 - param_2) * param_2) / 0xb400 >> 3;
  }
  else {
    param_1 = (param_2 << 0xe) / param_1;
    iStack_18 = 0x1000 - (param_1 + ((0x4000 - param_1) * param_1) / 0xb400 >> 3);
  }
  return iStack_18;
}

int fractal_5b482(...);
/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x5b514, 251 bytes. */
int fractal_5b514(int param_1,int param_2)

{
  int iStack_20;
  uint local_1c;
  uint local_18;
  int iStack_14;
  
  if (param_1 == 0) {
    if (param_2 < 0) {
      iStack_20 = 0x2000;
    }
    else {
      iStack_20 = 0;
    }
  }
  else if (param_2 == 0) {
    if (param_1 < 0) {
      iStack_20 = 0x3000;
    }
    else {
      iStack_20 = 0x1000;
    }
  }
  else {
    local_1c = -1 < param_1;
    if (!local_1c) {
      param_1 = -param_1;
    }
    local_18 = param_2 < 0;
    if (local_18) {
      param_2 = -param_2;
    }
    iStack_14 = fractal_5b482(param_1,param_2);
    if ((short)iStack_14 == 0) {
      if (local_18) {
        iStack_20 = 0x2000;
      }
      else {
        iStack_20 = 0;
      }
    }
    else {
      if (local_1c) {
        if (local_18) {
          iStack_14 = iStack_14 + 0x1000;
        }
      }
      else if (local_18) {
        iStack_14 = iStack_14 + 0x2000;
      }
      else {
        iStack_14 = 0x4000 - iStack_14;
      }
      iStack_20 = iStack_14;
    }
  }
  return iStack_20;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x5b60f, 105 bytes. */
void fractal_5b60f(float *param_1,short param_2,short param_3,short param_4)

{
  float fStack_20;
  float fStack_1c;
  float fStack_18;
  float fStack_14;
  
  fractal_5b2fa(&fStack_18,&fStack_14,(int)param_3);
  fractal_5b2fa(&fStack_20,&fStack_1c,(int)param_4);
  param_1[2] = (float)param_2 * fStack_20;
  *param_1 = fStack_18 * (float)param_2 * fStack_1c;
  param_1[1] = fStack_14 * (float)param_2 * fStack_1c;
  return;
}
