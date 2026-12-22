/** @file scanner.cpp */

#define NOPROTO_scanner_set_flag
#define NOPROTO_scanner_clear_flag
#define NOPROTO_scanner_92b94
#define NOPROTO_scanner_dorsal_fore
#define NOPROTO_scanner_92b4e
#define NOPROTO_scanner_92fe9
#define NOPROTO_scanner_932db

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
#include "space_env.h"

#pragma pack(1)
/** The ships of the running combat. */
struct SpaceShipList {
  uint count;
  uint field_0x4[3];
  int ships[8];                     /* +0x10 */
};
/** The ring of scanner messages of one ship (0x30c bytes). [asm] 0x92bc8 */
struct ScannerMessages {
  char text[15][51];
  char field_0x2fd[7];
  int next;                         /* +0x304: line written next */
  int first;                        /* +0x308: oldest line */
};
#pragma pack()

/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] Was Ghidra DAT_001896a4 (DOS 0x1896a4). */
#define g_space_env_ptr (DAT_001896a4)

/** Current ship object compared against in the damage_* routines. [asm] Was Ghidra DAT_001896a8 (DOS 0x1896a8). */
#define g_player_ship (DAT_001896a8)

/** Set to 3 during space initialisation. [inf] Was Ghidra DAT_00210e18 (DOS 0x210e18). */
#define g_space_init_mode (DAT_00210e18)

/** Non-zero while ship explosions need updating. [inf] Was Ghidra DAT_00167f90 (DOS 0x167f90). */
#define g_ship_explosion_active (DAT_00167f90)

/** Scanner row/entry table used by scanner_chodak_warship and scanner_dorsal_fore. [inf] Was Ghidra DAT_00166434 (DOS 0x166434). */
#define g_scanner_row_table (DAT_00166434)

/** Currently displayed scanner target (cleared when it changes). [inf] Was Ghidra DAT_00211348 (DOS 0x211348). */
#define g_scanner_target (DAT_00211348)

/** Scanner ship pointer A (texture/AI info tested before drawing). [inf] Was Ghidra DAT_00211378 (DOS 0x211378). */
#define g_scanner_ship_a (DAT_00211378)

/** 0x21-byte scanner line buffer (current). [inf] Was Ghidra DAT_0021134c (DOS 0x21134c). */
#define g_scanner_line_cur (DAT_0021134c)

/** 0x21-byte scanner line buffer (previous copy). [inf] Was Ghidra DAT_0020f9c7 (DOS 0x20f9c7). */
#define g_scanner_line_prev (DAT_0020f9c7)

/** Scanner ship pointer B. [inf] Was Ghidra DAT_00211374 (DOS 0x211374). */
#define g_scanner_ship_b (DAT_00211374)

/** Double divisor in the 'Pwr: %3.2f MW' readout. [inf] Was Ghidra DAT_000fc72a (DOS 0xfc72a). */
#define g_scanner_power_divisor (DAT_000fc72a)

/** Double divisor in the '%1.2f' readouts. [inf] Was Ghidra DAT_000fc758 (DOS 0xfc758). */
#define g_scanner_unit_divisor (DAT_000fc758)

/** Label text drawn at (0x1a0,0x1c3). [inf] Was Ghidra DAT_000fc752 (DOS 0xfc752). */
#define g_scanner_label_a (DAT_000fc752)

/** Label text drawn at (0x1af,0x1c3). [inf] Was Ghidra DAT_000fc754 (DOS 0xfc754). */
#define g_scanner_label_b (DAT_000fc754)

/** Label text drawn at (0x1cb,0x1c3). [inf] Was Ghidra DAT_000fc756 (DOS 0xfc756). */
#define g_scanner_label_c (DAT_000fc756)

/** Per-row cached value A (compared before redrawing). [inf] Was Ghidra DAT_0021134d (DOS 0x21134d). */
#define g_scanner_cache_a (DAT_0021134d)

/** Per-row cached value B (cleared on redraw). [inf] Was Ghidra DAT_0021134e (DOS 0x21134e). */
#define g_scanner_cache_b (DAT_0021134e)

/** Non-zero when the dorsal/fore scanner is active. [inf] Was Ghidra DAT_00167eec (DOS 0x167eec). */
#define g_scanner_dorsal_active (DAT_00167eec)

