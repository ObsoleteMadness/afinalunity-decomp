/** @file scanner.cpp */

#define NOPROTO_scanner_set_flag
#define NOPROTO_scanner_clear_flag
#define NOPROTO_scanner_messages_free
#define NOPROTO_scanner_draw_shields
#define NOPROTO_scanner_messages_create
#define NOPROTO_scanner_show_target_side
#define NOPROTO_scanner_queue_ship_texts

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
#include "space_env.h"
extern char *g_text_chodak_warship;  /**< DOS 0x167ef0 */
extern char *g_text_dorsal_fore;  /**< DOS 0x167f3c */

#pragma pack(1)
/** The ships of the running combat. */
struct SpaceShipList {
  uint count;
  uint reserved_04[3];
  int ships[8];                     /* +0x10 */
};
/** The ring of scanner messages of one ship (0x30c bytes). [asm] 0x92bc8 */
struct ScannerMessages {
  char text[15][51];
  char reserved_2fd[7];
  int next;                         /* +0x304: line written next */
  int first;                        /* +0x308: oldest line */
};
#pragma pack()

/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] (DOS 0x1896a4) */


/** Current ship object compared against in the damage_* routines. [asm] (DOS 0x1896a8) */
extern undefined4 g_player_ship;  /**< DOS 0x1896a8 */

/** Set to 3 during space initialisation. [inf] (DOS 0x210e18) */
extern undefined4 g_space_init_mode;  /**< DOS 0x210e18 */

/** Non-zero while ship explosions need updating. [inf] (DOS 0x167f90) */
extern undefined1 g_ship_explosion_active;  /**< DOS 0x167f90 */

/** Scanner row/entry table used by scanner_draw_readout and scanner_draw_shields. [inf] (DOS 0x166434) */
extern undefined1 g_scanner_row_table;  /**< DOS 0x166434 */

/** Currently displayed scanner target (cleared when it changes). [inf] (DOS 0x211348) */
extern undefined4 g_scanner_target;  /**< DOS 0x211348 */

/** Scanner ship pointer A (texture/AI info tested before drawing). [inf] (DOS 0x211378) */
extern undefined4 g_player_sensor_view;  /**< DOS 0x211378 */

/** 0x21-byte scanner line buffer (current). [inf] (DOS 0x21134c) */
extern undefined1 g_scanner_line_cur;  /**< DOS 0x21134c */

/** 0x21-byte scanner line buffer (previous copy). [inf] (DOS 0x20f9c7) */
extern undefined1 g_scanner_line_prev;  /**< DOS 0x20f9c7 */

/** Scanner ship pointer B. [inf] (DOS 0x211374) */
extern undefined4 g_target_sensor_view;  /**< DOS 0x211374 */

/** Double divisor in the 'Pwr: %3.2f MW' readout. [inf] (DOS 0xfc72a) */
extern undefined1 g_scanner_power_divisor;  /**< DOS 0xfc72a */

/** Double divisor in the '%1.2f' readouts. [inf] (DOS 0xfc758) */
extern undefined1 g_scanner_unit_divisor;  /**< DOS 0xfc758 */

/** Label text drawn at (0x1a0,0x1c3). [inf] (DOS 0xfc752) */
extern undefined1 g_scanner_speed_prefix;  /**< DOS 0xfc752 */

/** Label text drawn at (0x1af,0x1c3). [inf] (DOS 0xfc754) */
extern undefined1 g_scanner_speed_colon;  /**< DOS 0xfc754 */

/** Label text drawn at (0x1cb,0x1c3). [inf] (DOS 0xfc756) */
extern undefined1 g_scanner_speed_suffix;  /**< DOS 0xfc756 */

/** Per-row cached value A (compared before redrawing). [inf] (DOS 0x21134d) */
extern undefined1 g_scanner_drawn_green;  /**< DOS 0x21134d */

/** Per-row cached value B (cleared on redraw). [inf] (DOS 0x21134e) */
extern undefined1 g_scanner_drawn_state;  /**< DOS 0x21134e */

/** Non-zero when the dorsal/fore scanner is active. [inf] (DOS 0x167eec) */
extern undefined4 g_scanner_dorsal_active;  /**< DOS 0x167eec */

