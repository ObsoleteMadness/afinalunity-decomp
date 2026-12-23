/** @file scanner.cpp */


#include "colors.h"
#include "codes.h"
#include "clock.h"
#include "geoload.h"
#include "units.h"
#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "angles.h"
#include "panel.h"
#include "clip_rect.h"
#include "runtime.h"
#include "lists.h"
#include "awayteam.h"
#include "camera.h"
#include "cpputils.h"
#include "crt.h"
#include "diff.h"
#include "lowlevel.h"
#include "math3d.h"
#include "scanner.h"
#include "texture.h"
#include "trace.h"
#include "util.h"
#include "draft_compat.h"
#include "space_env.h"
#include "tactical_controls.h"
#include <stddef.h>
#include "palette.h"
#include "sensor_systems.h"
#define GAUGE_VALUES 32                  /**< room for the gauges' values; ten are not used */
#define KM_PER_UNIT 27.0f
/** Rows of the text table: the ship's own first, then the target's. */
enum { ROW_MARK = 2, ROW_HEADING = 3, ROW_OWN_SPEED = 4, ROW_RANGE = 5, ROW_BEARING = 6, ROW_SPEED = 7, ROW_CLASS = 8 };
#define SHIP_POSITION_AT (offsetof(CombatShip, motion) + offsetof(ShipMotion, position))
#define LAST_CELL 5
#define LIT_SHADE 31                     /**< colours go up to 63: a lamp that is on is in the upper half */
#define LOG_LINE_LENGTH 50

/* Places on the screen: left, top, right, bottom (or left, top). */
#define SHIELD_POWER_UNIT 0x23e, 0x140
#define SPEED_UNIT 0x233, 0x161
/** The lamps of the sensor page (SpcEnv::animations): where the target is, or which weapon is damaged. */
enum { LAMP_ABOVE, LAMP_BELOW, LAMP_AHEAD, LAMP_ASTERN, LAMP_PORT, LAMP_STARBOARD, LAMP_FORE_TUBE, LAMP_AFT_TUBE };
#define MESSAGE_LEFT 0x82
#define MESSAGE_LINES 15                /**< in the ring of messages */

/* Rectangles of the screen: left, top, right, bottom. */
#define MESSAGE_ROWS 0x82, 0x1b8, 0x17f, 0x1da   /**< the messages of the ship */
#define SYSTEM_READOUT 0x102, 0x1a6, 0x17c, 0x1ae   /**< the system that is aimed at, with its power */
extern char *g_text_chodak_warship[];  /**< DOS 0x167ef0 */
extern char *g_text_dorsal_fore[];  /**< DOS 0x167f3c */

#pragma pack(1)
struct ScannerMessages {
  char text[15][51];
  char _pad2fd[3];
  int scroll_tick;                  /* +0x300: when the next line is shown */
  int next;                         /* +0x304: line written next */
  int first;                        /* +0x308: oldest line */
};
#pragma pack()

/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] (DOS 0x1896a4) */


/** Current ship object compared against in the damage_* routines. [asm] (DOS 0x1896a8) */
extern SHIPUNIT *g_player_systems;  /**< DOS 0x1896a8 */

/** The tactical page on show (SpacePage). [dec] (DOS 0x210e18) */
extern int g_space_page;  /**< DOS 0x210e18 */

/** Non-zero while ship explosions need updating. [inf] (DOS 0x167f90) */
extern char g_ship_explosion_active;  /**< DOS 0x167f90 */

/** Scanner row/entry table used by scanner_draw_readout and scanner_draw_shields. [inf] (DOS 0x166434) */
extern PanelLabel g_scanner_row_table[];  /**< DOS 0x166434 */

/** Currently displayed scanner target (cleared when it changes). [inf] (DOS 0x211348) */
extern CombatShip *g_scanner_target;  /**< DOS 0x211348 */

/** Scanner ship pointer A (texture/AI info tested before drawing). [inf] (DOS 0x211378) */
extern PanelSensor *g_player_sensor_view;  /**< DOS 0x211378 */

/** 0x21-byte scanner line buffer (current). [inf] (DOS 0x21134c) */
/** The palette entries (red, green, blue) of the 11 systems in the ship pictures. */
extern char g_scanner_line_cur[11 * 3];  /**< DOS 0x21134c */