/** Table of scanner grid cell indices (dword per cell). [dec] Was Ghidra DAT_00167f1c (DOS 0x167f1c). */
#define g_scanner_grid_cells (DAT_00167f1c)

/** Divisor in the '%4.2f' dorsal readout. [inf] Was Ghidra DAT_000fc76d (DOS 0xfc76d). */
#define g_scanner_dorsal_divisor (DAT_000fc76d)

/** Double divisor in the '%.2f' dorsal readout. [inf] Was Ghidra DAT_000fc77c (DOS 0xfc77c). */
#define g_scanner_dorsal_unit_divisor (DAT_000fc77c)

/** Label drawn at (0x233,0x161) in the dorsal view. [inf] Was Ghidra DAT_000fc77a (DOS 0xfc77a). */
#define g_scanner_dorsal_label (DAT_000fc77a)

/** Message queue buffer ('MsgQ', 0x2184 bytes). [dec] Was Ghidra DAT_00211370 (DOS 0x211370). */
#define g_scanner_msg_queue (DAT_00211370)

/** Bit set of scanner flags (scanner_set_flag / scanner_clear_flag). [dec] Was Ghidra DAT_0021137c (DOS 0x21137c). */
#define g_scanner_flags (DAT_0021137c)

/** Last value shown by scanner_92fe9 (change detection). [inf] Was Ghidra DAT_00167ee8 (DOS 0x167ee8). */
#define g_scanner_last_value (DAT_00167ee8)
int runtime_b0b03(...);
void scanner_92b94(void);

int runtime_b2daa(...);
float runtime_b7f00(int angle);
int runtime_b80bc(float x, float y);
float runtime_b81ec(float *a, float *b);
float runtime_b8228(float *v);
int runtime_b83b8(...);
int runtime_b84b8(...);
int runtime_b884c(...);
int runtime_bfbd0(...);
void scanner_dorsal_fore(void);
void scanner_92b4e(void);
uint scanner_92fe9(void);
void scanner_932db(void);

extern char * PTR_s_Chodak_Warship_00167ef0;

/** Draws one side's readout of the scanner: ship name, the unit the weapon points at with its power, range, heading, relative
 *  speed, own speed and shields, then the glow of the eleven system gauges (palette entries, reloaded when one changed).
 *  @param view 0 the enemy, 1 the player's ship, 0x10 forget the last target. @note [asm] DOS VA 0x91ebb, 2002 bytes. */