/** Table of scanner grid cell indices (dword per cell). [dec] (DOS 0x167f1c) */
extern undefined1 g_scanner_grid_cells;  /**< DOS 0x167f1c */

/** Divisor in the '%4.2f' dorsal readout. [inf] (DOS 0xfc76d) */
extern undefined1 g_scanner_dorsal_divisor;  /**< DOS 0xfc76d */

/** Double divisor in the '%.2f' dorsal readout. [inf] (DOS 0xfc77c) */
extern undefined1 g_scanner_dorsal_unit_divisor;  /**< DOS 0xfc77c */

/** Label drawn at (0x233,0x161) in the dorsal view. [inf] (DOS 0xfc77a) */
extern undefined1 g_scanner_dorsal_label;  /**< DOS 0xfc77a */

/** Message queue buffer ('MsgQ', 0x2184 bytes). [dec] (DOS 0x211370) */
extern undefined4 g_scanner_msg_queue;  /**< DOS 0x211370 */

/** Bit set of scanner flags (scanner_set_flag / scanner_clear_flag). [dec] (DOS 0x21137c) */
extern undefined4 g_scanner_flags;  /**< DOS 0x21137c */

/** Last value shown by scanner_show_target_side (change detection). [inf] (DOS 0x167ee8) */
extern undefined4 g_scanner_last_value;  /**< DOS 0x167ee8 */
int crt_sprintf(...);
void scanner_messages_free(void);

int crt_strncpy(...);
float angle_to_degrees(int angle);
int angle_atan2(float x, float y);
float vec_distance(float *a, float *b);
float vec_length(float *v);
int euler_to_matrix_zxy(...);
int vec_mul_matrix(...);
int vec_dot_sign(...);
int crt_strstr(...);
void scanner_draw_shields(void);
void scanner_messages_create(void);
uint scanner_show_target_side(void);
void scanner_queue_ship_texts(void);


/** Draws one side's readout of the scanner: ship name, the unit the weapon points at with its power, range, heading, relative
 *  speed, own speed and shields, then the glow of the eleven system gauges (palette entries, reloaded when one changed).
 *  @param view 0 the enemy, 1 the player's ship, 0x10 forget the last target. @note [asm] DOS VA 0x91ebb, 2002 bytes. */