/** The palette entries of the 11 systems in the ship pictures: the last 11 colours of the palette (DOS 0x20f9c7). */
#define g_scanner_line_prev (*(char (*)[11 * 3])&g_palette[PALETTE_COLORS - 11])

/** Scanner ship pointer B. [inf] (DOS 0x211374) */
extern PanelSensor *g_target_sensor_view;  /**< DOS 0x211374 */


/** Non-zero when the dorsal/fore scanner is active. [inf] (DOS 0x167eec) */
extern int g_scanner_dorsal_active;  /**< DOS 0x167eec */

/** Table of scanner grid cell indices (dword per cell). [dec] (DOS 0x167f1c) */
extern int g_scanner_grid_cells[];  /**< DOS 0x167f1c */

#define SCANNER_DORSAL_DIVISOR 1.334

#define SCANNER_DORSAL_UNIT_DIVISOR 1000.0


/** Message queue buffer ('MsgQ', 0x2184 bytes). [dec] (DOS 0x211370) */
extern ScannerMessages *g_scanner_msg_queue;  /**< DOS 0x211370 */

/** Bit set of scanner flags (scanner_set_flag / scanner_clear_flag). [dec] (DOS 0x21137c) */
extern int g_scanner_flags;  /**< DOS 0x21137c */

/** Last value shown by scanner_show_target_side (change detection). [inf] (DOS 0x167ee8) */
extern int g_scanner_last_value;  /**< DOS 0x167ee8 */


/** Draws one side's readout of the scanner: ship name, the unit the weapon points at with its power, range, heading, relative
 *  speed, own speed and shields, then the glow of the eleven system gauges (palette entries, reloaded when one changed).
 *  @param view 0 the enemy, 1 the player's ship, 0x10 forget the last target. @note [asm] DOS VA 0x91ebb, 2002 bytes. */