void scanner_chodak_warship(int view)
{
  int gauge;
  char *rows;
  int target;
  int other;
  int units;
  float system_gauges[32];
  char text[52];
  int changed;
  int cell;
  int i;
  int entry;
  char red;
  char green;

  gauge = 0;
  rows = (char *)&g_scanner_row_table;
  if (view == 0x10) {
    g_scanner_target = 0;
    return;
  }
  awayteam_save_draw_state();
  awayteam_select_font(0);
  awayteam_set_text_colors(0xad,0);
  if (view == 0) {
    target = *(int *)&g_Combat_211380->field_0xc;
    other = *(int *)&g_Combat_211380->field_0x4;
    gauge = g_scanner_ship_a;
    if (target == 0 || gauge == 0 || *(int *)(target + 0x564) == 0) {
      memset(&g_scanner_line_cur,0,0x21);
      memcpy(&g_scanner_line_prev,&g_scanner_line_cur,0x21);
      cpputils_show_palette();
      return;
    }
    units = *(int *)(*(int *)(target + 0x564) + 0x20);
    camera_target_system_gauges(units,system_gauges);
    scanner_92f63(rows + 0xa0,(Menu *)(&PTR_s_Chodak_Warship_00167ef0)[*(int *)(target + 0x15) >> 0x18],0);
  }
  else {
    target = *(int *)&g_Combat_211380->field_0x4;
    other = *(int *)&g_Combat_211380->field_0xc;
    gauge = g_scanner_ship_b;
    if (target == 0 || gauge == 0 || *(int *)(target + 0x564) == 0 || texture_8ac6f(target) || *(int *)(target + 0x24) != 0 ||
        (((bool)(*(int *)(*(int *)&g_Combat_211380->field_0xc + 0x2a) & 0x80)) ? 1 : 0)) {
      memset(&g_scanner_line_cur,0,0x21);
      memcpy(&g_scanner_line_prev,&g_scanner_line_cur,0x21);
      cpputils_show_palette();
      return;
    }
    units = *(int *)(*(int *)(target + 0x564) + 0x20);
    camera_own_system_gauges(units,system_gauges);
    cell = scanner_grid_cell_class(other,target);
    cpputils_fill_rect(0x102,0x1a6,0x17c,0x1ae,0);
    if (*(int *)(target + 0x15) >> 0x18 == 0 || *(int *)(target + 0x15) >> 0x18 == 4) {
      if (g_ship_explosion_active) {
        scanner_92f63(rows + 0xa0,(Menu *)(&PTR_s_Chodak_Warship_00167ef0)[*(int *)(target + 0x15) >> 0x18],0);
      }
      else {
        scanner_92f63(rows + 0xa0,(Menu *)"Alien vessel",0);
      }
    }
    else {
      scanner_92f63(rows + 0xa0,(Menu *)(&PTR_s_Chodak_Warship_00167ef0)[*(int *)(target + 0x15) >> 0x18],0);
    }
    if (cell >= 0 && cell <= 5) {
      runtime_b0b03(text,"%s",(char *)(cell * 0x9c + units));
      screen_draw_text_alias(0xea,0x1a6,(Menu *)text);
      runtime_b0b03(text,"Pwr: %3.2f MW",*(int *)(cell * 0x9c + units + 0x30) / 1.334);
      screen_draw_text_alias(0x140,0x1a6,(Menu *)text);
      awayteam_update_span_bounds(0x102,0x1a6,0x17c,0x1ae);
    }
    if (((bool)(*(int *)(*(int *)&g_Combat_211380->field_0xc + 0x2b) & 1)) ? 1 : 0) {
      memset(&system_gauges[18],0,0x38);
    }
  }
  if (other != 0) {
    float range = runtime_b81ec((float *)(target + 300),(float *)(other + 300));
    float mark;
    float bearing;
    Vec3f delta;
    float speed;

    runtime_b0b03(text,"%d",(int)(range * 27.0f));
    scanner_92f63(rows + 0x64,(Menu *)text,0xa9);
    screen_draw_text_alias(0x1bd,0x153,(Menu *)"Km");
    scanner_bearing_to_ship(other,target,&bearing,&mark);
    runtime_b0b03(text,"%3d",(int)runtime_b7f00(*(int *)(target + 0x150)));
    scanner_92f63(rows + 0x78,(Menu *)text,0xa9);
    screen_draw_text_alias(0x1a5,0x18b,(Menu *)"MK");
    runtime_b0b03(text,"%3d",(int)runtime_b7f00(*(int *)(target + 0x154)));
    screen_draw_text_alias(0x1b8,0x18b,(Menu *)text);
    delta.x = *(float *)(other + 0x138) - *(float *)(target + 0x138);
    delta.y = *(float *)(other + 0x13c) - *(float *)(target + 0x13c);
    delta.z = *(float *)(other + 0x140) - *(float *)(target + 0x140);
    speed = runtime_b8228((float *)&delta);
    if (runtime_b884c(other + 0x138,target + 0x138) == 1) {
      speed = -speed;
    }
    runtime_b0b03(text,"%1.2f",speed / 1000.0);
    scanner_92f63(rows + 0x8c,(Menu *)text,0xa9);
    runtime_b0b03(text,"%.2f",*(float *)(target + 0x194) / 1000.0);
    screen_draw_text_alias(0x1a0,0x1c3,(Menu *)&g_scanner_label_a);
    screen_draw_text_alias(0x1af,0x1c3,(Menu *)&g_scanner_label_b);
    screen_draw_text_alias(0x1b8,0x1c3,(Menu *)text);
    screen_draw_text_alias(0x1cb,0x1c3,(Menu *)&g_scanner_label_c);
    scanner_92cc3(*(undefined4 *)(target + 0x1c));
  }
  awayteam_restore_draw_state();
  if (g_scanner_target != target) {
    g_scanner_target = target;
    changed = 1;
    memset(&g_scanner_line_cur,0,0x21);
  }
  else {
    changed = 0;
  }
  for (i = 0; i < 11; i++) {
    green = (unsigned char)(system_gauges[i * 2] * 31.0f);
    red = (unsigned char)(system_gauges[i * 2 + 1] * 31.0f);
    if (red != '\0') {
      red += 0x1f;
    }
    if (green != '\0') {
      green += 0x1f;
    }
    entry = i * 3;
    if (red != *(char *)&(&g_scanner_line_cur)[entry]) {
      (&g_scanner_line_cur)[entry] = red;
      changed = 1;
    }
    if (green != *(char *)&(&g_scanner_cache_a)[entry]) {
      (&g_scanner_cache_a)[entry] = green;
      changed = 1;
    }
    (&g_scanner_cache_b)[entry] = 0;
  }
  if (changed != 0) {
    memcpy(&g_scanner_line_prev,&g_scanner_line_cur,0x21);
    cpputils_show_palette();
  }
}