void scanner_draw_readout(int view)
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
  screen_save_text_state();
  screen_select_font(0);
  screen_set_text_colors(0xad,0);
  if (view == 0) {
    target = *(int *)&g_combat_state->player;
    other = *(int *)&g_combat_state->target;
    gauge = g_player_sensor_view;
    if (target == 0 || gauge == 0 || *(int *)(target + 0x564) == 0) {
      memset(&g_scanner_line_cur,0,0x21);
      memcpy(&g_scanner_line_prev,&g_scanner_line_cur,0x21);
      cpputils_show_palette();
      return;
    }
    units = *(int *)(*(int *)(target + 0x564) + 0x20);
    camera_target_system_gauges(units,system_gauges);
    scanner_draw_text_cell(rows + 0xa0,(Menu *)(&g_text_chodak_warship)[*(int *)(target + 0x15) >> 0x18],0);
  }
  else {
    target = *(int *)&g_combat_state->target;
    other = *(int *)&g_combat_state->player;
    gauge = g_target_sensor_view;
    if (target == 0 || gauge == 0 || *(int *)(target + 0x564) == 0 || texture_ship_is_cloaked(target) || *(int *)(target + 0x24) != 0 ||
        (((bool)(*(int *)(*(int *)&g_combat_state->player + 0x2a) & 0x80)) ? 1 : 0)) {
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
        scanner_draw_text_cell(rows + 0xa0,(Menu *)(&g_text_chodak_warship)[*(int *)(target + 0x15) >> 0x18],0);
      }
      else {
        scanner_draw_text_cell(rows + 0xa0,(Menu *)"Alien vessel",0);
      }
    }
    else {
      scanner_draw_text_cell(rows + 0xa0,(Menu *)(&g_text_chodak_warship)[*(int *)(target + 0x15) >> 0x18],0);
    }
    if (cell >= 0 && cell <= 5) {
      crt_sprintf(text,"%s",(char *)(cell * 0x9c + units));
      screen_draw_string(0xea,0x1a6,(Menu *)text);
      crt_sprintf(text,"Pwr: %3.2f MW",*(int *)(cell * 0x9c + units + 0x30) / 1.334);
      screen_draw_string(0x140,0x1a6,(Menu *)text);
      screen_mark_dirty(0x102,0x1a6,0x17c,0x1ae);
    }
    if (((bool)(*(int *)(*(int *)&g_combat_state->player + 0x2b) & 1)) ? 1 : 0) {
      memset(&system_gauges[18],0,0x38);
    }
  }
  if (other != 0) {
    float range = vec_distance((float *)(target + 300),(float *)(other + 300));
    float mark;
    float bearing;
    Vec3f delta;
    float speed;

    crt_sprintf(text,"%d",(int)(range * 27.0f));
    scanner_draw_text_cell(rows + 0x64,(Menu *)text,0xa9);
    screen_draw_string(0x1bd,0x153,(Menu *)"Km");
    scanner_bearing_to_ship(other,target,&bearing,&mark);
    crt_sprintf(text,"%3d",(int)angle_to_degrees(*(int *)(target + 0x150)));
    scanner_draw_text_cell(rows + 0x78,(Menu *)text,0xa9);
    screen_draw_string(0x1a5,0x18b,(Menu *)"MK");
    crt_sprintf(text,"%3d",(int)angle_to_degrees(*(int *)(target + 0x154)));
    screen_draw_string(0x1b8,0x18b,(Menu *)text);
    delta.x = *(float *)(other + 0x138) - *(float *)(target + 0x138);
    delta.y = *(float *)(other + 0x13c) - *(float *)(target + 0x13c);
    delta.z = *(float *)(other + 0x140) - *(float *)(target + 0x140);
    speed = vec_length((float *)&delta);
    if (vec_dot_sign(other + 0x138,target + 0x138) == 1) {
      speed = -speed;
    }
    crt_sprintf(text,"%1.2f",speed / 1000.0);
    scanner_draw_text_cell(rows + 0x8c,(Menu *)text,0xa9);
    crt_sprintf(text,"%.2f",*(float *)(target + 0x194) / 1000.0);
    screen_draw_string(0x1a0,0x1c3,(Menu *)&g_scanner_speed_prefix);
    screen_draw_string(0x1af,0x1c3,(Menu *)&g_scanner_speed_colon);
    screen_draw_string(0x1b8,0x1c3,(Menu *)text);
    screen_draw_string(0x1cb,0x1c3,(Menu *)&g_scanner_speed_suffix);
    scanner_draw_messages(*(undefined4 *)(target + 0x1c));
  }
  screen_restore_text_state();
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
    if (green != *(char *)&(&g_scanner_drawn_green)[entry]) {
      (&g_scanner_drawn_green)[entry] = green;
      changed = 1;
    }
    (&g_scanner_drawn_state)[entry] = 0;
  }
  if (changed != 0) {
    memcpy(&g_scanner_line_prev,&g_scanner_line_cur,0x21);
    cpputils_show_palette();
  }
}

/** A ship as the scanner reads it: only the fields used here have names. */
struct ScannerUnit;
struct ScannerShip {
  byte reserved_000[0x20];
  ScannerUnit *units;               /**< +0x20 its engineering units */
  int destroyed;                    /**< +0x24 */
  byte reserved_028[0x128];
  int mark;                         /**< +0x150 heading angles */
  int bearing;                      /**< +0x154 */
  byte reserved_158[0x3c];
  float speed;                      /**< +0x194 */
};
/** One engineering unit of a ship (0x9c bytes). */
struct ScannerUnit {
  byte reserved_00[0x30];
  int power;                        /**< +0x30 */
  byte reserved_34[0x2c];
  int damage;                       /**< +0x60 */
  byte reserved_64[0x38];
};
#define SCANNER_TARGET (*(ScannerShip **)&g_combat_state->target)
#define SCANNER_OWN    (*(ScannerShip **)&g_combat_state->player)

/** @brief Draws the tactical screen's shield lamps and buttons (when they are active), then the scanner rows of our ship:
 *  the energy of the shield facing the target, heading, mark and speed.
 *  @note [asm] DOS VA 0x9268d, 1217 bytes. */
