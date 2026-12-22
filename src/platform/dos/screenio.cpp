/** @file screenio.cpp */

#define NOPROTO_sound_is_playing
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

/** Engineering environment record (freed by mech_engineering_destroyed); +0xac is a toggled byte flag here. [asm] Was Ghidra DAT_001896a0 (DOS 0x1896a0). */
#define g_engineering_env (DAT_001896a0)

char sound_is_playing(...);
struct ScrItem { char p0[4]; int a4; int a8; int ac; int a10; char p14[8]; int a1c; void *a20; int a24; char p28[8]; const char *a30; char p34[4]; int a38; char p3c[8]; void *a44; char a48; char p49[3]; void *a4c; char p50[4]; };
struct ScrWin { char p[4]; ScrItem *items; };
struct ScrRec14 { int w[0x14 / 4]; };
struct ScrRec1c { int w[0x1c / 4]; };
struct ScrRec30 { int w[0x30 / 4]; };
struct ScrRec40 { int w[0x40 / 4]; };
struct ScrRec58 { int w[0x58 / 4]; };
struct ScrRec68 { int w[0x68 / 4]; };
struct ScrGlobal { char p0[0x78]; ScrRec1c *r78; ScrRec40 *r7c; char p80[4]; ScrRec14 *r84; ScrRec30 *r88; ScrRec40 *r8c; ScrRec68 *r90; ScrRec40 *r94; ScrRec68 *r98; ScrRec1c *r9c; ScrRec58 *ra0; int *ia4; };

/** @brief (inferred [inf]) contains the string "DEBUG: Tristate"
 *  @note Mac TrekGame.ppc: 0x19215c.
 *  @note DOS VA 0x29621, 365 bytes. */