void scanner_draw_readout(int view)
{
  PanelSensor *gauge;
  PanelLabel *rows;
  CombatShip *target;
  CombatShip *other;
  EngineeringUnit *units;
  float system_gauges[GAUGE_VALUES];
  char text[52];
  int changed;
  int cell;
  int i;
  int entry;
  char red;
  char green;

  gauge = 0;
  rows = g_scanner_row_table;
  if (view == SCANNER_NO_TARGET) {
    g_scanner_target = 0;
    return;
  }
  screen_save_text_state();
  screen_select_font(FONT_SMALL);
  screen_set_text_colors(COLOR_BLUE_5,0);
  if (view == 0) {
    target = g_combat_state->player;
    other = g_combat_state->target;
    gauge = g_player_sensor_view;
    if (target == 0 || gauge == 0 || target->systems == 0) {
      memset(g_scanner_line_cur,0,sizeof(g_scanner_line_cur));
      memcpy(g_scanner_line_prev,g_scanner_line_cur,sizeof(g_scanner_line_cur));
      cpputils_show_palette();
      return;
    }
    units = target->systems->units;
    camera_target_system_gauges(units,system_gauges);
    scanner_draw_text_cell(&rows[ROW_CLASS],g_text_chodak_warship[target->ship_class],0);
  }
  else {
    target = g_combat_state->target;
    other = g_combat_state->player;
    gauge = g_target_sensor_view;
    if (target == 0 || gauge == 0 || target->systems == 0 || texture_ship_is_cloaked(target) || target->destroyed != 0 ||
        ((g_combat_state->player->flags & SHIP_SENSORS_DEAD) ? 1 : 0)) {
      memset(g_scanner_line_cur,0,sizeof(g_scanner_line_cur));
      memcpy(g_scanner_line_prev,g_scanner_line_cur,sizeof(g_scanner_line_cur));
      cpputils_show_palette();
      return;
    }
    units = target->systems->units;
    camera_own_system_gauges(units,system_gauges);
    cell = scanner_grid_cell_class(other,target);
    cpputils_fill_rect(SYSTEM_READOUT,0);
    if (target->ship_class == SHIP_CHODAK || target->ship_class == SHIP_PROBE) {
      if (g_ship_explosion_active) {
        scanner_draw_text_cell(&rows[ROW_CLASS],g_text_chodak_warship[target->ship_class],0);
      }
      else {
        scanner_draw_text_cell(&rows[ROW_CLASS],"Alien vessel",0);
      }
    }
    else {
      scanner_draw_text_cell(&rows[ROW_CLASS],g_text_chodak_warship[target->ship_class],0);
    }
    if (cell >= 0 && cell <= LAST_CELL) {
      crt_sprintf(text,"%s",units[cell].name);
      screen_draw_string(0xea,0x1a6,text);
      crt_sprintf(text,"Pwr: %3.2f MW",units[cell].power / 1.334);
      screen_draw_string(0x140,0x1a6,text);
      screen_mark_dirty(SYSTEM_READOUT);
    }
    if ((g_combat_state->player->flags & SHIP_SENSORS_WEAK) ? 1 : 0) {
      memset(&system_gauges[2 * SENSOR_WARP],0,(GAUGE_VALUES - 2 * SENSOR_WARP) * sizeof(float));
    }
  }
  if (other != 0) {
    float range = vec_distance(target->motion.position,other->motion.position);
    float mark;
    float bearing;
    Vec3f delta;
    float speed;

    crt_sprintf(text,"%d",(int)(range * KM_PER_UNIT));
    scanner_draw_text_cell(&rows[ROW_RANGE],text,COLOR_BLUE_1);
    screen_draw_string(0x1bd,0x153,"Km");
    scanner_bearing_to_ship(other,target,(int *)&bearing,(int *)&mark);
    crt_sprintf(text,"%3d",(int)angle_to_degrees(target->motion.angles[0]));
    scanner_draw_text_cell(&rows[ROW_BEARING],text,COLOR_BLUE_1);
    screen_draw_string(0x1a5,0x18b,"MK");
    crt_sprintf(text,"%3d",(int)angle_to_degrees(target->motion.angles[1]));
    screen_draw_string(0x1b8,0x18b,text);
    delta.x = other->motion.velocity[0] - target->motion.velocity[0];
    delta.y = other->motion.velocity[1] - target->motion.velocity[1];
    delta.z = other->motion.velocity[2] - target->motion.velocity[2];
    speed = vec_length(&delta.x);
    if (vec_dot_sign(other->motion.velocity,target->motion.velocity) == 1) {
      speed = -speed;
    }
    crt_sprintf(text,"%1.2f",speed / 1000.0);
    scanner_draw_text_cell(&rows[ROW_SPEED],text,COLOR_BLUE_1);
    crt_sprintf(text,"%.2f",target->motion.speed / 1000.0);
    screen_draw_string(0x1a0,0x1c3,"c");
    screen_draw_string(0x1af,0x1c3,":");
    screen_draw_string(0x1b8,0x1c3,text);
    screen_draw_string(0x1cb,0x1c3,"c");
    scanner_draw_messages(target->slot);
  }
  screen_restore_text_state();
  if (g_scanner_target != target) {
    g_scanner_target = target;
    changed = 1;
    memset(g_scanner_line_cur,0,sizeof(g_scanner_line_cur));
  }
  else {
    changed = 0;
  }
  for (i = 0; i < SENSOR_GAUGES; i++) {
    green = (unsigned char)(system_gauges[i * 2] * 31.0f);
    red = (unsigned char)(system_gauges[i * 2 + 1] * 31.0f);
    if (red != '\0') {
      red += LIT_SHADE;
    }
    if (green != '\0') {
      green += LIT_SHADE;
    }
    entry = i * sizeof(PaletteRgb);
    if (red != g_scanner_line_cur[entry]) {
      g_scanner_line_cur[entry] = red;
      changed = 1;
    }
    if (green != g_scanner_line_cur[entry + 1]) {
      g_scanner_line_cur[entry + 1] = green;
      changed = 1;
    }
    g_scanner_line_cur[entry + 2] = 0;
  }
  if (changed != 0) {
    memcpy(g_scanner_line_prev,g_scanner_line_cur,sizeof(g_scanner_line_cur));
    cpputils_show_palette();
  }
}

/** Shows a weapon's light as damaged. */
#define DAMAGE_LIGHT(unit, light) \
    if (units[unit].damage != 0) { \
      g_space_env->animations[light].frame = 1; \
    }

/** @brief Draws the tactical screen's shield lamps and buttons (when they are active), then the scanner rows of our ship:
 *  the energy of the shield facing the target, heading, mark and speed.
 *  @note [asm] DOS VA 0x9268d, 1217 bytes. */