void scanner_draw_shields(void)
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
    g_space_env->cyclers[0].state = 2;
    g_space_env->cyclers[1].state = 2;
    g_space_env->cyclers[2].state = 2;
    g_space_env->cyclers[3].state = 2;
    g_space_env->cyclers[4].state = 2;
    g_space_env->cyclers[5].state = 2;
    g_space_env->cyclers[6].state = 2;
    g_space_env->cyclers[7].state = 2;
  }
  if (g_scanner_dorsal_active != 0) {
    units = (*(ScannerShip **)&g_player_ship)->units;
    if (units[13].damage != 0) {
      g_space_env->cyclers[0].state = 1;
    }
    if (units[14].damage != 0) {
      g_space_env->cyclers[1].state = 1;
    }
    if (units[15].damage != 0) {
      g_space_env->cyclers[2].state = 1;
    }
    if (units[16].damage != 0) {
      g_space_env->cyclers[3].state = 1;
    }
    if (units[17].damage != 0) {
      g_space_env->cyclers[4].state = 1;
    }
    if (units[18].damage != 0) {
      g_space_env->cyclers[5].state = 1;
    }
    if (units[19].damage != 0) {
      g_space_env->cyclers[6].state = 1;
    }
    if (units[20].damage != 0) {
      g_space_env->cyclers[7].state = 1;
    }
    awayteam_draw_animated_image(g_space_env->cyclers);
    awayteam_draw_animated_image(&g_space_env->cyclers[1]);
    awayteam_draw_animated_image(&g_space_env->cyclers[2]);
    awayteam_draw_animated_image(&g_space_env->cyclers[3]);
    awayteam_draw_animated_image(&g_space_env->cyclers[4]);
    awayteam_draw_animated_image(&g_space_env->cyclers[5]);
    awayteam_draw_animated_image(&g_space_env->cyclers[6]);
    awayteam_draw_animated_image(&g_space_env->cyclers[7]);
    panel_button_draw(g_space_env->panels[*(int *)&g_space_init_mode].controls[16].indicator);
    panel_button_draw(g_space_env->panels[*(int *)&g_space_init_mode].controls[17].indicator);
    panel_button_draw(g_space_env->panels[*(int *)&g_space_init_mode].controls[18].indicator);
  }
  if (own != 0) {
    rows = (PanelTextRow *)&g_scanner_row_table;
    screen_save_text_state();
    screen_select_font(0);
    screen_set_text_colors(0xad,0);
    if (SCANNER_TARGET != 0 && SCANNER_TARGET->destroyed == 0) {
      facing = scanner_show_target_side();
      scanner_draw_text_cell(rows,(&g_text_dorsal_fore)[facing],0xa9);
      units = (*(ScannerShip **)&g_player_ship)->units;
      crt_sprintf(text,"%4.2f",units[((int *)&g_scanner_grid_cells)[facing]].power / (*(double *)&g_scanner_dorsal_divisor));
      scanner_draw_text_cell(&rows[1],text,0xa9);
      screen_draw_string(0x23e,0x140,"MW");
    }
    scanner_draw_number_cell(&rows[2],(int)angle_to_degrees(own->bearing),0xa9);
    scanner_draw_number_cell(&rows[3],(int)angle_to_degrees(own->mark),0xa9);
    crt_sprintf(text,"%.2f",own->speed / *(double *)&g_scanner_dorsal_unit_divisor);
    scanner_draw_text_cell(&rows[4],text,0xa9);
    screen_draw_string(0x233,0x161,(char *)&g_scanner_dorsal_label);
    screen_restore_text_state();
  }
}

/** @brief Allocates the scanner's message queues.
 *  @note DOS VA 0x92b4e, 70 bytes. */
void scanner_messages_create(void)

{
  g_scanner_msg_queue = (undefined4)(mem_alloc(0x2184,"MsgQ","..\\space\\scanner.cpp",0x3d6));
  memset(g_scanner_msg_queue,0,4);
  return;
}

/** @brief Frees the scanner's message queues.
 *  @note DOS VA 0x92b94, 52 bytes. */
void scanner_messages_free(void)

{
  mem_free(g_scanner_msg_queue,"..\\space\\scanner.cpp",0x3e5);
  g_scanner_msg_queue = 0;
  return;
}