void screenio_debug_tristate(ScrWin *win, unsigned int lo, unsigned int hi, int *cur)
{
  unsigned int i;
  ScrRec40 *p;
  for (i = lo; i <= hi; i++) {
    p = &(*(ScrGlobal **)&g_space_env_ptr)->r94[i];
    p->w[0xf] = 0;
    win->items[*cur].a1c = 8;
    win->items[*cur].a20 = p;
    win->items[*cur].a4 = (*(ScrGlobal **)&g_space_env_ptr)->r94[i].w[6];
    win->items[*cur].a8 = (*(ScrGlobal **)&g_space_env_ptr)->r94[i].w[7];
    win->items[*cur].ac = (*(ScrGlobal **)&g_space_env_ptr)->r94[i].w[8];
    win->items[*cur].a10 = (*(ScrGlobal **)&g_space_env_ptr)->r94[i].w[9];
    win->items[*cur].a30 = "DEBUG: Tristate";
    win->items[*cur].a38 = 0;
    win->items[*cur].a48 = 1;
    win->items[*cur].a4c = (void *)awayteam_draw_animated_image;
    (*cur)++;
  }
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x2978e, 334 bytes. */
void screenio_2978e(ScrWin *win, int index, int *cur)
{
  ScrRec40 *p;
  p = &(*(ScrGlobal **)&g_space_env_ptr)->r94[index];
  p->w[0xf] = 0;
  win->items[*cur].a1c = 8;
  win->items[*cur].a20 = p;
  win->items[*cur].a4 = (*(ScrGlobal **)&g_space_env_ptr)->r94[index].w[6];
  win->items[*cur].a8 = (*(ScrGlobal **)&g_space_env_ptr)->r94[index].w[7];
  win->items[*cur].ac = (*(ScrGlobal **)&g_space_env_ptr)->r94[index].w[8];
  win->items[*cur].a10 = (*(ScrGlobal **)&g_space_env_ptr)->r94[index].w[9];
  win->items[*cur].a30 = "DEBUG: Tristate";
  win->items[*cur].a38 = 0;
  win->items[*cur].a48 = 1;
  win->items[*cur].a4c = (void *)awayteam_draw_animated_image;
  (*cur)++;
}

/** @brief (inferred [inf]) contains the string "Other screen selection"
 *  @note Mac TrekGame.ppc: 0x1922d0.
 *  @note DOS VA 0x298dc, 338 bytes. */
void screenio_other_screen_selection(ScrWin *win, unsigned int lo, unsigned int hi, int *cur)
{
  unsigned int i;
  ScrRec40 *p;
  for (i = lo; i <= hi; i++) {
    p = &(*(ScrGlobal **)&g_space_env_ptr)->r7c[i];
    *(char *)p = 0;
    win->items[*cur].a1c = 5;
    win->items[*cur].a20 = p;
    win->items[*cur].a24 = (*(ScrGlobal **)&g_space_env_ptr)->ia4[3];
    win->items[*cur].a4 = (*(ScrGlobal **)&g_space_env_ptr)->r7c[i].w[10];
    win->items[*cur].a8 = (*(ScrGlobal **)&g_space_env_ptr)->r7c[i].w[11];
    win->items[*cur].ac = (*(ScrGlobal **)&g_space_env_ptr)->r7c[i].w[12];
    win->items[*cur].a10 = (*(ScrGlobal **)&g_space_env_ptr)->r7c[i].w[13];
    win->items[*cur].a30 = "Other screen selection";
    win->items[*cur].a38 = 0;
    (*cur)++;
  }
}

/** @brief (inferred [inf]) contains the string "DEBUG: Hilight"
 *  @note Mac TrekGame.ppc: 0x19244c.
 *  @note DOS VA 0x29a2e, 322 bytes. */
void screenio_debug_hilight(ScrWin *win, unsigned int lo, unsigned int hi, int *cur)
{
  unsigned int i;
  ScrRec1c *p;
  for (i = lo; i <= hi; i++) {
    p = &(*(ScrGlobal **)&g_space_env_ptr)->r9c[i];
    *(char *)p = 0;
    p->w[6] = 0;
    win->items[*cur].a1c = 10;
    win->items[*cur].a20 = p;
    win->items[*cur].a4 = (*(ScrGlobal **)&g_space_env_ptr)->r9c[i].w[1];
    win->items[*cur].a8 = (*(ScrGlobal **)&g_space_env_ptr)->r9c[i].w[2];
    win->items[*cur].ac = (*(ScrGlobal **)&g_space_env_ptr)->r9c[i].w[3];
    win->items[*cur].a10 = (*(ScrGlobal **)&g_space_env_ptr)->r9c[i].w[4];
    win->items[*cur].a30 = "DEBUG: Hilight";
    win->items[*cur].a38 = (int)checkbox_switch_on;
    (*cur)++;
  }
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x192598.
 *  @note DOS VA 0x29b70, 366 bytes. */
void screenio_29b70(ScrWin *win, unsigned int lo, unsigned int hi, int *cur)
{
  unsigned int i;
  ScrRec40 *p;
  for (i = lo; i <= hi; i++) {
    p = &(*(ScrGlobal **)&g_space_env_ptr)->r8c[i];
    ((char *)p)[1] = 0;
    p->w[1] = 0;
    win->items[*cur].a1c = 1;
    win->items[*cur].a20 = p;
    win->items[*cur].a24 = (*(ScrGlobal **)&g_space_env_ptr)->ia4[1];
    win->items[*cur].a4 = (*(ScrGlobal **)&g_space_env_ptr)->r8c[i].w[8];
    win->items[*cur].a8 = (*(ScrGlobal **)&g_space_env_ptr)->r8c[i].w[9];
    win->items[*cur].ac = (*(ScrGlobal **)&g_space_env_ptr)->r8c[i].w[10];
    win->items[*cur].a10 = (*(ScrGlobal **)&g_space_env_ptr)->r8c[i].w[11];
    win->items[*cur].a30 = "DEBUG: Button";
    win->items[*cur].a38 = (int)button_press;
    (*cur)++;
  }
}

/** @brief (inferred [inf]) contains the string "DEBUG: TxtButton"
 *  @note DOS VA 0x29cde, 396 bytes. */
void screenio_debug_txtbutton(ScrWin *win, unsigned int lo, unsigned int hi, int *cur)
{
  unsigned int i;
  ScrRec58 *p;
  for (i = lo; i <= hi; i++) {
    p = &(*(ScrGlobal **)&g_space_env_ptr)->ra0[i];
    ((char *)p)[1] = 0;
    p->w[1] = 0;
    p->w[0x10] = 0;
    p->w[0x11] = 0;
    p->w[0x12] = 0;
    p->w[0x13] = 0;
    win->items[*cur].a1c = 11;
    win->items[*cur].a20 = p;
    win->items[*cur].a24 = (*(ScrGlobal **)&g_space_env_ptr)->ia4[1];
    win->items[*cur].a4 = (*(ScrGlobal **)&g_space_env_ptr)->ra0[i].w[8];
    win->items[*cur].a8 = (*(ScrGlobal **)&g_space_env_ptr)->ra0[i].w[9];
    win->items[*cur].ac = (*(ScrGlobal **)&g_space_env_ptr)->ra0[i].w[10];
    win->items[*cur].a10 = (*(ScrGlobal **)&g_space_env_ptr)->ra0[i].w[11];
    win->items[*cur].a30 = "DEBUG: TxtButton";
    win->items[*cur].a38 = (int)menu_button_press;
    (*cur)++;
  }
}

/** @brief (not yet identified)
 *  @note DOS VA 0x29e6a, 300 bytes. */
void screenio_29e6a(ScrWin *win, unsigned int lo, unsigned int hi, int *cur)
{
  unsigned int i;
  for (i = lo; i <= hi; i++) {
    win->items[*cur].a1c = 2;
    win->items[*cur].a20 = &(*(ScrGlobal **)&g_space_env_ptr)->r84[i];
    win->items[*cur].a4 = (*(ScrGlobal **)&g_space_env_ptr)->r84[i].w[0];
    win->items[*cur].a8 = (*(ScrGlobal **)&g_space_env_ptr)->r84[i].w[1];
    win->items[*cur].ac = (*(ScrGlobal **)&g_space_env_ptr)->r84[i].w[2];
    win->items[*cur].a10 = (*(ScrGlobal **)&g_space_env_ptr)->r84[i].w[3];
    win->items[*cur].a30 = "DEBUG: Text";
    win->items[*cur].a38 = 0;
    (*cur)++;
  }
}

/** @brief (not yet identified)
 *  @note DOS VA 0x29f96, 267 bytes. */
void screenio_29f96(ScrWin *win, int index, int *cur)
{
  win->items[*cur].a1c = 2;
  win->items[*cur].a20 = &(*(ScrGlobal **)&g_space_env_ptr)->r84[index];
  win->items[*cur].a4 = (*(ScrGlobal **)&g_space_env_ptr)->r84[index].w[0];
  win->items[*cur].a8 = (*(ScrGlobal **)&g_space_env_ptr)->r84[index].w[1];
  win->items[*cur].ac = (*(ScrGlobal **)&g_space_env_ptr)->r84[index].w[2];
  win->items[*cur].a10 = (*(ScrGlobal **)&g_space_env_ptr)->r84[index].w[3];
  win->items[*cur].a30 = "DEBUG: Text";
  win->items[*cur].a38 = 0;
  (*cur)++;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x192890.
 *  @note DOS VA 0x2a0a1, 300 bytes. */
void screenio_2a0a1(ScrWin *win, unsigned int lo, unsigned int hi, int *cur)
{
  unsigned int i;
  for (i = lo; i <= hi; i++) {
    win->items[*cur].a1c = 12;
    win->items[*cur].a20 = &(*(ScrGlobal **)&g_space_env_ptr)->r84[i];
    win->items[*cur].a4 = (*(ScrGlobal **)&g_space_env_ptr)->r84[i].w[0];
    win->items[*cur].a8 = (*(ScrGlobal **)&g_space_env_ptr)->r84[i].w[1];
    win->items[*cur].ac = (*(ScrGlobal **)&g_space_env_ptr)->r84[i].w[2];
    win->items[*cur].a10 = (*(ScrGlobal **)&g_space_env_ptr)->r84[i].w[3];
    win->items[*cur].a30 = "DEBUG: Text";
    win->items[*cur].a38 = 0;
    (*cur)++;
  }
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x2a1cd, 267 bytes. */
void screenio_2a1cd(ScrWin *win, int index, int *cur)
{
  win->items[*cur].a1c = 12;
  win->items[*cur].a20 = &(*(ScrGlobal **)&g_space_env_ptr)->r84[index];
  win->items[*cur].a4 = (*(ScrGlobal **)&g_space_env_ptr)->r84[index].w[0];
  win->items[*cur].a8 = (*(ScrGlobal **)&g_space_env_ptr)->r84[index].w[1];
  win->items[*cur].ac = (*(ScrGlobal **)&g_space_env_ptr)->r84[index].w[2];
  win->items[*cur].a10 = (*(ScrGlobal **)&g_space_env_ptr)->r84[index].w[3];
  win->items[*cur].a30 = "DEBUG: Text";
  win->items[*cur].a38 = 0;
  (*cur)++;
}

/** @brief (inferred [inf]) contains the string "DEBUG: Gauge"
 *  @note Mac TrekGame.ppc: 0x192c44.
 *  @note DOS VA 0x2a2d8, 417 bytes. */
void screenio_debug_gauge(ScrWin *win, unsigned int lo, unsigned int hi, int *cur)
{
  unsigned int i;
  ScrRec30 *p;
  for (i = lo; i <= hi; i++) {
    p = &(*(ScrGlobal **)&g_space_env_ptr)->r88[i];
    p->w[0] = 0;
    p->w[1] = 0;
    p->w[2] = -1;
    p->w[3] = -1;
    p->w[9] = 0;
    p->w[0xb] = 0;
    win->items[*cur].a1c = 4;
    win->items[*cur].a20 = p;
    win->items[*cur].a4 = (*(ScrGlobal **)&g_space_env_ptr)->r88[i].w[4];
    win->items[*cur].a8 = (*(ScrGlobal **)&g_space_env_ptr)->r88[i].w[5];
    win->items[*cur].ac = (*(ScrGlobal **)&g_space_env_ptr)->r88[i].w[4] + 0x77;
    win->items[*cur].a10 = (*(ScrGlobal **)&g_space_env_ptr)->r88[i].w[5] + 0x11;
    win->items[*cur].a30 = "DEBUG: Gauge";
    if (((*(ScrGlobal **)&g_space_env_ptr)->r88[i].w[6] & 0x40) != 0)
      win->items[*cur].a38 = (int)util_28aef;
    else
      win->items[*cur].a38 = (int)util_28a66;
    (*cur)++;
  }
}

/** @brief (inferred [inf]) contains the string "DEBUG: Toggle"
 *  @note Mac TrekGame.ppc: 0x192df4.
 *  @note DOS VA 0x2a479, 291 bytes. */
void screenio_debug_toggle(ScrWin *win, int index, int *cur)
{
  ScrRec68 *p;
  p = &(*(ScrGlobal **)&g_space_env_ptr)->r90[index];
  *(char *)p = 0;
  p->w[1] = 0;
  win->items[*cur].a1c = 7;
  win->items[*cur].a20 = p;
  win->items[*cur].a4 = (*(ScrGlobal **)&g_space_env_ptr)->r90[index].w[12];
  win->items[*cur].a8 = (*(ScrGlobal **)&g_space_env_ptr)->r90[index].w[13];
  win->items[*cur].ac = (*(ScrGlobal **)&g_space_env_ptr)->r90[index].w[14];
  win->items[*cur].a10 = (*(ScrGlobal **)&g_space_env_ptr)->r90[index].w[15];
  win->items[*cur].a30 = "DEBUG: Toggle";
  win->items[*cur].a38 = (int)toggle_draw_pressed;
  (*cur)++;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x2a59c, 307 bytes. */
void screenio_2a59c(ScrWin *win, int index, int *cur)
{
  ScrRec40 *p;
  p = &(*(ScrGlobal **)&g_space_env_ptr)->r7c[index];
  *(char *)p = 0;
  win->items[*cur].a1c = 5;
  win->items[*cur].a20 = p;
  win->items[*cur].a24 = (*(ScrGlobal **)&g_space_env_ptr)->ia4[3];
  win->items[*cur].a4 = (*(ScrGlobal **)&g_space_env_ptr)->r7c[index].w[10];
  win->items[*cur].a8 = (*(ScrGlobal **)&g_space_env_ptr)->r7c[index].w[11];
  win->items[*cur].ac = (*(ScrGlobal **)&g_space_env_ptr)->r7c[index].w[12];
  win->items[*cur].a10 = (*(ScrGlobal **)&g_space_env_ptr)->r7c[index].w[13];
  win->items[*cur].a30 = "DEBUG: Tag";
  win->items[*cur].a38 = 0;
  (*cur)++;
}

/** @brief (inferred [inf]) contains the string "DEBUG: Pic"
 *  @note Mac TrekGame.ppc: 0x192f34.
 *  @note DOS VA 0x2a6cf, 252 bytes. */
void screenio_debug_pic(ScrWin *win, int index, int *cur)
{
  win->items[*cur].a1c = 6;
  win->items[*cur].a20 = &(*(ScrGlobal **)&g_space_env_ptr)->r78[index];
  win->items[*cur].a4 = (*(ScrGlobal **)&g_space_env_ptr)->r78[index].w[0];
  win->items[*cur].a8 = (*(ScrGlobal **)&g_space_env_ptr)->r78[index].w[1];
  win->items[*cur].ac = (*(ScrGlobal **)&g_space_env_ptr)->r78[index].w[2];
  win->items[*cur].a10 = (*(ScrGlobal **)&g_space_env_ptr)->r78[index].w[3];
  win->items[*cur].a30 = "DEBUG: Pic";
  win->items[*cur].a38 = 0;
  (*cur)++;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x192704.
 *  @note DOS VA 0x2a7cb, 335 bytes. */
void screenio_2a7cb(ScrWin *win, int index, int *cur)
{
  ScrRec40 *p;
  p = &(*(ScrGlobal **)&g_space_env_ptr)->r8c[index];
  ((char *)p)[1] = 0;
  p->w[1] = 0;
  win->items[*cur].a1c = 1;
  win->items[*cur].a20 = p;
  win->items[*cur].a24 = (*(ScrGlobal **)&g_space_env_ptr)->ia4[1];
  win->items[*cur].a4 = (*(ScrGlobal **)&g_space_env_ptr)->r8c[index].w[8];
  win->items[*cur].a8 = (*(ScrGlobal **)&g_space_env_ptr)->r8c[index].w[9];
  win->items[*cur].ac = (*(ScrGlobal **)&g_space_env_ptr)->r8c[index].w[10];
  win->items[*cur].a10 = (*(ScrGlobal **)&g_space_env_ptr)->r8c[index].w[11];
  win->items[*cur].a30 = "DEBUG: Button";
  win->items[*cur].a38 = (int)button_press;
  (*cur)++;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x2a91a, 365 bytes. */
void screenio_2a91a(ScrWin *win, int index, int *cur)
{
  ScrRec58 *p;
  p = &(*(ScrGlobal **)&g_space_env_ptr)->ra0[index];
  ((char *)p)[1] = 0;
  p->w[1] = 0;
  p->w[0x10] = 0;
  p->w[0x11] = 0;
  p->w[0x12] = 0;
  p->w[0x13] = 0;
  win->items[*cur].a1c = 11;
  win->items[*cur].a20 = p;
  win->items[*cur].a24 = (*(ScrGlobal **)&g_space_env_ptr)->ia4[1];
  win->items[*cur].a4 = (*(ScrGlobal **)&g_space_env_ptr)->ra0[index].w[8];
  win->items[*cur].a8 = (*(ScrGlobal **)&g_space_env_ptr)->ra0[index].w[9];
  win->items[*cur].ac = (*(ScrGlobal **)&g_space_env_ptr)->ra0[index].w[10];
  win->items[*cur].a10 = (*(ScrGlobal **)&g_space_env_ptr)->ra0[index].w[11];
  win->items[*cur].a30 = "DEBUG: TxtButton";
  win->items[*cur].a38 = (int)menu_button_press;
  (*cur)++;
}

/** @brief (inferred [inf]) contains the string "DEBUG: Sensor"
 *  @note Mac TrekGame.ppc: 0x1931b8.
 *  @note DOS VA 0x2aa87, 268 bytes. */
void screenio_debug_sensor(ScrWin *win, int index, int *cur)
{
  win->items[*cur].a1c = 9;
  win->items[*cur].a20 = &(*(ScrGlobal **)&g_space_env_ptr)->r98[index];
  win->items[*cur].a4 = (*(ScrGlobal **)&g_space_env_ptr)->r98[index].w[6];
  win->items[*cur].a8 = (*(ScrGlobal **)&g_space_env_ptr)->r98[index].w[7];
  win->items[*cur].ac = (*(ScrGlobal **)&g_space_env_ptr)->r98[index].w[8];
  win->items[*cur].a10 = (*(ScrGlobal **)&g_space_env_ptr)->r98[index].w[9];
  win->items[*cur].a30 = "DEBUG: Sensor";
  win->items[*cur].a38 = 0;
  (*cur)++;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x2ab93, 101 bytes. */
void screenio_2ab93(ScrWin *win, unsigned int lo, unsigned int hi)
{
  unsigned int i;
  for (i = lo; i <= hi - 1U; i++)
    win->items[i].a44 = &win->items[i + 1];
  win->items[hi].a44 = &win->items[lo];
}

/** @brief (inferred [inf]) contains the string "Undefined item type!"
 *  @note Mac TrekGame.ppc: 0x193340.
 *  @note DOS VA 0x2abf8, 337 bytes. */
void screenio_undefined_item_type(ScrItem *self)
{
  ScrItem *cur;
  char *p1;
  char *p10;
  char *p11;
  cur = (ScrItem *)self->a44;
  for (; cur != self; cur = (ScrItem *)cur->a44) {
    if (cur->a24 != 0) {
      if (!sound_is_playing(cur->a24))
        sound_play(cur->a24, adminmnu_get_dat_102ac4());
    }
    switch ((unsigned int)cur->a1c) {
    case 1:
      p1 = (char *)cur->a20;
      if (p1[1] != (char)0) {
        *(int *)(p1 + 4) = 0;
        button_press(p1);
      }
      break;
    case 10:
      p10 = (char *)cur->a20;
      if (*p10 != (char)0) {
        *(int *)(p10 + 0x18) = 0;
        checkbox_switch_off(p10);
      }
      break;
    case 11:
      p11 = (char *)cur->a20;
      if (p11[1] != (char)0) {
        *(int *)(p11 + 4) = 0;
        menu_button_press(p11);
      }
      break;
    default:
      mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Undefined item type!", "..\\lib\\screenio.cpp", 0x45e);
      mono_print("ITEM ID %d\n", cur->a1c);
      return;
    }
  }
}

#ifndef HAVE_BLK_8
#define HAVE_BLK_8 1
struct BLK_8 { unsigned long d[2]; };
#endif
/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x2ad49, 167 bytes. */
void screenio_2ad49(int param_1)

{
  *(bool *)(g_engineering_env + 0xac) = *(signed char *)(g_engineering_env + 0xac) == (signed char)'\0';
  if (*(signed char *)(g_engineering_env + 0xac) != (signed char)'\0') {
    *(undefined4 *)(param_1 + 0x60) = *(undefined4 *)(*(int *)(g_engineering_env + 0x84) + 0x2c);
    *(undefined4 *)(param_1 + 100) = *(undefined4 *)(*(int *)(g_engineering_env + 0x84) + 0x30);
  }
  else {
    *(undefined4 *)(param_1 + 0x60) = *(undefined4 *)(*(int *)(g_engineering_env + 0x84) + 0x30);
    *(undefined4 *)(param_1 + 100) = *(undefined4 *)(*(int *)(g_engineering_env + 0x84) + 0x2c);
  }
  toggle_draw_released(param_1);
  return;
}