extern char * PTR_s_Dorsal_Fore_00167f3c;
/** A ship as the scanner reads it: only the fields used here have names. */
struct ScannerUnit;
struct ScannerShip {
  byte unknown_000[0x20];
  ScannerUnit *units;               /**< +0x20 its engineering units */
  int destroyed;                    /**< +0x24 */
  byte unknown_028[0x128];
  int mark;                         /**< +0x150 heading angles */
  int bearing;                      /**< +0x154 */
  byte unknown_158[0x3c];
  float speed;                      /**< +0x194 */
};
/** One engineering unit of a ship (0x9c bytes). */
struct ScannerUnit {
  byte unknown_00[0x30];
  int power;                        /**< +0x30 */
  byte unknown_34[0x2c];
  int damage;                       /**< +0x60 */
  byte unknown_64[0x38];
};
#define SCANNER_TARGET (*(ScannerShip **)&g_Combat_211380->field_0x4)
#define SCANNER_OWN    (*(ScannerShip **)&g_Combat_211380->field_0xc)

/** @brief Draws the tactical screen's shield lamps and buttons (when they are active), then the scanner rows of our ship:
 *  the energy of the shield facing the target, heading, mark and speed.
 *  @note [asm] DOS VA 0x9268d, 1217 bytes. */
void scanner_dorsal_fore(void)
{
  char text[52];
  ScannerShip *target;
  ScannerShip *own;
  ScannerUnit *units;
  PanelTextRow *rows;
  int facing;

  target = SCANNER_TARGET;
  own = SCANNER_OWN;
  if (target == 0 || own == 0) {
    g_space->cyclers[0].state = 2;
    g_space->cyclers[1].state = 2;
    g_space->cyclers[2].state = 2;
    g_space->cyclers[3].state = 2;
    g_space->cyclers[4].state = 2;
    g_space->cyclers[5].state = 2;
    g_space->cyclers[6].state = 2;
    g_space->cyclers[7].state = 2;
  }
  if (g_scanner_dorsal_active != 0) {
    units = (*(ScannerShip **)&g_player_ship)->units;
    if (units[13].damage != 0) {
      g_space->cyclers[0].state = 1;
    }
    if (units[14].damage != 0) {
      g_space->cyclers[1].state = 1;
    }
    if (units[15].damage != 0) {
      g_space->cyclers[2].state = 1;
    }
    if (units[16].damage != 0) {
      g_space->cyclers[3].state = 1;
    }
    if (units[17].damage != 0) {
      g_space->cyclers[4].state = 1;
    }
    if (units[18].damage != 0) {
      g_space->cyclers[5].state = 1;
    }
    if (units[19].damage != 0) {
      g_space->cyclers[6].state = 1;
    }
    if (units[20].damage != 0) {
      g_space->cyclers[7].state = 1;
    }
    awayteam_draw_animated_image(g_space->cyclers);
    awayteam_draw_animated_image(&g_space->cyclers[1]);
    awayteam_draw_animated_image(&g_space->cyclers[2]);
    awayteam_draw_animated_image(&g_space->cyclers[3]);
    awayteam_draw_animated_image(&g_space->cyclers[4]);
    awayteam_draw_animated_image(&g_space->cyclers[5]);
    awayteam_draw_animated_image(&g_space->cyclers[6]);
    awayteam_draw_animated_image(&g_space->cyclers[7]);
    panel_button_draw(g_space->panels[*(int *)&g_space_init_mode].controls[16].indicator);
    panel_button_draw(g_space->panels[*(int *)&g_space_init_mode].controls[17].indicator);
    panel_button_draw(g_space->panels[*(int *)&g_space_init_mode].controls[18].indicator);
  }
  if (own != 0) {
    rows = (PanelTextRow *)&g_scanner_row_table;
    awayteam_save_draw_state();
    awayteam_select_font(0);
    awayteam_set_text_colors(0xad,0);
    if (SCANNER_TARGET != 0 && SCANNER_TARGET->destroyed == 0) {
      facing = scanner_92fe9();
      scanner_92f63(rows,(&PTR_s_Dorsal_Fore_00167f3c)[facing],0xa9);
      units = (*(ScannerShip **)&g_player_ship)->units;
      runtime_b0b03(text,"%4.2f",units[((int *)&g_scanner_grid_cells)[facing]].power / (*(double *)&g_scanner_dorsal_divisor));
      scanner_92f63(&rows[1],text,0xa9);
      screen_draw_text_alias(0x23e,0x140,"MW");
    }
    scanner_92ec0(&rows[2],(int)runtime_b7f00(own->bearing),0xa9);
    scanner_92ec0(&rows[3],(int)runtime_b7f00(own->mark),0xa9);
    runtime_b0b03(text,"%.2f",own->speed / *(double *)&g_scanner_dorsal_unit_divisor);
    scanner_92f63(&rows[4],text,0xa9);
    screen_draw_text_alias(0x233,0x161,(char *)&g_scanner_dorsal_label);
    awayteam_restore_draw_state();
  }
}