void scanner_draw_shields(void)
{
  char text[52];
  CombatShip *target;
  CombatShip *own;
  EngineeringUnit *units;
  PanelLabel *rows;
  int facing;

  target = g_combat_state->target;
  own = g_combat_state->player;
  if (target == 0 || own == 0) {
    g_space_env->animations[LAMP_ABOVE].frame = PANEL_FRAME_OFF;
    g_space_env->animations[LAMP_BELOW].frame = PANEL_FRAME_OFF;
    g_space_env->animations[LAMP_AHEAD].frame = PANEL_FRAME_OFF;
    g_space_env->animations[LAMP_ASTERN].frame = PANEL_FRAME_OFF;
    g_space_env->animations[LAMP_PORT].frame = PANEL_FRAME_OFF;
    g_space_env->animations[LAMP_STARBOARD].frame = PANEL_FRAME_OFF;
    g_space_env->animations[LAMP_FORE_TUBE].frame = PANEL_FRAME_OFF;
    g_space_env->animations[LAMP_AFT_TUBE].frame = PANEL_FRAME_OFF;
  }
  if (g_scanner_dorsal_active != 0) {
    units = g_player_systems->units;
    DAMAGE_LIGHT(ENT_DORSAL_PHASERS, LAMP_ABOVE);
    DAMAGE_LIGHT(ENT_VENTRAL_PHASERS, LAMP_BELOW);
    DAMAGE_LIGHT(ENT_FORE_PHASERS, LAMP_AHEAD);
    DAMAGE_LIGHT(ENT_AFT_PHASERS, LAMP_ASTERN);
    DAMAGE_LIGHT(ENT_PORT_PHASERS, LAMP_PORT);
    DAMAGE_LIGHT(ENT_STARBOARD_PHASERS, LAMP_STARBOARD);
    DAMAGE_LIGHT(ENT_FORE_TORPEDO, LAMP_FORE_TUBE);
    DAMAGE_LIGHT(ENT_AFT_TORPEDO, LAMP_AFT_TUBE);
    awayteam_draw_animated_image(g_space_env->animations);
    awayteam_draw_animated_image(&g_space_env->animations[LAMP_BELOW]);
    awayteam_draw_animated_image(&g_space_env->animations[LAMP_AHEAD]);
    awayteam_draw_animated_image(&g_space_env->animations[LAMP_ASTERN]);
    awayteam_draw_animated_image(&g_space_env->animations[LAMP_PORT]);
    awayteam_draw_animated_image(&g_space_env->animations[LAMP_STARBOARD]);
    awayteam_draw_animated_image(&g_space_env->animations[LAMP_FORE_TUBE]);
    awayteam_draw_animated_image(&g_space_env->animations[LAMP_AFT_TUBE]);
    panel_button_draw(g_space_env->panels[*&g_space_page].items[CONTROL_FIRE_PHASERS].button);
    panel_button_draw(g_space_env->panels[*&g_space_page].items[CONTROL_FIRE_TORPEDO].button);
    panel_button_draw(g_space_env->panels[*&g_space_page].items[CONTROL_FIRE_ALL].button);
  }
  if (own != 0) {
    rows = g_scanner_row_table;
    screen_save_text_state();
    screen_select_font(FONT_SMALL);
    screen_set_text_colors(COLOR_BLUE_5,0);
    if (g_combat_state->target != 0 && g_combat_state->target->destroyed == 0) {
      facing = scanner_show_target_side();
      scanner_draw_text_cell(rows,g_text_dorsal_fore[facing],COLOR_BLUE_1);
      units = g_player_systems->units;
      crt_sprintf(text,"%4.2f",units[g_scanner_grid_cells[facing]].power / SCANNER_DORSAL_DIVISOR);
      scanner_draw_text_cell(&rows[1],text,COLOR_BLUE_1);
      screen_draw_string(SHIELD_POWER_UNIT,"MW");
    }
    scanner_draw_number_cell(&rows[ROW_MARK],angle_to_degrees(own->motion.angles[1]),COLOR_BLUE_1);
    scanner_draw_number_cell(&rows[ROW_HEADING],angle_to_degrees(own->motion.angles[0]),COLOR_BLUE_1);
    crt_sprintf(text,"%.2f",own->motion.speed / SCANNER_DORSAL_UNIT_DIVISOR);
    scanner_draw_text_cell(&rows[ROW_OWN_SPEED],text,COLOR_BLUE_1);
    screen_draw_string(SPEED_UNIT,"c");
    screen_restore_text_state();
  }
}