/** @brief Adds a line to a ship's message queue (15 lines, the oldest is dropped). */
void scanner_add_message(int ship,char *text)
{
  ScannerMessages *log;

  if (g_scanner_msg_queue == 0) {
    scanner_messages_create();
  }
  if ((*(int *)&g_scanner_flags & 1 << ship) == 0) {
    log = (ScannerMessages *)(g_scanner_msg_queue + ship * 0x30c);
    crt_strncpy(log->text[log->next],text,0x32);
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

void scanner_set_flag(int bit)

{
  *(uint *)&g_scanner_flags |= 1 << bit;
}

void scanner_clear_flag(int bit)

{
  *(uint *)&g_scanner_flags &= ~(1 << bit);
}

/** @brief Draws the last three messages of a ship and scrolls them on. */
void scanner_draw_messages(int ship_index)

{
  int wait;
  int queue;
  int previous;
  int before_previous;

  if (g_scanner_msg_queue != 0) {
    queue = g_scanner_msg_queue + ship_index * 0x30c;
    previous = *(int *)(queue + 0x308) + -1;
    before_previous = *(int *)(queue + 0x308) + -2;
    if (previous < 0) {
      previous += 0xf;
    }
    if (before_previous < 0) {
      before_previous += 0xf;
    }
    screen_mark_dirty(0x82,0x1b8,0x17f,0x1da);
    cpputils_fill_rect(0x82,0x1b8,0x17f,0x1da,0);
    if (*(signed char *)(*(int *)(queue + 0x308) * 0x33 + queue) != (signed char)'\0') {
      screen_draw_string(0x82,0x1d0,(Menu *)(*(int *)(queue + 0x308) * 0x33 + queue));
    }
    if (*(signed char *)(previous * 0x33 + queue) != (signed char)'\0') {
      screen_draw_string(0x82,0x1c4,(Menu *)(previous * 0x33 + queue));
    }
    if (*(signed char *)(before_previous * 0x33 + queue) != (signed char)'\0') {
      screen_draw_string(0x82,0x1b8,(Menu *)(before_previous * 0x33 + queue));
    }
    if ((int)(*(int *)(queue + 0x300) - g_game_clock) > 0) {
      wait = *(int *)(queue + 0x300) - g_game_clock;
    }
    else {
      wait = -(*(int *)(queue + 0x300) - g_game_clock);
    }
    if (0x8868 < wait) {
      *(int *)(queue + 0x300) = g_game_clock;
    }
    if ((int)g_game_clock > *(int *)(queue + 0x300)) {
      *(int *)(queue + 0x308) = *(int *)(queue + 0x308) + 1;
      if ((((*(int *)(queue + 0x308) == 0xf) && (*(int *)(queue + 0x304) == 0)) || (*(int *)(queue + 0x308) == *(int *)(queue + 0x304)))) {
        *(int *)(queue + 0x308) = *(int *)(queue + 0x308) + -1;
        if ((*(int *)(queue + 0x308) < 0)) {
          *(int *)(queue + 0x308) = *(int *)(queue + 0x308) + 0xf;
        }
      }
      *(int *)(queue + 0x300) = g_game_clock + 0x48;
      if (*(int *)(queue + 0x308) >= 0xf) {
        *(int *)(queue + 0x308) = *(int *)(queue + 0x308) + -0xf;
      }
    }
  }
  return;
}

/** @brief Draws a number in a table cell.
 *  @note DOS VA 0x92ec0, 163 bytes. */
void scanner_draw_number_cell(int *cell,undefined4 value,undefined4 color)

{
  crt_sprintf(cell[4],"%d",value);
  cpputils_fill_rect(*cell + 1,cell[1] + 1,cell[2],cell[3],color);
  if (cell[4] != 0) {
    screen_draw_string(*cell + 1,cell[1] + 2,(Menu *)cell[4]);
  }
  screen_mark_dirty(*cell + 1,cell[1] + 2,cell[2] + 1,cell[3] + 2);
  return;
}

/** @brief Draws a text in a table cell.
 *  @note Mac TrekGame.ppc: 0x14de9c.
 *  @note DOS VA 0x92f63, 134 bytes.
 *  @note Merged from the DOS and Mac builds (control flow 94% identical). Mac call -> DOS call: compat_mac_19a068 -> screen_mark_dirty, inflate_1874fc -> screen_draw_string.
 */
void scanner_draw_text_cell(int *cell,Menu *text,undefined4 color)

{
  cpputils_fill_rect(*cell + 1,cell[1] + 1,cell[2],cell[3],color);
  if (text != (Menu *)0x0) {
    screen_draw_string(*cell + 1,cell[1] + 2,text);
  }
  screen_mark_dirty(*cell + 1,cell[1] + 2,cell[2] + 1,cell[3] + 2);
  return;
}

/** @brief Lights the indicators for the side of the player's ship on which the target lies.
 *  @note DOS VA 0x92fe9, 721 bytes. */
uint scanner_show_target_side(void)

{
  int target_position;
  undefined4 player;
  uint side;
  
  target_position = 0;
  player = 0;
  side = 0;
  if (*(int *)&g_combat_state->target != 0) {
    target_position = *(int *)&g_combat_state->target + 300;
  }
  if (*(int *)&g_combat_state->player != 0) {
    player = *(undefined4 *)&g_combat_state->player;
  }
  side = texture_ship_side_of_point(player,target_position);
  if (g_scanner_last_value != side) {
    mono_print("<%d>\n",side);
  }
  g_scanner_last_value = side;
  *(undefined4 *)(*(int *)((*(undefined4 *)&g_space_env) + 0x94) + 0x3c) = 2;
  *(undefined4 *)(*(int *)((*(undefined4 *)&g_space_env) + 0x94) + 0x7c) = 2;
  *(undefined4 *)(*(int *)((*(undefined4 *)&g_space_env) + 0x94) + 0xbc) = 2;
  *(undefined4 *)(*(int *)((*(undefined4 *)&g_space_env) + 0x94) + 0xfc) = 2;
  *(undefined4 *)(*(int *)((*(undefined4 *)&g_space_env) + 0x94) + 0x13c) = 2;
  *(undefined4 *)(*(int *)((*(undefined4 *)&g_space_env) + 0x94) + 0x17c) = 2;
  *(undefined4 *)(*(int *)((*(undefined4 *)&g_space_env) + 0x94) + 0x1bc) = 2;
  *(undefined4 *)(*(int *)((*(undefined4 *)&g_space_env) + 0x94) + 0x1fc) = 2;
  switch(side) {
  case 0:
    *(undefined4 *)(*(int *)((*(undefined4 *)&g_space_env) + 0x94) + 0x3c) = 0;
    *(undefined4 *)(*(int *)((*(undefined4 *)&g_space_env) + 0x94) + 0xbc) = 0;
    *(undefined4 *)(*(int *)((*(undefined4 *)&g_space_env) + 0x94) + 0x1bc) = 0;
    break;
  case 1:
    *(undefined4 *)(*(int *)((*(undefined4 *)&g_space_env) + 0x94) + 0x7c) = 0;
    *(undefined4 *)(*(int *)((*(undefined4 *)&g_space_env) + 0x94) + 0xbc) = 0;
    *(undefined4 *)(*(int *)((*(undefined4 *)&g_space_env) + 0x94) + 0x1bc) = 0;
    break;
  case 2:
    *(undefined4 *)(*(int *)((*(undefined4 *)&g_space_env) + 0x94) + 0x13c) = 0;
    break;
  case 3:
  case 5:
    *(undefined4 *)(*(int *)((*(undefined4 *)&g_space_env) + 0x94) + 0x7c) = 0;
    *(undefined4 *)(*(int *)((*(undefined4 *)&g_space_env) + 0x94) + 0xfc) = 0;
    *(undefined4 *)(*(int *)((*(undefined4 *)&g_space_env) + 0x94) + 0x1fc) = 0;
    break;
  case 4:
    *(undefined4 *)(*(int *)((*(undefined4 *)&g_space_env) + 0x94) + 0x17c) = 0;
    break;
  case 6:
    *(undefined4 *)(*(int *)((*(undefined4 *)&g_space_env) + 0x94) + 0x3c) = 0;
    *(undefined4 *)(*(int *)((*(undefined4 *)&g_space_env) + 0x94) + 0xfc) = 0;
    *(undefined4 *)(*(int *)((*(undefined4 *)&g_space_env) + 0x94) + 0x1fc) = 0;
    break;
  case 7:
    *(undefined4 *)(*(int *)((*(undefined4 *)&g_space_env) + 0x94) + 0x7c) = 0;
    *(undefined4 *)(*(int *)((*(undefined4 *)&g_space_env) + 0x94) + 0xfc) = 0;
    *(undefined4 *)(*(int *)((*(undefined4 *)&g_space_env) + 0x94) + 0x1fc) = 0;
    break;
  }
  return side;
}

/** @brief Queues every ship's scan text, line by line, as scanner messages.
 *  @note DOS VA 0x932db, 242 bytes. */
void scanner_queue_ship_texts(void)
{
  char *line;
  int ship;
  char text[256];
  char *end;
  int i;

  for (i = 0; (uint)i < *(uint *)g_combat_state; i++) {
    ship = ((SpaceShipList *)g_combat_state)->ships[i];
    if (*(int *)(ship + 0x14) != 0) {
      strcpy(text,*(char **)(ship + 0x14));
      line = text;
      while ((end = (char *)crt_strstr(line,"\\n")) != 0) {
        *end++ = 0;
        *end++ = 0;
        if (*line) {
          scanner_add_message(*(undefined4 *)(ship + 0x1c),line);
        }
        while (*end == ' ') {
          *end++ = 0;
        }
        line = end;
      }
      if (*line) {
        scanner_add_message(*(undefined4 *)(ship + 0x1c),line);
      }
    }
  }
}

/** @brief Works out the heading and pitch from one ship to another, relative to the first ship's own orientation.
 *  @note DOS VA 0x933cd, 351 bytes. */
void scanner_bearing_to_ship(int from_ship,int to_ship,int *out_heading,int *out_pitch)

{
  float r2[3];
  float r1[3];
  float m[12];
  float b[3];
  float a[3];
  float *pos2;
  float *pos1;

  pos1 = (float *)(from_ship + 300);
  pos2 = (float *)(to_ship + 300);
  a[0] = pos2[0] - pos1[0];
  a[1] = pos1[2] - pos2[2];
  a[2] = pos2[1] - pos1[1];
  b[0] = a[2];
  b[1] = 0.0;
  b[2] = -a[0];
  euler_to_matrix_zxy(*(undefined4 *)((char *)pos1 + 0x24),*(undefined4 *)((char *)pos1 + 0x28),*(undefined4 *)((char *)pos1 + 0x2c),m);
  vec_mul_matrix(r1,a,m);
  vec_mul_matrix(r2,b,m);
  a[0] = r1[0];
  a[2] = r1[2];
  a[1] = 0.0;
  *out_heading = angle_atan2(r1[0],r1[2]);
  if (0x2000 < *out_heading) {
    *out_heading = *out_heading + -0x4000;
  }
  if (*out_heading < 0) {
    *out_heading = *out_heading + 0x4000;
  }
  *out_pitch = angle_atan2(-r1[1],vec_length(a));
  if (0x2000 < *out_pitch) {
    *out_pitch = *out_pitch + -0x4000;
  }
  if (*out_pitch < 0) {
    *out_pitch = *out_pitch + 0x4000;
  }
  return;
}

/** @brief Maps the side of the ship that faces another ship (0-7) to one of the shield grid's cells (0-5).
 *  @note Mac TrekGame.ppc: 0x14e478.
 *  @note DOS VA 0x93538, 150 bytes. */
uint scanner_grid_cell_class(undefined4 ship,int other_ship)

{
  int idx;

  idx = texture_ship_side_of_point(ship,other_ship + 300);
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

/** @brief The shield grid table entry for the side of the ship that faces another ship; 0 when there is none.
 *  @note DOS VA 0x935f0, 82 bytes. */
undefined4 scanner_grid_cell_value(undefined4 ship,int other_ship)

{
  int idx;

  idx = texture_ship_side_of_point(ship,other_ship + 300);
  if ((idx < 0) || (7 < idx)) {
    return 0;
  }
  return *(undefined4 *)(&g_scanner_grid_cells + idx * 4);
}