/** @brief (not yet identified)
 *  @note DOS VA 0x92b4e, 70 bytes. */
void scanner_92b4e(void)

{
  g_scanner_msg_queue = (undefined4)(_ncalloc(0x2184,"MsgQ","..\\space\\scanner.cpp",0x3d6));
  memset(g_scanner_msg_queue,0,4);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x92b94, 52 bytes. */
void scanner_92b94(void)

{
  sprite_free(g_scanner_msg_queue,"..\\space\\scanner.cpp",0x3e5);
  g_scanner_msg_queue = 0;
  return;
}

void scanner_92bc8(int ship,char *text)
{
  ScannerMessages *log;

  if (g_scanner_msg_queue == 0) {
    scanner_92b4e();
  }
  if ((*(int *)&g_scanner_flags & 1 << ship) == 0) {
    log = (ScannerMessages *)(g_scanner_msg_queue + ship * 0x30c);
    runtime_b2daa(log->text[log->next],text,0x32);
    ++log->next;
    if (log->next >= 15) {
      log->next -= 15;
    }
    if (log->next == log->first) {
      ++log->first;
      if (log->first >= 15) {
        log->first -= 15;
      }
    }
  }
}

void scanner_set_flag(int param_1)

{
  *(uint *)&g_scanner_flags |= 1 << param_1;
}

void scanner_clear_flag(int param_1)

{
  *(uint *)&g_scanner_flags &= ~(1 << param_1);
}

void scanner_92cc3(int param_1)

{
  int local_20;
  int local_1c;
  int local_18;
  int local_14;

  if (g_scanner_msg_queue != 0) {
    local_1c = g_scanner_msg_queue + param_1 * 0x30c;
    local_18 = *(int *)(local_1c + 0x308) + -1;
    local_14 = *(int *)(local_1c + 0x308) + -2;
    if (local_18 < 0) {
      local_18 += 0xf;
    }
    if (local_14 < 0) {
      local_14 += 0xf;
    }
    awayteam_update_span_bounds(0x82,0x1b8,0x17f,0x1da);
    cpputils_fill_rect(0x82,0x1b8,0x17f,0x1da,0);
    if (*(signed char *)(*(int *)(local_1c + 0x308) * 0x33 + local_1c) != (signed char)'\0') {
      screen_draw_text_alias(0x82,0x1d0,(Menu *)(*(int *)(local_1c + 0x308) * 0x33 + local_1c));
    }
    if (*(signed char *)(local_18 * 0x33 + local_1c) != (signed char)'\0') {
      screen_draw_text_alias(0x82,0x1c4,(Menu *)(local_18 * 0x33 + local_1c));
    }
    if (*(signed char *)(local_14 * 0x33 + local_1c) != (signed char)'\0') {
      screen_draw_text_alias(0x82,0x1b8,(Menu *)(local_14 * 0x33 + local_1c));
    }
    if ((int)(*(int *)(local_1c + 0x300) - g_game_clock) > 0) {
      local_20 = *(int *)(local_1c + 0x300) - g_game_clock;
    }
    else {
      local_20 = -(*(int *)(local_1c + 0x300) - g_game_clock);
    }
    if (0x8868 < local_20) {
      *(int *)(local_1c + 0x300) = g_game_clock;
    }
    if ((int)g_game_clock > *(int *)(local_1c + 0x300)) {
      *(int *)(local_1c + 0x308) = *(int *)(local_1c + 0x308) + 1;
      if ((((*(int *)(local_1c + 0x308) == 0xf) && (*(int *)(local_1c + 0x304) == 0)) || (*(int *)(local_1c + 0x308) == *(int *)(local_1c + 0x304)))) {
        *(int *)(local_1c + 0x308) = *(int *)(local_1c + 0x308) + -1;
        if ((*(int *)(local_1c + 0x308) < 0)) {
          *(int *)(local_1c + 0x308) = *(int *)(local_1c + 0x308) + 0xf;
        }
      }
      *(int *)(local_1c + 0x300) = g_game_clock + 0x48;
      if (*(int *)(local_1c + 0x308) >= 0xf) {
        *(int *)(local_1c + 0x308) = *(int *)(local_1c + 0x308) + -0xf;
      }
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x92ec0, 163 bytes. */
void scanner_92ec0(int *param_1,undefined4 param_2,undefined4 param_3)

{
  runtime_b0b03(param_1[4],"%d",param_2);
  cpputils_fill_rect(*param_1 + 1,param_1[1] + 1,param_1[2],param_1[3],param_3);
  if (param_1[4] != 0) {
    screen_draw_text_alias(*param_1 + 1,param_1[1] + 2,(Menu *)param_1[4]);
  }
  awayteam_update_span_bounds(*param_1 + 1,param_1[1] + 2,param_1[2] + 1,param_1[3] + 2);
  return;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x14de9c.
 *  @note DOS VA 0x92f63, 134 bytes.
 *  @note Merged from the DOS and Mac builds (control flow 94% identical). Mac call -> DOS call: compat_mac_19a068 -> awayteam_update_span_bounds, inflate_1874fc -> screen_draw_text_alias.
 */
void scanner_92f63(int *param_1,Menu *param_2,undefined4 param_3)

{
  cpputils_fill_rect(*param_1 + 1,param_1[1] + 1,param_1[2],param_1[3],param_3);
  if (param_2 != (Menu *)0x0) {
    screen_draw_text_alias(*param_1 + 1,param_1[1] + 2,param_2);
  }
  awayteam_update_span_bounds(*param_1 + 1,param_1[1] + 2,param_1[2] + 1,param_1[3] + 2);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x92fe9, 721 bytes. */
uint scanner_92fe9(void)

{
  int local_1c;
  undefined4 local_18;
  uint uVar1;
  
  local_1c = 0;
  local_18 = 0;
  uVar1 = 0;
  if (*(int *)&g_Combat_211380->field_0x4 != 0) {
    local_1c = *(int *)&g_Combat_211380->field_0x4 + 300;
  }
  if (*(int *)&g_Combat_211380->field_0xc != 0) {
    local_18 = *(undefined4 *)&g_Combat_211380->field_0xc;
  }
  uVar1 = texture_8aac1(local_18,local_1c);
  if (g_scanner_last_value != uVar1) {
    mono_print("<%d>\n",uVar1);
  }
  g_scanner_last_value = uVar1;
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x3c) = 2;
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x7c) = 2;
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0xbc) = 2;
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0xfc) = 2;
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x13c) = 2;
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x17c) = 2;
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x1bc) = 2;
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x1fc) = 2;
  switch(uVar1) {
  case 0:
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x3c) = 0;
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0xbc) = 0;
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x1bc) = 0;
    break;
  case 1:
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x7c) = 0;
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0xbc) = 0;
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x1bc) = 0;
    break;
  case 2:
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x13c) = 0;
    break;
  case 3:
  case 5:
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x7c) = 0;
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0xfc) = 0;
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x1fc) = 0;
    break;
  case 4:
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x17c) = 0;
    break;
  case 6:
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x3c) = 0;
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0xfc) = 0;
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x1fc) = 0;
    break;
  case 7:
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x7c) = 0;
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0xfc) = 0;
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x1fc) = 0;
    break;
  }
  return uVar1;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x932db, 242 bytes. */