/** @brief Allocates the scanner's message queues.
 *  @note DOS VA 0x92b4e, 70 bytes. */
void scanner_messages_create(void)

{
  g_scanner_msg_queue = (ScannerMessages *)mem_alloc(11 * sizeof(ScannerMessages),"MsgQ","..\\space\\scanner.cpp",0x3d6);
  memset(g_scanner_msg_queue,0,sizeof(int));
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
  if ((g_scanner_flags & 1 << ship) == 0) {
    log = &g_scanner_msg_queue[ship];
    crt_strncpy(log->text[log->next],text,LOG_LINE_LENGTH);
    ++log->next;
    if (log->next >= MESSAGE_LINES) {
      log->next -= MESSAGE_LINES;
    }
    if (log->next == log->first) {
      ++log->first;
      if (log->first >= MESSAGE_LINES) {
        log->first -= MESSAGE_LINES;
      }
    }
  }
}

void scanner_set_flag(int bit)

{
  g_scanner_flags |= 1 << bit;
}

void scanner_clear_flag(int bit)

{
  g_scanner_flags &= ~(1 << bit);
}

/** @brief Draws the last three messages of a ship and scrolls them on. */
void scanner_draw_messages(int ship_index)

{
  int wait;
  ScannerMessages *queue;
  int previous;
  int before_previous;

  if (g_scanner_msg_queue != 0) {
    queue = &g_scanner_msg_queue[ship_index];
    previous = queue->first - 1;
    before_previous = queue->first - 2;
    if (previous < 0) {
      previous += MESSAGE_LINES;
    }
    if (before_previous < 0) {
      before_previous += MESSAGE_LINES;
    }
    screen_mark_dirty(MESSAGE_ROWS);
    cpputils_fill_rect(MESSAGE_ROWS,0);
    if (queue->text[queue->first][0] != (char)0) {
      screen_draw_string(MESSAGE_LEFT,0x1d0,queue->text[queue->first]);
    }
    if (queue->text[previous][0] != (char)0) {
      screen_draw_string(MESSAGE_LEFT,0x1c4,queue->text[previous]);
    }
    if (queue->text[before_previous][0] != (char)0) {
      screen_draw_string(MESSAGE_LEFT,0x1b8,queue->text[before_previous]);
    }
    if ((queue->scroll_tick - g_game_clock) > 0) {
      wait = queue->scroll_tick - g_game_clock;
    }
    else {
      wait = -(queue->scroll_tick - g_game_clock);
    }
    if (SECONDS(120) < wait) {
      queue->scroll_tick = g_game_clock;
    }
    if (g_game_clock > queue->scroll_tick) {
      queue->first = queue->first + 1;
      if (((queue->first == MESSAGE_LINES) && (queue->next == 0)) || (queue->first == queue->next)) {
        queue->first = queue->first - 1;
        if (queue->first < 0) {
          queue->first = queue->first + MESSAGE_LINES;
        }
      }
      queue->scroll_tick = g_game_clock + SECOND_PART(4);
      if (queue->first >= MESSAGE_LINES) {
        queue->first = queue->first - MESSAGE_LINES;
      }
    }
  }
  return;
}

/** @brief Draws a number in a table cell.
 *  @note DOS VA 0x92ec0, 163 bytes. */
void scanner_draw_number_cell(PanelLabel *cell,int value,int color)

{
  crt_sprintf(cell->text,"%d",value);
  cpputils_fill_rect(cell->left + 1,cell->top + 1,cell->right,cell->bottom,color);
  if (cell->text != 0) {
    screen_draw_string(cell->left + 1,cell->top + 2,cell->text);
  }
  screen_mark_dirty(cell->left + 1,cell->top + 2,cell->right + 1,cell->bottom + 2);
  return;
}

/** @brief Draws a text in a table cell.
 *  @note Mac TrekGame.ppc: 0x14de9c.
 *  @note DOS VA 0x92f63, 134 bytes.
 *  @note Merged from the DOS and Mac builds (control flow 94% identical). Mac call -> DOS call: compat_mac_19a068 -> screen_mark_dirty, inflate_1874fc -> screen_draw_string.
 */
void scanner_draw_text_cell(PanelLabel *cell,char *text,int color)