void scanner_932db(void)
{
  char *line;
  int ship;
  char text[256];
  char *end;
  int i;

  for (i = 0; (uint)i < *(uint *)g_Combat_211380; i++) {
    ship = ((SpaceShipList *)g_Combat_211380)->ships[i];
    if (*(int *)(ship + 0x14) != 0) {
      strcpy(text,*(char **)(ship + 0x14));
      line = text;
      while ((end = (char *)runtime_bfbd0(line,"\\n")) != 0) {
        *end++ = 0;
        *end++ = 0;
        if (*line) {
          scanner_92bc8(*(undefined4 *)(ship + 0x1c),line);
        }
        while (*end == ' ') {
          *end++ = 0;
        }
        line = end;
      }
      if (*line) {
        scanner_92bc8(*(undefined4 *)(ship + 0x1c),line);
      }
    }
  }
}

/** @brief (not yet identified)
 *  @note DOS VA 0x933cd, 351 bytes. */
void scanner_bearing_to_ship(int param_1,int param_2,int *param_3,int *param_4)

{
  float r2[3];
  float r1[3];
  float m[12];
  float b[3];
  float a[3];
  float *pos2;
  float *pos1;

  pos1 = (float *)(param_1 + 300);
  pos2 = (float *)(param_2 + 300);
  a[0] = pos2[0] - pos1[0];
  a[1] = pos1[2] - pos2[2];
  a[2] = pos2[1] - pos1[1];
  b[0] = a[2];
  b[1] = 0.0;
  b[2] = -a[0];
  runtime_b83b8(*(undefined4 *)((char *)pos1 + 0x24),*(undefined4 *)((char *)pos1 + 0x28),*(undefined4 *)((char *)pos1 + 0x2c),m);
  runtime_b84b8(r1,a,m);
  runtime_b84b8(r2,b,m);
  a[0] = r1[0];
  a[2] = r1[2];
  a[1] = 0.0;
  *param_3 = runtime_b80bc(r1[0],r1[2]);
  if (0x2000 < *param_3) {
    *param_3 = *param_3 + -0x4000;
  }
  if (*param_3 < 0) {
    *param_3 = *param_3 + 0x4000;
  }
  *param_4 = runtime_b80bc(-r1[1],runtime_b8228(a));
  if (0x2000 < *param_4) {
    *param_4 = *param_4 + -0x4000;
  }
  if (*param_4 < 0) {
    *param_4 = *param_4 + 0x4000;
  }
  return;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x14e478.
 *  @note DOS VA 0x93538, 150 bytes. */
uint scanner_grid_cell_class(undefined4 param_1,int param_2)

{
  int idx;

  idx = texture_8aac1(param_1,param_2 + 300);
  if ((idx < 0) || (7 < idx)) {
    return 0;
  }
  switch (idx) {
  case 0:
  case 1:
  case 2:
    return idx;
  case 3:
    return 2;
  case 4:
  case 5:
    return 3;
  case 6:
    return 4;
  case 7:
    return 5;
  }
  return 0;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x935f0, 82 bytes. */
undefined4 scanner_grid_cell_value(undefined4 param_1,int param_2)

{
  int idx;

  idx = texture_8aac1(param_1,param_2 + 300);
  if ((idx < 0) || (7 < idx)) {
    return 0;
  }
  return *(undefined4 *)(&g_scanner_grid_cells + idx * 4);
}