{
  cpputils_fill_rect(cell->left + 1,cell->top + 1,cell->right,cell->bottom,color);
  if (text != 0x0) {
    screen_draw_string(cell->left + 1,cell->top + 2,text);
  }
  screen_mark_dirty(cell->left + 1,cell->top + 2,cell->right + 1,cell->bottom + 2);
  return;
}

/** @brief Lights the indicators for the side of the player's ship on which the target lies.
 *  @note DOS VA 0x92fe9, 721 bytes. */
uint scanner_show_target_side(void)

{
  float *target_position;
  CombatShip *player;
  uint side;
  
  target_position = 0;
  player = 0;
  side = 0;
  if (g_combat_state->target != 0) {
    target_position = g_combat_state->target->motion.position;
  }
  if (g_combat_state->player != 0) {
    player = g_combat_state->player;
  }
  side = texture_ship_side_of_point(player,target_position);
  if (g_scanner_last_value != side) {
    mono_print("<%d>\n",side);
  }
  g_scanner_last_value = side;
  g_space_env->animations->frame = PANEL_FRAME_OFF;
  g_space_env->animations[LAMP_BELOW].frame = PANEL_FRAME_OFF;
  g_space_env->animations[LAMP_AHEAD].frame = PANEL_FRAME_OFF;
  g_space_env->animations[LAMP_ASTERN].frame = PANEL_FRAME_OFF;
  g_space_env->animations[LAMP_PORT].frame = PANEL_FRAME_OFF;
  g_space_env->animations[LAMP_STARBOARD].frame = PANEL_FRAME_OFF;
  g_space_env->animations[LAMP_FORE_TUBE].frame = PANEL_FRAME_OFF;
  g_space_env->animations[LAMP_AFT_TUBE].frame = PANEL_FRAME_OFF;
  switch(side) {
  case SIDE_DORSAL_FORE:
    g_space_env->animations->frame = 0;
    g_space_env->animations[LAMP_AHEAD].frame = 0;
    g_space_env->animations[LAMP_FORE_TUBE].frame = 0;
    break;
  case SIDE_VENTRAL_FORE:
    g_space_env->animations[LAMP_BELOW].frame = 0;
    g_space_env->animations[LAMP_AHEAD].frame = 0;
    g_space_env->animations[LAMP_FORE_TUBE].frame = 0;
    break;
  case SIDE_NACELLE_PORT:
    g_space_env->animations[LAMP_PORT].frame = 0;
    break;
  case SIDE_LATERAL:
  case SIDE_ENGINEERING:
    g_space_env->animations[LAMP_BELOW].frame = 0;
    g_space_env->animations[LAMP_ASTERN].frame = 0;
    g_space_env->animations[LAMP_AFT_TUBE].frame = 0;
    break;
  case SIDE_NACELLE_STARBOARD:
    g_space_env->animations[LAMP_STARBOARD].frame = 0;
    break;
  case SIDE_DORSAL_AFT:
    g_space_env->animations->frame = 0;
    g_space_env->animations[LAMP_ASTERN].frame = 0;
    g_space_env->animations[LAMP_AFT_TUBE].frame = 0;
    break;
  case SIDE_VENTRAL_AFT:
    g_space_env->animations[LAMP_BELOW].frame = 0;
    g_space_env->animations[LAMP_ASTERN].frame = 0;
    g_space_env->animations[LAMP_AFT_TUBE].frame = 0;
    break;
  }
  return side;
}

/** @brief Queues every ship's scan text, line by line, as scanner messages.
 *  @note DOS VA 0x932db, 242 bytes. */
void scanner_queue_ship_texts(void)
{
  char *line;
  CombatShip *ship;
  char text[256];
  char *end;
  int i;

  for (i = 0; i < g_combat_state->ship_count; i++) {
    ship = g_combat_state->ships[i];
    if (ship->talk != 0) {
      strcpy(text,ship->talk);
      line = text;
      while ((end = crt_strstr(line,"\\n")) != 0) {
        *end++ = 0;
        *end++ = 0;
        if (*line) {
          scanner_add_message(ship->slot,line);
        }
        while (*end == ' ') {
          *end++ = 0;
        }
        line = end;
      }
      if (*line) {
        scanner_add_message(ship->slot,line);
      }
    }
  }
}

/** @brief Works out the heading and pitch from one ship to another, relative to the first ship's own orientation.
 *  @note DOS VA 0x933cd, 351 bytes. */
void scanner_bearing_to_ship(CombatShip *from_ship,CombatShip *to_ship,int *out_heading,int *out_pitch)

{
  float r2[3];
  float r1[3];
  float m[12];
  float b[3];
  float a[3];
  float *pos2;
  ShipMotion *viewer;

  viewer = &from_ship->motion;
  pos2 = to_ship->motion.position;
  a[0] = pos2[0] - viewer->position[0];
  a[1] = viewer->position[2] - pos2[2];
  a[2] = pos2[1] - viewer->position[1];
  b[0] = a[2];
  b[1] = 0.0;
  b[2] = -a[0];
  euler_to_matrix_zxy(viewer->angles[0],viewer->angles[1],viewer->angles[2],m);
  vec_mul_matrix(r1,a,m);
  vec_mul_matrix(r2,b,m);
  a[0] = r1[0];
  a[2] = r1[2];
  a[1] = 0.0;
  *out_heading = angle_atan2(r1[0],r1[2]);
  if (HALF_TURN < *out_heading) {
    *out_heading = *out_heading + -FULL_TURN;
  }
  if (*out_heading < 0) {
    *out_heading = *out_heading + FULL_TURN;
  }
  *out_pitch = angle_atan2(-r1[1],vec_length(a));
  if (HALF_TURN < *out_pitch) {
    *out_pitch = *out_pitch + -FULL_TURN;
  }
  if (*out_pitch < 0) {
    *out_pitch = *out_pitch + FULL_TURN;
  }
  return;
}

/** @brief Maps the side of the ship that faces another ship (0-7) to one of the shield grid's cells (0-5).
 *  @note Mac TrekGame.ppc: 0x14e478.
 *  @note DOS VA 0x93538, 150 bytes. */
uint scanner_grid_cell_class(CombatShip *ship,CombatShip *other_ship)

{
  int idx;

  idx = texture_ship_side_of_point(ship,other_ship->motion.position);
  if ((idx < 0) || (SIDE_VENTRAL_AFT < idx)) {
    return 0;
  }
  switch (idx) {
  case SIDE_DORSAL_FORE:
  case SIDE_VENTRAL_FORE:
  case SIDE_NACELLE_PORT:
    return idx;
  case SIDE_LATERAL:
    return SHIP_DORSAL_SHIELD;
  case SIDE_NACELLE_STARBOARD:
  case SIDE_ENGINEERING:
    return SHIP_AFT_SHIELD;
  case SIDE_DORSAL_AFT:
    return SHIP_STARBOARD_SHIELD;
  case SIDE_VENTRAL_AFT:
    return SHIP_VENTRAL_SHIELD;
  }
  return 0;
}

/** @brief The shield grid table entry for the side of the ship that faces another ship; 0 when there is none.
 *  @note DOS VA 0x935f0, 82 bytes. */
int scanner_grid_cell_value(CombatShip *ship,CombatShip *other_ship)

{
  int idx;

  idx = texture_ship_side_of_point(ship,(float *)((intptr)other_ship + SHIP_POSITION_AT));
  if ((idx < 0) || (SIDE_VENTRAL_AFT < idx)) {
    return 0;
  }
  return g_scanner_grid_cells[idx];
}

/* ---- the globals that this module owns ---- */
int g_scanner_last_value = -1;
int g_scanner_dorsal_active = 1;
char *g_text_chodak_warship[11] = {"Chodak Warship", "Romulan Warbird", "Federation Galaxy Class", "Klingon Bird of Prey",
    "Chodak Probe", "Ferengi Transport", "Federation Starbase", "Garidian Warbird", "Garidian Shuttle", "Klingon Bird of Prey",
    "Really cool box"};
int g_scanner_grid_cells[8] = {0, 1, 2, 3, 4, 5, 6, 7};
char *g_text_dorsal_fore[9] = {"Dorsal Fore", "Ventral Fore", "Nacelle Port", "Lateral", "Nacelle Stb", "Engineering", "Dorsal Aft",
    "Ventral Aft"};
char g_ship_explosion_active = 1;
CombatShip *g_scanner_target;
char g_scanner_line_cur[11 * 3];
ScannerMessages *g_scanner_msg_queue;
PanelSensor *g_target_sensor_view;
PanelSensor *g_player_sensor_view;
int g_scanner_flags;
Combat *g_combat_state;
