/** @file texture.cpp */


#include "colors.h"
#include "minmax.h"
#include "codes.h"
#include "clock.h"
#include "keys.h"
#include "space.h"
#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "panel.h"
#include "clip_rect.h"
#include "runtime.h"
#include "lists.h"
#include "anim.h"
#include "camera.h"
#include "cpputils.h"
#include "crt.h"
#include "diff.h"
#include "exit.h"
#include "flight.h"
#include "fx.h"
#include "geoload.h"
#include "gl.h"
#include "help.h"
#include "lib3d_api.h"
#include "lowlevel.h"
#include "mech.h"
#include "menu.h"
#include "scanner.h"
#include "sttng3d.h"
#include "texture.h"
#include "trace.h"
#include "units.h"
#include "util.h"
#include "weapons.h"
#include "string_casts.h"
#include "math3d.h"
#include "flight_controls.h"
extern "C" void *g_frame_buffer;  /**< DOS 0x10534c */

/** A horizontal tactical-grid segment, terminated by a zero screen row. */
struct TacticalGridLine {
  int left;
  int right;
  int y;
};


extern TacticalGridLine g_tactical_grid[];
extern Vec3f g_grid_previous_position;
extern "C" {
#include "../3d/lib3d.h"
}
#include "space_env.h"
#include "mouse_state.h"
#include "cues.h"
#include "combat_art.h"
#include <stddef.h>
#define TRAIL_STEPS 30                   /**< places of a trail that move back when a new one comes */
#define HALF_TURN_F 8192.0F
#define FULL_TURN_F 16384.0F
#define MOST_TURN 128.0F                 /**< most a ship steers at a time, in angle units */
#define MOST_ROLL 64.0F
#define STEERING_SLACK 32.0F             /**< smaller corrections are not made */
#define ORBIT_SPEED 1380.0f              /**< angle units a second: 30 degrees */
#define BEAM_RANGE 11255.0
#define CHEAT_TORPEDOES 999
#define SHIP_POSITION_AT (offsetof(CombatShip, motion) + offsetof(ShipMotion, position))
#define EXTENSION_LENGTH 3
#define DISARM_POWER 30                  /**< percent: below this the weapons are switched off */
#define LOCK_LOST_POWER 40
#define GRID_HALF_WIDTH 193
#define SMALLEST_CELL 4                  /**< pixels of a grid cell at the ends of the zoom */
#define LARGEST_CELL 64
#define TRACK_POINTS 5                   /**< a ship's marks on the grid: five points of its track, then the line of its heading */
#define GRID_CENTRE_X 141                /**< where the player's ship stands in the tactical grid, */
#define GRID_FLOOR_FRONT 242             /**< and the row its shadow is drawn up from */
#define WALL_BOTTOM_ROW 220              /**< the floor starts below this row, */
#define GRID_LAST_ROW 266                /**< and ends here */
#define FLOOR_LEFT 83                    /**< the floor's ends at the wall; each nearer line lies further left */
#define FLOOR_RIGHT 270
#define GRID_LINES 35
#define SENSORS_FULL 75             /**< percent of the sensors' power: above this it counts as full, */
#define SENSORS_NONE 15           /**< below this as none */
#define WALL_LEFT 0x51                   /**< the back wall of the tactical grid */
#define WALL_TOP 0x1c
#define WALL_RIGHT 0x111
#define WALL_BOTTOM 0xdc
/* The tactical grid on the screen; outside it a ship has no marker. */
#define GRID_LEFT 0xc
#define GRID_TOP 0x1e
#define GRID_RIGHT 0x133
#define GRID_BOTTOM 0x120
#define TORPEDO_SLOTS 100               /**< as in weapons.cpp */

/* Rectangles of the screen: left, top, right, bottom. */
#define CHEAT_LINE 0xa, 0x113, 0x109, 0x122   /**< the line of the flight cheat menu */
#define GRID_VIEW 4, 0x17, 0x111, 0x10b   /**< the tactical grid with its frame */

/** Framebuffer width in pixels (used for the clip span in result_general/result_ship). [asm] (DOS 0x105340) */
extern "C" int g_screen_width;  /**< DOS 0x105340 */

/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] (DOS 0x1896a4) */
extern SpcEnv *g_space_env;  /**< DOS 0x1896a4 */

/** Current ship object compared against in the damage_* routines. [asm] (DOS 0x1896a8) */
extern SHIPUNIT *g_player_systems;  /**< DOS 0x1896a8 */

/** Flag latched by flight_warp_out (also tested there). Note: this function mixes movie, palette and window code that has little to do with reactor output. [inf] (DOS 0x20fb74) */
extern int g_flight_cheat_menu_active;  /**< DOS 0x20fb74 */

/** Flag cleared by flight_warp_out. [inf] (DOS 0x20fb78) */
extern int g_flight_cheat_menu_deadline;  /**< DOS 0x20fb78 */

/** Space animation selector, 0 = none (passed to anim_set_weapons). [inf] (DOS 0x210d60) */
extern byte g_weapons_armed;  /**< DOS 0x210d60 */

/** The tactical page on show (SpacePage). [dec] (DOS 0x210e18) */
extern int g_space_page;  /**< DOS 0x210e18 */

/** Flag required (with Combat +4 set) before the space menu is drawn. [inf] (DOS 0x167f91) */
extern byte g_space_menu_enabled;  /**< DOS 0x167f91 */

/** Lower clip bound compared against param+4 in button_press/28e39/28f0f. [inf] (DOS 0x159554) */

/** Non-zero when a ship selection is active in the space screen. [inf] (DOS 0x167f94) */
extern int g_space_selection_active;  /**< DOS 0x167f94 */

/** Float ratio computed by spcutil_combat_loop. [inf] (DOS 0x210e00) */
extern float g_frame_seconds;  /**< DOS 0x210e00 */

/** Per-ship table passed to texture_grid_init_ship (combat ship records). [inf] (DOS 0x167b08) */
extern int g_tex_ship_table[];  /**< DOS 0x167b08 */

/** Game-clock deadline of the first HUD flash. [inf] (DOS 0x210f20) */
extern int g_grid_static_deadline;  /**< DOS 0x210f20 */

/** Power percentage from ship_sensors_percent(0). [inf] (DOS 0x167ae0) */
extern int g_tex_power_percent;  /**< DOS 0x167ae0 */

/** Flag cleared when flash A ends. [inf] (DOS 0x167ae4) */
extern byte g_grid_static_on;  /**< DOS 0x167ae4 */


#define GRID_SCALE_X 0.001953125

#define GRID_SCALE_Y 768.0

/** Game-clock deadline of the second HUD flash. [inf] (DOS 0x210f24) */
extern int g_grid_ships_flash_deadline;  /**< DOS 0x210f24 */

/** Flag tested by texture_grid_plot_ships. [inf] (DOS 0x167ae5) */
extern byte g_grid_ships_flash_on;  /**< DOS 0x167ae5 */


#define COLLISION_SPEED_LOW 575.0

#define ESCAPE_SPEED_GAIN 500.0

#define ESCAPE_SET_SPEED_GAIN 750.0

#define COLLISION_SPEED_HIGH 575.0

#define ESCAPE_SPEED_LOSS 500.0

#define ESCAPE_SET_SPEED_LOSS 750.0

#define MOTION_TICK_DIVISOR 291.3

#define MOTION_TURN_TRIGGER 400.0f

#define MOTION_TURN_SCALE 1.25

#define MOTION_SLOW_DECAY_MIN 0.5

#define MOTION_FAST_DECAY_MIN 0.5

#define MOTION_MIN_SPEED (-500.0f)


/** Key-repeat deadline A in space_flight_keys. [inf] (DOS 0x211298) */
extern int g_flight_phaser_key_deadline;  /**< DOS 0x211298 */

/** Key-repeat deadline B. [inf] (DOS 0x21129c) */
extern int g_flight_torpedo_key_deadline;  /**< DOS 0x21129c */

/** Key-repeat deadline C. [inf] (DOS 0x2112a0) */
extern int g_flight_zoom_in_key_deadline;  /**< DOS 0x2112a0 */

/** Deadline set to now + 1 second (0x123). [inf] (DOS 0x2112a4) */
extern int g_flight_zoom_out_key_deadline;  /**< DOS 0x2112a4 */

/** Key-repeat deadline E. [inf] (DOS 0x2112a8) */
extern int g_flight_full_view_key_deadline;  /**< DOS 0x2112a8 */

/** Deadline set to now + 0x48 ticks. [inf] (DOS 0x2112c4) */
extern int g_flight_cheat_key_deadline;  /**< DOS 0x2112c4 */

/** Flag set to 1 when a flight key is held. [inf] (DOS 0x2112b4) */
extern byte g_flight_cheat_menu_drawn;  /**< DOS 0x2112b4 */

/** Flight key state flag B. [inf] (DOS 0x2112bc) */
extern int g_flight_pitch_release_time;  /**< DOS 0x2112bc */

/** Flight key state flag C. [inf] (DOS 0x2112b8) */
extern int g_flight_yaw_release_time;  /**< DOS 0x2112b8 */

/** Flight key state flag D. [inf] (DOS 0x2112c0) */
extern int g_flight_roll_release_time;  /**< DOS 0x2112c0 */


struct KeyState;

void texture_nop(void);


/** |x|, written out with x evaluated again in each branch (as the original). */
#define TEXTURE_FABS(x) ((x) > 0 ? (x) : -(x))

/** Percent chance (0-100) that a ship's shot hits its target (+0x548): less for a fast target (speed +0x194 / 1000),
 *  more for a large one (radius +0x2c / 2460, 0.7-1.0) and a near one (range 0-11255 gives 1.0-0.9).
 *  @note DOS VA 0x88bfa [asm]; weapons.cpp calls it. */
int texture_hit_chance(CombatShip *ship)
{
  int unused;                 /**< never used; it shifts the stack slots as in the original */
  float speed_abs;
  float range_factor;
  float size_factor;
  int chance;
  float radius;

  float distance = vec_distance((Vec3f *)((intptr)ship + SHIP_POSITION_AT), (Vec3f *)((intptr)ship->target + SHIP_POSITION_AT));
  radius = ship->target->radius;
  {
    float speed;

    speed = ship->target->motion.speed / 1000.0;
    size_factor = radius / 2460.0 * 0.3 + 0.7;
    range_factor = (BEAM_RANGE - distance) / BEAM_RANGE * 0.1 + 0.9;
    speed_abs = TEXTURE_FABS(speed);
    chance = TEXTURE_FABS(1 - speed_abs * TEXTURE_FABS(1 - size_factor * range_factor)) * 100.0;
  }
  return chance;
}


/** Loads an .IMG, .LBM or .PCX file as a texture. @return 0 when it cannot be read.
 *  @note DOS VA 0x88da0, 432 bytes. */
Bitmap *texture_load_file(char *file)
{
  Image image;
  Bitmap *texture;
  int at;
  unsigned int i;
  char extension[4];
  short error;

  texture = 0;
  if (sttng3d_open(file,"rb") == 0) {
    return 0;
  }
  at = strlen(file) - EXTENSION_LENGTH;
  for (i = 0; i < EXTENSION_LENGTH; at++, i++) {
    extension[i] = toupper((signed char)file[at]);
  }
  image.palette = 0;
  image.pixels = 0;
  if (strnicmp(extension,"IMG",3) == 0) {
    error = image_read_img(&image);
  }
  else if (strnicmp(extension,"LBM",3) == 0) {
    error = image_read_lbm(&image);
  }
  else if (strnicmp(extension,"PCX",3) == 0) {
    error = image_read_pcx(&image);
  }
  if (error == 0) {
    texture = (Bitmap *)mem_alloc(sizeof(Bitmap),file,"..\\space\\texture.cpp",0x94);
    if (texture == 0) {
      mem_free(image.palette,"..\\space\\texture.cpp",0x98);
      return 0;
    }
    mem_free(image.palette,"..\\space\\texture.cpp",0x9c);
    texture->unused_zero = 0;
    texture->width = image.width;
    texture->height = image.height;
    texture->pixels = image.pixels;
    texture->extra_pixels = 0;
  }
  sttng3d_close();
  return texture;
}

/** @brief Frees a texture and its pixels.
 *  @note DOS VA 0x88f50, 84 bytes. */
void texture_free(Bitmap *texture)

{
  if (texture->pixels != 0) {
    mem_free(texture->pixels,"..\\space\\texture.cpp",0xae);
  }
  texture->pixels = 0;
  mem_free(texture,"..\\space\\texture.cpp",0xb2);
  return;
}

Material *texture_find_slot(Model *mesh, const char *name)
{
  Material *found;
  Material *entry;

  found = 0;
  entry = 0;
  entry = mesh->materials;
  while (entry->bitmap != 0) {
    if (strcmp(entry->texture, name) == 0) {
      found = entry;
      break;
    }
    entry++;
  }
  return found;
}

/** @brief Replaces a named texture on a 3D object's mesh, optionally returning the previous texture.
 *  @note [asm] DOS VA 0x89008, 88 bytes. */
void texture_replace(Object3D *object, Bitmap *new_tex, Bitmap **old_tex_out, const char *name)
{
  ObjectRec *lod;
  Model *mesh;
  Material *entry;

  lod = object->lods;
  mesh = lod->model;
  entry = texture_find_slot(mesh, name);
  if (entry != 0) {
    if (old_tex_out != 0) {
      *old_tex_out = entry->bitmap;
    }
    entry->bitmap = new_tex;
  }
}

/** @brief Assigns a non-null texture pointer to a named material slot on a 3D object's mesh.
 *  @note [asm] DOS VA 0x89060, 79 bytes. */
void texture_assign(Object3D *object, Bitmap *new_tex, const char *name)
{
  ObjectRec *lod;
  Model *mesh;
  Material *entry;

  lod = object->lods;
  mesh = lod->model;
  entry = texture_find_slot(mesh, name);
  if (entry != 0 && new_tex != 0) {
    entry->bitmap = new_tex;
  }
}

/** @brief No-op stub.
 *  @note [asm] DOS VA 0x890af, 17 bytes. */
void texture_nop(void)
{
}

/** @brief Allocates and initializes an ANIMTEXTURE wrapper around a validated 'SPRT' animation asset.
 *  @note [asm] DOS VA 0x890c0, 444 bytes. */
AnimTexture *texture_anim_create(T3DANIM *sprt, const char *tag)
{
  AnimTexture *anim;

  if (sprt->tag != 'SPRT') {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Animation seems corrupt!\n", "..\\space\\texture.cpp", 0x165);
    return 0;
  }
  anim = (AnimTexture *)mem_alloc(sizeof(AnimTexture), tag, "..\\space\\texture.cpp", 0x16a);
  if (sprt->packed) {
    anim->pixels = mem_alloc(sprt->width * sprt->height + 0x14, "expand", "..\\space\\texture.cpp", 0x16e);
    anim->packed = 1;
  } else {
    anim->pixels = 0;
    anim->packed = 0;
  }
  if (anim == 0) {
    mono_print("Could not create ANIMTEXTURE struct! \n");
    return 0;
  }
  anim->bitmap = (Bitmap *)mem_alloc(sizeof(Bitmap), (const char *)tag, "..\\space\\texture.cpp", 0x17d);
  if (anim->bitmap == 0) {
    mono_print("Could not create ANIMTEXTURE struct! \n");
    mem_free(anim, "..\\space\\texture.cpp", 0x182);
    return 0;
  }
  anim->source = sprt;
  anim->old_bitmap = 0;
  anim->frame = 0;
  anim->frame_tick = 0;
  anim->bitmap->unused_zero = 0;
  anim->bitmap->unused_zero_b = 0;
  anim->bitmap->unused_zero_c = 0;
  anim->bitmap->width = sprt->width;
  anim->bitmap->height = sprt->height;
  anim->bitmap->pixels = anim->source->frames[0];
  return anim;
}

/** @brief Binds an animated texture object to a named material slot on a 3D ship mesh.
 *  @note [asm] Mac TrekGame.ppc: 0x158b64; DOS VA 0x8927c, 134 bytes. */
bool texture_bind_animation(Object3D *obj_wrapper, AnimTexture *anim_tex, char *name)
{
  ObjectRec *obj;
  Model *mesh;
  Material *entry;

  obj = 0;
  mesh = 0;
  entry = 0;
  obj = obj_wrapper->lods;
  mesh = obj->model;
  entry = texture_find_slot(mesh, name);
  if (entry != 0) {
    anim_tex->old_bitmap = entry->bitmap;
    anim_tex->slot = &entry->bitmap;
    *anim_tex->slot = anim_tex->bitmap;
    return 1;
  }
  return 0;
}

/** @brief Advances an animated texture to its next frame when its frame timer elapses.
 *  @note [asm] DOS VA 0x89302, 281 bytes. */
int texture_anim_step(AnimTexture *anim)
{
  if (anim == (AnimTexture *)(int *)0) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Cannot play null texture.\n", "..\\space\\texture.cpp", 0x1c2);
    return 0;
  }
  if (anim->packed) {
    image_unpack(anim->source->width, anim->source->height, anim->source->frames[anim->frame], anim->pixels);
    anim->bitmap->pixels = anim->pixels;
  } else {
    anim->bitmap->pixels = anim->source->frames[anim->frame];
  }
  if ((anim->frame_tick + anim->source->frame_delay) < g_game_clock) {
    anim->frame++;
    anim->frame_tick = g_game_clock;
  }
  if (anim->frame < 0 || anim->frame >= anim->source->frame_count) {
    anim->frame = 0;
  }
  if (anim->slot != 0) {
    *anim->slot = anim->bitmap;
  }
  return anim->frame;
}

/** @brief Frees an animated texture.
 *  @note DOS VA 0x8941b, 140 bytes. */
void texture_anim_free(AnimTexture *texture)

{
  if (texture == 0) {
    mono_print("Tried to free a null texture!\n");
  }
  else {
    if (texture->pixels != 0) {
      mem_free(texture->pixels,"..\\space\\texture.cpp",0x1eb);
    }
    if (texture->bitmap != 0) {
      mem_free(texture->bitmap,"..\\space\\texture.cpp",0x1ee);
    }
    texture->bitmap = 0;
    mem_free(texture,"..\\space\\texture.cpp",0x1f2);
  }
  return;
}

/** @brief Initializes tactical grid tracking state for all combat ships and resets grid lines.
 *  @note [asm] DOS VA 0x894b4, 167 bytes. */
void texture_grid_init(void)
{
  uint idx;
  int color;

  for (idx = 0; idx < g_combat_state->ship_count; idx++) {
    color = g_tex_ship_table[g_combat_state->ships[idx]->ship_class];
    texture_grid_init_ship(g_combat_state->ships[idx], color, color);
  }
  memset(g_tactical_grid, 0, GRID_LINES * sizeof(TacticalGridLine));
  memcpy(&g_grid_previous_position, &g_combat_state->player->motion.position, sizeof(g_combat_state->player->motion.position));
}

/** @brief Sets a ship's starting state on the tactical grid. */
void texture_grid_init_ship(CombatShip *ship,int color,int second_color)

{
  ship->next_trail_tick = 0;
  ship->marker_drawn = 0;
  ship->marker_color = color;
  ship->marker_color_2 = second_color;
  ship->marker_x = 0;
  ship->marker_y = 0;
  ship->marker_ground_x = 0;
  ship->marker_ground_y = 0;
  memset(ship->marker_trail,0,sizeof(ship->marker_trail));
  memset(ship->marker_points,0,sizeof(ship->marker_points));
  return;
}

/** @brief Draws the tactical grid; it flickers or fails when the sensors lack power.
 *  @note DOS VA 0x895f9, 425 bytes. */
void texture_grid_draw(void)
{
  CombatShip **ships;
  uint count;

  ships = g_combat_state->ships;
  count = g_combat_state->ship_count;
  if (CLOCK_DISTANCE(g_grid_static_deadline) > SECONDS(10)) {
    g_grid_static_deadline = g_game_clock;
  }
  if (g_grid_static_deadline < g_game_clock) {
    g_tex_power_percent = ship_sensors_percent(0);
    if ((int)g_tex_power_percent > SENSORS_FULL) {
      g_tex_power_percent = 100;
    }
    else if ((int)g_tex_power_percent < SENSORS_NONE) {
      g_tex_power_percent = 0;
    }
    if ((int)g_tex_power_percent < LOCK_LOST_POWER) {
      if ((int)g_tex_power_percent < DISARM_POWER) {
        if (g_weapons_armed) {
          g_weapons_armed = 0;
          anim_set_weapons(g_weapons_armed);
        }
      }
      g_space_selection_active = 0;
      g_space_menu_enabled = 0;
      g_grid_static_on = 0;
      if (g_tex_power_percent == 0) {
        g_combat_state->player->flags |= SHIP_SENSORS_DEAD;
      }
      else {
        g_combat_state->player->flags |= SHIP_SENSORS_WEAK;
      }
    }
    else {
      g_combat_state->player->flags &= ~SHIP_SENSORS_DEAD;
      g_combat_state->player->flags &= ~SHIP_SENSORS_WEAK;
      g_space_selection_active = 1;
      g_grid_static_on = 1;
    }
    g_grid_static_deadline = g_game_clock + SECONDS(10);
  }
  texture_draw_tactical_grid(ships,count);
  if (g_grid_static_on || (int)util_random_below(100) < (int)g_tex_power_percent) {
    texture_grid_place_ships(ships,count);
    texture_grid_plot_ships(ships,count);
    texture_grid_plot_torpedoes();
  }
}

/** Global tactical grid. [inf] (DOS 0x2110d0) */
extern TacticalGridLine g_tactical_grid[];  /**< DOS 0x2110d0 */
/** Global grid previous position. [inf] (DOS 0x2110b8) */
extern Vec3f g_grid_previous_position;  /**< DOS 0x2110b8 */
/** Global grid camera delta. [inf] (DOS 0x2110c4) */
extern Vec3f g_grid_camera_delta;  /**< DOS 0x2110c4 */
/** Global grid offset x. [inf] (DOS 0x211280) */
extern float g_grid_offset_x;  /**< DOS 0x211280 */
/** Global grid offset y. [inf] (DOS 0x211284) */
extern float g_grid_offset_y;  /**< DOS 0x211284 */
/** Global grid offset depth. [inf] (DOS 0x211288) */
extern float g_grid_offset_depth;  /**< DOS 0x211288 */
/** Global grid pixel x. [inf] (DOS 0x21128c) */
extern int g_grid_pixel_x;  /**< DOS 0x21128c */
/** Global grid pixel y. [inf] (DOS 0x211290) */
extern int g_grid_pixel_y;  /**< DOS 0x211290 */
/** Global grid pixel depth. [inf] (DOS 0x211294) */
extern int g_grid_pixel_depth;  /**< DOS 0x211294 */

/** The tactical grid's layout. */
struct TacticalGridView {
  int size;                /**< world size shown; half of it each way */
  int detail;              /**< +4: grid detail, 4 (zoomed out) to 0x40 (zoomed in) */
  float scale_x;           /**< +8: world units per pixel across */
  float scale_depth;       /**< +0xc: per pixel for depth */
  float scale_height;      /**< +0x10 */
  float scale_height2;     /**< +0x14 */
  float zoom;              /**< +0x18: the last zoom factor (2 out, 0.5 in) */
  int icon_size;           /**< +0x1c: half the ship marker size */
};
extern TacticalGridView g_grid_view;   /**< DOS 0x167ae8 */

/** Ship position, grid spacing, and projection scratch for rendering the grid. */
struct TacticalGridFrame {
  Vec3f position;
  int cell_count;
  int spacing;
  int line_count;
  int depth_inset;
  int depth_row;
};

/** Update the tactical grid as the ship moves and redraw its projected depth rows.
 *  @note DOS VA 0x897a2, 1193 bytes. */
void texture_draw_tactical_grid(CombatShip **ships, int count)
{
  TacticalGridFrame frame;

  frame.line_count = 0;
  frame.depth_inset = 0;
  frame.depth_row = 0;
  texture_grid_erase_ships(ships,count);
  cpputils_fill_rect(WALL_LEFT,WALL_TOP,WALL_RIGHT,WALL_BOTTOM,COLOR_GREY_2);
  while (g_tactical_grid[frame.line_count].y != 0) {
    screen_draw_hline(g_tactical_grid[frame.line_count].y, g_tactical_grid[frame.line_count].left, g_tactical_grid[frame.line_count].right,COLOR_GREY_2);
    frame.line_count++;
  }
  memset(g_tactical_grid, 0, GRID_LINES * sizeof(TacticalGridLine));
  frame.spacing = g_grid_view.detail;
  frame.cell_count = GRID_HALF_WIDTH / frame.spacing;
  memcpy(&frame.position, &g_combat_state->player->motion.position, sizeof(frame.position));
  g_grid_camera_delta.x = g_grid_previous_position.x - frame.position.x;
  g_grid_camera_delta.y = g_grid_previous_position.y - frame.position.y;
  g_grid_camera_delta.z = g_grid_previous_position.z - frame.position.z;
  g_grid_offset_x -= g_grid_camera_delta.x * GRID_SCALE_X * frame.spacing;
  {
    g_grid_offset_y -= g_grid_camera_delta.z * GRID_SCALE_X * frame.spacing;
    g_grid_offset_depth -= g_grid_camera_delta.y / GRID_SCALE_Y * frame.spacing;
    while (frame.spacing < g_grid_offset_x) {
      g_grid_offset_x -= frame.spacing;
    }
    while (0.0f > g_grid_offset_x) {
      g_grid_offset_x = frame.spacing + g_grid_offset_x;
    }
    while (frame.spacing < g_grid_offset_y) {
      g_grid_offset_y -= frame.spacing;
    }
    while (0.0f > g_grid_offset_y) {
      g_grid_offset_y = frame.spacing + g_grid_offset_y;
    }
    while (frame.spacing < g_grid_offset_depth) {
      g_grid_offset_depth -= frame.spacing;
    }
    while (0.0f > g_grid_offset_depth) {
      g_grid_offset_depth = frame.spacing + g_grid_offset_depth;
    }
    g_grid_pixel_x = g_grid_offset_x;
    g_grid_pixel_y = g_grid_offset_y;
    g_grid_pixel_depth = g_grid_offset_depth;
    unsigned int index;
    for (index = 0; index < frame.cell_count; index++) {
      screen_draw_vline(index * frame.spacing + WALL_LEFT + g_grid_pixel_x,WALL_TOP,WALL_BOTTOM,COLOR_GREY_3);
      screen_draw_hline(index * frame.spacing + WALL_TOP + g_grid_pixel_y,WALL_LEFT,WALL_RIGHT,COLOR_GREY_3);
    }
    frame.line_count = 0;
    for (index = 0; index < (frame.cell_count >> 1); index++) {
      frame.depth_row = index * (frame.spacing >> 1) + (g_grid_pixel_depth >> 1);
      frame.depth_inset = (int)(frame.depth_row * 1.6041666);
      frame.depth_row = frame.depth_row + WALL_BOTTOM_ROW;
      if (frame.depth_row >= WALL_BOTTOM_ROW + 1) {
        if (GRID_LAST_ROW < frame.depth_row) {
          break;
        }
        g_tactical_grid[frame.line_count].left = FLOOR_LEFT - frame.depth_inset;
        g_tactical_grid[frame.line_count].right = FLOOR_RIGHT - frame.depth_inset;
        g_tactical_grid[frame.line_count].y = frame.depth_row;
        screen_draw_hline(g_tactical_grid[frame.line_count].y, g_tactical_grid[frame.line_count].left, g_tactical_grid[frame.line_count].right,COLOR_GREY_3);
        frame.line_count++;
        if (frame.line_count >= GRID_LINES) {
          break;
        }
      }
    }
    g_tactical_grid[frame.line_count].y = 0;
    g_tactical_grid[frame.line_count].left = 0;
    g_tactical_grid[frame.line_count].right = 0;
    screen_draw_vline(WALL_LEFT,WALL_TOP,WALL_BOTTOM,COLOR_GREY_3);
    screen_draw_vline(WALL_RIGHT,WALL_TOP,WALL_BOTTOM,COLOR_GREY_3);
    screen_draw_hline(WALL_TOP,WALL_LEFT,WALL_RIGHT,COLOR_GREY_3);
    screen_draw_hline(WALL_BOTTOM,WALL_LEFT,WALL_RIGHT,COLOR_GREY_3);
    screen_draw_line(0x50,0xdd,6,0x10a,COLOR_GREY_3);
    screen_draw_line(0xc6,0x10a,0x110,0xdd,COLOR_GREY_3);
    screen_draw_line(5,0x4a,0x50,0x1d,COLOR_GREY_3);
    screen_mark_dirty(GRID_VIEW);
    memcpy(&g_grid_previous_position, &frame.position, sizeof(frame.position));
  }
}


extern float g_camera_zoom;               /**< DOS 0x167ee4: advanced 0.75 by each grid zoom */

/** Place each ship on the tactical grid: relative to the grid centre (the camera ship), a ship outside half the grid
 *  size or rejected by texture_ship_is_cloaked is hidden (+0x7a4 = 0); otherwise its marker rectangle (+0x71c..+0x728) is set and
 *  it is shown only when that lies inside the grid area.
 *  @note DOS VA 0x89c4b [asm]. */
void texture_grid_place_ships(CombatShip **ships, unsigned int count)
{
  int depth_px;
  int height_px;
  int height2_px;
  int x_px;
  int left;
  int right;
  int top;
  int bottom;
  int half;
  float scale_x;
  float scale_depth;
  float scale_height;
  float scale_height2;
  float dx;
  float dy;
  float dz;
  TacticalGridView *grid;
  unsigned int i;

  for (i = 0; i < count; i++) {
    dx = ships[i]->motion.position.x - g_grid_previous_position.x;
    dy = ships[i]->motion.position.y - g_grid_previous_position.y;
    dz = ships[i]->motion.position.z - g_grid_previous_position.z;
    grid = &g_grid_view;
    half = grid->size >> 1;
    scale_x = grid->scale_x;
    scale_depth = grid->scale_depth;
    scale_height = grid->scale_height;
    scale_height2 = grid->scale_height2;
    if (half < TEXTURE_FABS(dz) || half < TEXTURE_FABS(dx) || half < TEXTURE_FABS(dy)) {
      ships[i]->marker_visible = 0;
    } else if (texture_ship_is_cloaked(ships[i])) {
      ships[i]->marker_visible = 0;
    } else {
      depth_px = (half + dz) / scale_depth;
      height_px = dy / scale_height;
      height2_px = dy / scale_height2;
      x_px = dx / scale_x;
      left = x_px + height_px + GRID_CENTRE_X;
      right = x_px + height_px + GRID_CENTRE_X;
      top = GRID_FLOOR_FRONT - (height2_px + depth_px);
      bottom = GRID_FLOOR_FRONT - height2_px;
      ships[i]->marker_x = left;
      ships[i]->marker_ground_x = right;
      ships[i]->marker_y = top;
      ships[i]->marker_ground_y = bottom;
      if (left < GRID_LEFT || left > GRID_RIGHT || top < GRID_TOP || GRID_BOTTOM - g_grid_view.icon_size * 2 < top ||
          bottom < GRID_TOP || bottom > GRID_BOTTOM || bottom - g_grid_view.icon_size * 2 < top)
        ships[i]->marker_visible = 0;
      else
        ships[i]->marker_visible = 1;
    }
  }
}

/** @brief Draws the ships' marks and tracks on the tactical grid; the target's mark blinks.
 *  @note DOS VA 0x89ef5, 1455 bytes. */
void texture_grid_plot_ships(CombatShip **ships, uint count)

{
  uint i;
  int wait;
  
  if ((g_grid_ships_flash_deadline - g_game_clock) > 0) {
    wait = g_grid_ships_flash_deadline - g_game_clock;
  }
  else {
    wait = -(g_grid_ships_flash_deadline - g_game_clock);
  }
  if (SECONDS(15) < wait) {
    g_grid_ships_flash_deadline = g_game_clock;
  }
  for (i = 0; i < count; i++) {
    if ((signed char)ships[i]->marker_visible != (signed char)'\0') {
      if (ships[i] == g_combat_state->target) {
        if (g_grid_ships_flash_on != (byte)0) {
          screen_draw_vline(ships[i]->marker_x, ships[i]->marker_y + g_grid_view.icon_size, ships[i]->marker_ground_y, ships[i]->marker_color);
          cpputils_fill_rect(ships[i]->marker_x - g_grid_view.icon_size, ships[i]->marker_y - g_grid_view.icon_size, ships[i]->marker_x + g_grid_view.icon_size, ships[i]->marker_y + g_grid_view.icon_size, ships[i]->marker_color);
        }
        else {
          screen_draw_vline(ships[i]->marker_x, ships[i]->marker_y + g_grid_view.icon_size, ships[i]->marker_ground_y,COLOR_GREY_5);
          cpputils_fill_rect(ships[i]->marker_x - g_grid_view.icon_size, ships[i]->marker_y - g_grid_view.icon_size, ships[i]->marker_x + g_grid_view.icon_size, ships[i]->marker_y + g_grid_view.icon_size,COLOR_GREY_5) ;
        }
      }
      else {
        screen_draw_vline(ships[i]->marker_x, ships[i]->marker_y + g_grid_view.icon_size, ships[i]->marker_ground_y, ships[i]->marker_color_2);
        screen_draw_vline(ships[i]->marker_x - g_grid_view.icon_size, ships[i]->marker_y - g_grid_view.icon_size, ships[i]->marker_y + g_grid_view.icon_size, ships[i]->marker_color);
        screen_draw_vline(ships[i]->marker_x + g_grid_view.icon_size, ships[i]->marker_y - g_grid_view.icon_size, ships[i]->marker_y + g_grid_view.icon_size, ships[i]->marker_color);
        screen_draw_hline(ships[i]->marker_y - g_grid_view.icon_size, ships[i]->marker_x - g_grid_view.icon_size, ships[i]->marker_x + g_grid_view.icon_size, ships[i]->marker_color);
        screen_draw_hline(ships[i]->marker_y + g_grid_view.icon_size, ships[i]->marker_x - g_grid_view.icon_size, ships[i]->marker_x + g_grid_view.icon_size, ships[i]->marker_color);
      }
      screen_mark_dirty (ships[i]->marker_x - g_grid_view.icon_size, ships[i]->marker_y - g_grid_view.icon_size, ships[i]->marker_x + g_grid_view.icon_size, ships[i]->marker_ground_y);
      ships[i]->marker_drawn = 1;
      texture_draw_tactical_track(ships[i],ships[i]->marker_trail, ships[i]->marker_color);
      if (ships[i]->next_trail_tick < g_game_clock) {
        memmove(&ships[i]->marker_trail[0], &ships[i]->marker_trail[1],(TRACK_POINTS - 1) * sizeof(ships[i]->marker_trail[0]));
        ships[i]->marker_trail[TRACK_POINTS - 1].x = ships[i]->motion.position.x;
        ships[i]->marker_trail[TRACK_POINTS - 1].y = ships[i]->motion.position.y;
        ships[i]->marker_trail[TRACK_POINTS - 1].z = ships[i]->motion.position.z;
        ships[i]->next_trail_tick = g_game_clock + SECONDS(1);
      }
    }
  }
  if (g_game_clock > g_grid_ships_flash_deadline) {
    g_grid_ships_flash_on = g_grid_ships_flash_on ^ 1;
    g_grid_ships_flash_deadline = g_game_clock + SECOND_PART(4);
  }
  return;
}

/** @brief Erases ship icon markers on the tactical grid for all visible ships.
 *  @note [asm] DOS VA 0x8a4a4, 315 bytes. */
void texture_grid_erase_ships(CombatShip **ships, uint count)
{
  uint idx;
  int icon_sz;
  int half_sz;

  icon_sz = g_grid_view.icon_size;
  half_sz = g_grid_view.icon_size >> 1;
  for (idx = 0; idx < count; idx++) {
    if ((signed char)ships[idx]->marker_visible != (signed char)'\0') {
      if ((signed char)ships[idx]->marker_drawn != (signed char)'\0') {
        screen_draw_vline(ships[idx]->marker_x, ships[idx]->marker_y + g_grid_view.icon_size, ships[idx]->marker_ground_y, COLOR_GREY_2);
        cpputils_fill_rect(ships[idx]->marker_x - g_grid_view.icon_size, ships[idx]->marker_y - g_grid_view.icon_size, ships[idx]->marker_x + g_grid_view.icon_size, ships[idx]->marker_y + g_grid_view.icon_size, COLOR_GREY_2);
      }
      ships[idx]->marker_drawn = 0;
    }
  }
}

/** Zoom the tactical grid out: erase the ship markers, double the grid size and scales, halve the detail
 *  (down to 4), shrink the icons and advance DOS 0x167ee4 by 0.75.
 *  @note DOS VA 0x8a5df [asm]. */
void texture_grid_zoom_out(void)
{
  CombatShip *ship;
  int *marks;
  int n;
  int i;

  if (g_grid_view.detail > SMALLEST_CELL) {
    if ((char)g_space_env->full_view != (char)0) {
      texture_draw_tactical_grid(g_combat_state->ships, g_combat_state->ship_count);
      texture_grid_erase_ships(g_combat_state->ships, g_combat_state->ship_count);
    }
    g_grid_view.zoom = 2.0f;
    g_grid_view.size = g_grid_view.size * g_grid_view.zoom;
    g_grid_view.detail = (float)(double)g_grid_view.detail * (1.0f / g_grid_view.zoom);   /* the casts make the compiler load detail first */
    g_grid_view.scale_x = g_grid_view.zoom * g_grid_view.scale_x;
    g_grid_view.scale_depth = g_grid_view.zoom * g_grid_view.scale_depth;
    g_grid_view.scale_height = g_grid_view.zoom * g_grid_view.scale_height;
    g_grid_view.scale_height2 = g_grid_view.zoom * g_grid_view.scale_height2;
    g_grid_view.icon_size--;
    for (n = 0; n < g_combat_state->ship_count; n++) {
      ship = g_combat_state->ships[n];
      marks = ship->marker_points;
      for (i = 0; i < TRACK_POINTS; i++)
        screen_put_pixel(marks[i * 2], marks[i * 2 + 1], COLOR_GREY_2);
      i = TRACK_POINTS * 2;
      if (marks[i] != 0)
        screen_draw_line(marks[i], marks[i + 1], marks[i + 2], marks[i + 3], COLOR_GREY_2);
      memset(ship->marker_trail, 0, sizeof(ship->marker_trail));
      memset(ship->marker_points, 0, sizeof(ship->marker_points));
    }
    g_camera_zoom = g_camera_zoom + 0.75f;
  }
}

/** Zoom the tactical grid in: the mirror of texture_grid_zoom_out (halve size and scales, double the detail up to
 *  0x40, grow the icons, turn DOS 0x167ee4 back by 0.75).
 *  @note DOS VA 0x8a7d2 [asm]. */
void texture_grid_zoom_in(void)
{
  CombatShip *ship;
  int *marks;
  int n;
  int i;

  if (g_grid_view.detail < LARGEST_CELL) {
    if ((char)g_space_env->full_view != (char)0) {
      texture_draw_tactical_grid(g_combat_state->ships, g_combat_state->ship_count);
      texture_grid_erase_ships(g_combat_state->ships, g_combat_state->ship_count);
    }
    g_grid_view.zoom = 0.5f;
    g_grid_view.size = g_grid_view.size * g_grid_view.zoom;
    g_grid_view.detail = (float)(double)g_grid_view.detail * (1.0f / g_grid_view.zoom);   /* the casts make the compiler load detail first */
    g_grid_view.scale_x = g_grid_view.zoom * g_grid_view.scale_x;
    g_grid_view.scale_depth = g_grid_view.zoom * g_grid_view.scale_depth;
    g_grid_view.scale_height = g_grid_view.zoom * g_grid_view.scale_height;
    g_grid_view.scale_height2 = g_grid_view.zoom * g_grid_view.scale_height2;
    g_grid_view.icon_size++;
    for (n = 0; n < g_combat_state->ship_count; n++) {
      ship = g_combat_state->ships[n];
      marks = ship->marker_points;
      for (i = 0; i < TRACK_POINTS; i++)
        screen_put_pixel(marks[i * 2], marks[i * 2 + 1], COLOR_GREY_2);
      i = TRACK_POINTS * 2;
      if (marks[i] != 0)
        screen_draw_line(marks[i], marks[i + 1], marks[i + 2], marks[i + 3], COLOR_GREY_2);
      memset(ship->marker_trail, 0, sizeof(ship->marker_trail));
      memset(ship->marker_points, 0, sizeof(ship->marker_points));
    }
    g_camera_zoom = g_camera_zoom + -0.75f;
  }
}

/** @brief Erases a single ship's tactical grid marker when the tactical display is active.
 *  @note [asm] DOS VA 0x8a9c5, 252 bytes. */
void texture_grid_erase_ship(CombatShip *ship)
{
  int icon_sz;
  int half_sz;

  icon_sz = g_grid_view.icon_size;
  half_sz = g_grid_view.icon_size >> 1;
  if ((signed char)ship->marker_visible != (signed char)'\0') {
    if ((signed char)ship->marker_drawn != (signed char)'\0' && (unsigned char)g_space_env->full_view == 1 && g_ui_mode == SCREEN_TACTICAL) {
      screen_draw_vline(ship->marker_x, ship->marker_y + g_grid_view.icon_size, ship->marker_ground_y, COLOR_GREY_2);
      cpputils_fill_rect(ship->marker_x - g_grid_view.icon_size, ship->marker_y - g_grid_view.icon_size, ship->marker_x + g_grid_view.icon_size, ship->marker_y + g_grid_view.icon_size, COLOR_GREY_2);
    }
    ship->marker_drawn = 0;
    screen_mark_dirty(GRID_VIEW);
  }
}

/** Which side of a ship a point lies on: the point relative to the ship (x, -z, y) is tested
 *  (vec_dot_sign) against three plane normals at 45 degrees, rotated by the ship's orientation (+0x150), giving
 *  bits 4, 2 and 1. weapons_torpedo_launcher_for maps 0, 1, 4 and 5 to the fore launcher.
 *  @note DOS VA 0x8aac1 [asm]. */
uint texture_ship_side_of_point(CombatShip *ship, Vec3f *point)
{
  Vec3f rel;
  Vec3f planes[3];
  float m[12];
  Vec3f normals[3];
  uint side;
  int unused;
  float swap;
  side = 0;
  unused = 0;
  euler_to_matrix(ship->motion.angles.yaw, ship->motion.angles.pitch, ship->motion.angles.roll, m);
  planes[0].x = -0.70710677f;
  planes[0].y = 0;
  planes[0].z = 0.70710677f;
  planes[1].x = 0.5f;
  planes[1].y = -0.70710677f;
  planes[1].z = 0.5f;
  planes[2].x = -0.5f;
  planes[2].y = -0.70710677f;
  planes[2].z = -0.5f;
  vec_mul_matrix(&normals[0], &planes[0], m);
  vec_mul_matrix(&normals[1], &planes[1], m);
  vec_mul_matrix(&normals[2], &planes[2], m);
  rel.x = ship->motion.position.x;
  rel.y = ship->motion.position.y;
  rel.z = ship->motion.position.z;
  rel.x -= point->x;
  rel.y -= point->y;
  rel.z -= point->z;
  swap = rel.y;
  rel.y = -rel.z;
  rel.z = swap;
  if (vec_dot_sign(&normals[0], &rel) == 1) {
    side |= 4;
  }
  if (vec_dot_sign(&normals[1], &rel) == 1) {
    side |= 2;
  }
  if (vec_dot_sign(&normals[2], &rel) == 1) {
    side |= 1;
  }
  return side;
}

/** @brief Returns 1 if the ship is cloaked/invisible to enemy sensors.
 *  @note [asm] Mac TrekGame.ppc: 0x14b8d0; DOS VA 0x8ac6f, 104 bytes. */
bool texture_ship_is_cloaked(CombatShip *ship)
{
  if (ship->cloak_level != CLOAK_FULL) {
    return 0;
  }
  if (ship->ship_class == SHIP_ENTERPRISE) {
    return 0;
  }
  if (((ship->flags & SHIP_HAS_CLOAK) == 0) ? 1 : 0) {
    return 0;
  }
  return 1;
}


/** Absolute value as the original writes it: 0 goes through the negation. */
#define TACTICAL_ABS(v) (0.0F < (v) ? (v) : -(v))

#define TACTICAL_DIRECTION_SCALE 10.0f
#define TACTICAL_MINIMUM_DIRECTION 200.0


/** Redraws up to five tactical track points and the ship's heading marker.
 *  @param ship the ship record: its last drawn points are at +0x768 (five x, y pairs, then the ends of the heading line).
 *  @param points the five new positions in space.
 *  @note DOS VA 0x8acd7, 1781 bytes.
 */
void texture_draw_tactical_track(CombatShip *ship, void *points, unsigned char color)
{
  int *track = ship->marker_points;
  const TacticalGridView *projection = &g_grid_view;
  int half_range = projection->size >> 1;
  float x_divisor = projection->scale_x;
  float z_divisor = projection->scale_depth;
  float y_horizontal_divisor = projection->scale_height;
  float y_vertical_divisor = projection->scale_height2;
  int i;
  char *pixel;
  float x;
  float y;
  float z;
  int vertical_depth;
  int horizontal_skew;
  int projected_y;
  int projected_x;
  int screen_x;
  int screen_y;
  ShipMotion *body;
  float heading_length;
  Vec3f offset;
  int heading_x;
  int heading_y;

  for (i = 0; i < TRACK_POINTS; i++) {
    pixel = (char *)g_frame_buffer + track[i * 2 + 1] * g_screen_width + track[i * 2];
    screen_put_pixel(track[i * 2], track[i * 2 + 1], COLOR_GREY_2);
    if (((Vec3f *)(intptr)points)[i].x == 0.0 && ((Vec3f *)(intptr)points)[i].y == 0.0) {
      continue;
    }
    x = ((Vec3f *)(intptr)points)[i].x - g_grid_previous_position.x;
    y = ((Vec3f *)(intptr)points)[i].y - g_grid_previous_position.y;
    z = ((Vec3f *)(intptr)points)[i].z - g_grid_previous_position.z;
    if (TACTICAL_ABS(z) <= half_range && TACTICAL_ABS(x) <= half_range && TACTICAL_ABS(y) <= half_range) {
      vertical_depth = (half_range + z) / z_divisor;
      horizontal_skew = y / y_horizontal_divisor;
      projected_y = y / y_vertical_divisor;
      projected_x = x / x_divisor;
      screen_x = projected_x + horizontal_skew + GRID_CENTRE_X;
      screen_y = GRID_FLOOR_FRONT - (projected_y + vertical_depth);
      if (screen_x >= 0xc && screen_x <= 0x133 && screen_y >= 0x1e && GRID_BOTTOM - g_grid_view.icon_size * 2 >= screen_y) {
        pixel = (char *)(screen_y * g_screen_width + (intptr)g_frame_buffer + screen_x);
        screen_put_pixel(screen_x, screen_y, color);
        track[i * 2] = screen_x;
        track[i * 2 + 1] = screen_y;
      }
    }
  }
  // The heading line occupies the four words after the five track points.
  i = TRACK_POINTS * 2;
  body = &ship->motion;
  heading_length = body->speed * TACTICAL_DIRECTION_SCALE > TACTICAL_MINIMUM_DIRECTION ? body->speed * TACTICAL_DIRECTION_SCALE : 200.0;
  vec_from_angles(&offset, heading_length, body->angles.yaw, body->angles.pitch);
  x = body->position.x + offset.x - g_grid_previous_position.x;
  y = body->position.y + offset.y - g_grid_previous_position.y;
  z = body->position.z + offset.z - g_grid_previous_position.z;
  if (TACTICAL_ABS(z) > half_range || TACTICAL_ABS(x) > half_range || TACTICAL_ABS(y) > half_range) {
    if (track[i] != 0) {
      screen_draw_line(track[i], track[i + 1], track[i + 2], track[i + 3], COLOR_GREY_2);
    }
    return;
  }
  vertical_depth = (half_range + z) / z_divisor;
  horizontal_skew = y / y_horizontal_divisor;
  projected_y = y / y_vertical_divisor;
  projected_x = x / x_divisor;
  heading_x = projected_x + horizontal_skew + GRID_CENTRE_X;
  heading_y = GRID_FLOOR_FRONT - (projected_y + vertical_depth);
  x = body->position.x - g_grid_previous_position.x;
  y = body->position.y - g_grid_previous_position.y;
  z = body->position.z - g_grid_previous_position.z;
  if (TACTICAL_ABS(z) > half_range || TACTICAL_ABS(x) > half_range || TACTICAL_ABS(y) > half_range) {
    if (track[i] != 0) {
      screen_draw_line(track[i], track[i + 1], track[i + 2], track[i + 3], COLOR_GREY_2);
    }
    return;
  }
  vertical_depth = (half_range + z) / z_divisor;
  horizontal_skew = y / y_horizontal_divisor;
  projected_y = y / y_vertical_divisor;
  projected_x = x / x_divisor;
  screen_x = projected_x + horizontal_skew + GRID_CENTRE_X;
  screen_y = GRID_FLOOR_FRONT - (projected_y + vertical_depth);
  if (heading_x < GRID_LEFT || heading_x > GRID_RIGHT || heading_y < GRID_TOP || GRID_BOTTOM - g_grid_view.icon_size * 2 < heading_y) {
    if (track[i] != 0) {
      screen_draw_line(track[i], track[i + 1], track[i + 2], track[i + 3], COLOR_GREY_2);
    }
    return;
  }
  if (track[i] != 0) {
    screen_draw_line(track[i], track[i + 1], track[i + 2], track[i + 3], COLOR_GREY_2);
  }
  screen_draw_line(screen_x, screen_y, heading_x, heading_y, COLOR_GREY_5);
  pixel = (char *)(heading_y * g_screen_width + (intptr)g_frame_buffer + heading_x);
  screen_put_pixel(heading_x, heading_y, color);
  track[i] = screen_x;
  track[i + 1] = screen_y;
  track[i + 2] = heading_x;
  track[i + 3] = heading_y;
}

#undef TACTICAL_HEADING_COORD

extern int g_grid_dots[100];          /**< DOS 0x210f28: each torpedo's dot on the grid as x << 16 | y, 0 = none */
extern TorpedoFlight *g_torpedoes;              /**< DOS 0x210e98: 100 torpedo records of 0x58 bytes (byte +1 active, position +0x24) */

/** Plot the active torpedoes as dots on the tactical grid: erase each old dot (colour 0x82), then draw (0xa4) and
 *  remember the new one when the torpedo is within the grid and its dot inside the grid area.
 *  @note DOS VA 0x8b3cc [asm]. */
void texture_grid_plot_torpedoes(void)
{
  int depth_px;
  int height_px;
  int height2_px;
  int x_px;
  int x;
  int y;
  int half;
  float scale_x;
  float scale_depth;
  float scale_height;
  float scale_height2;
  float dx;
  float dy;
  float dz;
  TacticalGridView *grid;
  int i;

  i = 0;
  grid = &g_grid_view;
  scale_x = grid->scale_x;
  scale_depth = grid->scale_depth;
  scale_height = grid->scale_height;
  scale_height2 = grid->scale_height2;
  half = grid->size >> 1;
  do {
    if (g_grid_dots[i] != 0)
      screen_put_pixel(g_grid_dots[i] >> 16, g_grid_dots[i] & 0xffff, COLOR_GREY_2);
    if ((signed char)g_torpedoes[i].active != (signed char)0) {
      dx = g_torpedoes[i].position.x - g_grid_previous_position.x;
      dy = g_torpedoes[i].position.y - g_grid_previous_position.y;
      dz = g_torpedoes[i].position.z - g_grid_previous_position.z;
      if (half < TEXTURE_FABS(dz) || half < TEXTURE_FABS(dx) || half < TEXTURE_FABS(dy)) {
        g_grid_dots[i] = 0;
        continue;
      }
      depth_px = (half + dz) / scale_depth;
      height_px = dy / scale_height;
      height2_px = dy / scale_height2;
      x_px = dx / scale_x;
      x = x_px + height_px + GRID_CENTRE_X;
      y = GRID_FLOOR_FRONT - (height2_px + depth_px);
      if (x < GRID_LEFT || x > GRID_RIGHT || y < GRID_TOP || GRID_BOTTOM - g_grid_view.icon_size * 2 < y) {
        g_grid_dots[i] = 0;
        continue;
      }
      screen_put_pixel(x, y, COLOR_RED_4);
      g_grid_dots[i] = x << 16 | y & 0xffff;
      continue;
    }
    g_grid_dots[i] = 0;
  } while (++i < TORPEDO_SLOTS);
}

/** Steering commands generated during collision avoidance. */
struct CollisionSteering {
  unsigned int flags;
  TurnRates axis;
  float throttle;
};

/** Current and desired steering inputs followed by their six saved pairs. */
struct SteeringSamples {
  float current[4];
  float desired[4];
  byte history[0x60];
};

/** Double precision work and the single precision value returned in EAX. */
union CollisionNumber {
  double value;
  int return_bits;
  float return_float;
};

/** Scratch values for collision avoidance and impact damage. */
struct CollisionFrame {
  int roll_negative;
  int roll_sign;
  int pitch_negative;
  int pitch_sign;
  int axis_step;
  int yaw_negative;
  int yaw_sign;
  CollisionSteering *steering;
  SteeringSamples *samples;
  TurnRates *steering_axis;
  float collision_radius;
  float separation;
  int copy_steering_history;
  byte player_ship;
  byte padding_after_player[3];
  byte automatic_steering;
  byte padding_after_steering[3];
};

/** Steer away from a nearby target and apply impact effects when their hulls overlap.
 *  @note DOS VA 0x8b634, 1587 bytes. */
void texture_avoid_collision(CombatShip *ship)
{
  CollisionFrame frame;

  frame.copy_steering_history = 0;
  frame.player_ship = 0;
  frame.automatic_steering = 0;
  if (ship->ship_class == SHIP_ENTERPRISE) {
    frame.player_ship = 1;
  }
  if ((!frame.player_ship || (frame.player_ship && ship->autopilot)) ||
      (frame.player_ship && g_space_env->delegate_on)) {
    frame.automatic_steering = 1;
  }

  if (frame.automatic_steering) {
    frame.steering = (CollisionSteering *)&ship->motion.steering;
    frame.steering_axis = &frame.steering->axis;
    if (ship->target != 0 && flight_ships_too_close(ship, ship->target)) {
      mono_print("Collision Imminent\n");
      ship->tactics_resume_tick = g_game_clock + SECONDS(5);
      ship->tactics_tick = g_game_clock + SECONDS(5);
      ship->assessment_tick = g_game_clock + SECONDS(5);
      ship->combat_update_tick = g_game_clock + SECONDS(5);
      texture_turn_towards(ship,&ship->target->motion.position,frame.steering_axis);
      if (frame.steering_axis->yaw == 0.0f) {
        frame.steering_axis->yaw = 1.0f;
      }
      if (frame.steering_axis->pitch == 0.0f) {
        frame.steering_axis->pitch = 1.0f;
      }
      if (frame.steering_axis->roll == 0.0f) {
        frame.steering_axis->roll = 1.0f;
      }
      if (frame.steering_axis->yaw > 0.0f) {
        frame.yaw_sign = 1;
      }
      else {
        if (0.0f > frame.steering_axis->yaw) {
          frame.yaw_negative = -1;
        }
        else {
          frame.yaw_negative = 0;
        }
        frame.yaw_sign = frame.yaw_negative;
      }
      frame.axis_step = -frame.yaw_sign * 100;
      frame.steering_axis->yaw = frame.axis_step;
      if (frame.steering_axis->pitch > 0.0f) {
        frame.pitch_sign = 1;
      }
      else {
        if (0.0f > frame.steering_axis->pitch) {
          frame.pitch_negative = -1;
        }
        else {
          frame.pitch_negative = 0;
        }
        frame.pitch_sign = frame.pitch_negative;
      }
      frame.axis_step = -frame.pitch_sign * 100;
      frame.steering_axis->pitch = frame.axis_step;
      if (frame.steering_axis->roll > 0.0f) {
        frame.roll_sign = 1;
      }
      else {
        if (0.0f > frame.steering_axis->roll) {
          frame.roll_negative = -1;
        }
        else {
          frame.roll_negative = 0;
        }
        frame.roll_sign = frame.roll_negative;
      }
      frame.axis_step = -frame.roll_sign * 100;
      frame.steering_axis->roll = frame.axis_step;
      frame.steering->throttle = 100.0f;
      if (ship->motion.speed < COLLISION_SPEED_LOW) {
        ship->motion.speed += g_frame_seconds * ESCAPE_SPEED_GAIN;
        ship->motion.desired_speed += g_frame_seconds * ESCAPE_SET_SPEED_GAIN;
      }
      else {
        if (ship->motion.speed > COLLISION_SPEED_HIGH) {
          ship->motion.speed -= g_frame_seconds * ESCAPE_SPEED_LOSS;
          ship->motion.desired_speed -= g_frame_seconds * ESCAPE_SET_SPEED_LOSS;
        }
        frame.steering->throttle = 0.0f;
      }

      frame.collision_radius = MIN(ship->radius, ship->target->radius);
      frame.separation = vec_distance(&ship->motion.position, &ship->target->motion.position);
      if (frame.collision_radius > frame.separation) {
        scanner_add_message(ship->slot,"Collision Imminent");
        if (!!(texture_ship_is_cloaked(ship))) {
          ship->systems->apply_beam_hit(util_random_below(5),util_random_below(2000) + 2000);
        }
        else {
          ship->systems->apply_beam_hit(util_random_below(5),util_random_below(200) + 200);
        }
        if (!!texture_ship_is_cloaked(ship->target)) {
          ship->target->systems->apply_beam_hit(util_random_below(5),util_random_below(2000) + 2000);
        }
        else {
          ship->target->systems->apply_beam_hit(util_random_below(5),util_random_below(200) + 200);
        }
        if (frame.collision_radius > frame.separation * 2.0) {
          if (util_random_below(5) == 2) {
            fx_ship_destroyed(ship);
          }
          else {
            fx_explosion_start(ship);
          }
          if (util_random_below(5) == 2) {
            fx_ship_destroyed(ship->target);
          }
          else {
            fx_explosion_start(ship->target);
          }
        }
        else {
          fx_explosion_start(ship);
          fx_explosion_start(ship->target);
        }
      }
    }
    else {
      if (((signed char)ship->has_waypoint != (signed char)'\0') && (ship->combat_update_tick < g_game_clock)) {
        texture_turn_towards(ship,&ship->waypoint,frame.steering_axis);
      }
    }
    /* The DOS handler keeps the immediate steering history copy disabled. */
    if (frame.copy_steering_history) {
      frame.samples = (SteeringSamples *)ship->steering_samples;
      memmove(frame.samples->history, frame.samples, sizeof(frame.samples->history));
      frame.samples->desired[0] = frame.steering_axis->yaw;
      frame.samples->desired[2] = frame.steering_axis->roll;
      frame.samples->current[0] = frame.steering_axis->yaw;
      frame.samples->current[2] = frame.steering_axis->roll;
      frame.samples->desired[1] = frame.steering_axis->pitch;
      frame.samples->desired[3] = frame.steering->throttle;
      frame.samples->current[1] = frame.steering_axis->pitch;
      frame.samples->current[3] = frame.steering->throttle;
    }
    else {
      flight_smooth_controls(ship->steering_samples, &frame.steering_axis->yaw, &frame.steering_axis->pitch, &frame.steering_axis->roll, &frame.steering->throttle);
    }
  }
  texture_update_ship_motion(ship, frame.automatic_steering);
}

/** World-space position or displacement in ship coordinates. */

struct Object3D;

#define SHIP_TURN_FULL_RANGE 23.0f
#define SHIP_ROTATION_INPUT_LIMIT 100.0
#define SHIP_ROTATION_CURVE_SCALE 83.0
#define SHIP_THROTTLE_INPUT_LIMIT 100.0
#define SHIP_THROTTLE_CURVE_SCALE 39.0
#define SHIP_TURN_THROTTLE_LIMIT 100.0
#define SHIP_TURN_THROTTLE_SCALE 23.0

/** Global ship turn speed limit. [inf] (DOS 0x167d28) */
extern float ship_turn_speed_limit;  /**< DOS 0x167d28 */
/** Global ship turn at speed. [inf] (DOS 0x167d2c) */
extern const float ship_turn_at_speed[];  /**< DOS 0x167d2c */
/** Global ship rotation curve. [inf] (DOS 0x167b3c) */
extern const int ship_rotation_curve[];  /**< DOS 0x167b3c */
/** Size and sign of a number, as the original's macros evaluate them. */
#define MOTION_ABS(x) ((x) > 0 ? (x) : -(x))
#define MOTION_FABS(x) (0.0f < (x) ? (x) : -(x))
#define MOTION_SIGN(x) ((x) > 0 ? 1 : ((x) < 0 ? -1 : 0))

/** Global ship throttle curve. [inf] (DOS 0x167c8c) */
extern const float ship_throttle_curve[];  /**< DOS 0x167c8c */
/** @brief Updates a ship's turn, position and renderer pose for the elapsed game time.
 *  @note DOS VA 0x8bc67, 1950 bytes. */
void texture_update_ship_motion(CombatShip *ship_address, char scaled_steering)
{
  float travel_distance;
  float throttle_turn_scale;
  float throttle_direction;
  int throttle_quantized;
  float turn_scale;
  int quantized;
  float turn_speed;
  float elapsed;
  Vec3f displacement;
  TurnRates *axis;
  ShipSteering *controls;
  ShipMotion *motion;
  float target_speed;
  float pitch_change;
  float roll_change;
  float yaw_change;

  yaw_change = 0.0f;
  roll_change = 0.0f;
  pitch_change = 0.0f;
  target_speed = 0.0f;
  motion = &ship_address->motion;
  controls = &motion->steering;
  axis = &controls->axis;
  elapsed = (MIN(SECONDS(2), g_game_clock - motion->last_update_tick)) / MOTION_TICK_DIVISOR;
  if (scaled_steering) {
    turn_speed = motion->speed;
    yaw_change = axis->yaw;
    pitch_change = axis->pitch;
    roll_change = axis->roll;
    turn_speed = MIN(turn_speed, ship_turn_speed_limit);
    quantized = turn_speed / ship_turn_speed_limit * SHIP_TURN_FULL_RANGE;
    turn_scale = ship_turn_at_speed[MOTION_ABS(quantized >> 1)];
    if (ship_address->radius < MOTION_TURN_TRIGGER) {
      turn_scale *= MOTION_TURN_SCALE;
      turn_scale = MIN(turn_scale, 1.0);
    }
    yaw_change *= turn_scale;
    pitch_change *= turn_scale;
    roll_change *= turn_scale;
  } else {
    if (controls->decay_mode) {
      switch (controls->decay_mode) {
      case THROTTLE_DECAY_SLOW:
        controls->throttle -= controls->throttle * elapsed;
        if (MOTION_FABS(controls->throttle) < MOTION_SLOW_DECAY_MIN) {
          controls->throttle = 0.0f;
          controls->decay_mode = 0;
        }
        break;
      case THROTTLE_DECAY_FAST:
        controls->throttle -= controls->throttle * elapsed;
        if (MOTION_FABS(controls->throttle) < MOTION_FAST_DECAY_MIN) {
          controls->throttle = 0.0f;
          controls->decay_mode = 0;
        }
        break;
      }
      pitch_change = 0.0f;
      yaw_change = 0.0f;
      roll_change = 0.0f;
    }
    quantized = (int)(axis->pitch / SHIP_ROTATION_INPUT_LIMIT * SHIP_ROTATION_CURVE_SCALE);
    pitch_change = MOTION_SIGN(quantized) * ship_rotation_curve[MOTION_ABS(quantized)];
    quantized = (int)(axis->yaw / SHIP_ROTATION_INPUT_LIMIT * SHIP_ROTATION_CURVE_SCALE);
    yaw_change = MOTION_SIGN(quantized) * ship_rotation_curve[MOTION_ABS(quantized)];
    quantized = (int)(axis->roll / SHIP_ROTATION_INPUT_LIMIT * SHIP_ROTATION_CURVE_SCALE);
    roll_change = MOTION_SIGN(quantized) * ship_rotation_curve[MOTION_ABS(quantized)];
    if (controls->throttle != 0.0f) {
      throttle_quantized = (int)(controls->throttle / SHIP_THROTTLE_INPUT_LIMIT * SHIP_THROTTLE_CURVE_SCALE);
      throttle_direction = MOTION_SIGN(throttle_quantized);
      target_speed = throttle_direction * ship_throttle_curve[MOTION_ABS(throttle_quantized)];
      if (MOTION_FABS(target_speed) > MOTION_FABS(motion->desired_speed))
        target_speed -= target_speed * elapsed;
      else
        target_speed += target_speed * elapsed;
      if (target_speed < MOTION_MIN_SPEED)
        target_speed = -500.0f;
      motion->desired_speed = target_speed;
      quantized = (int)(controls->throttle / SHIP_TURN_THROTTLE_LIMIT * SHIP_TURN_THROTTLE_SCALE);
      throttle_turn_scale = ship_turn_at_speed[MOTION_ABS(quantized)];
      yaw_change *= throttle_turn_scale;
      pitch_change *= throttle_turn_scale;
      roll_change *= throttle_turn_scale;
    }
  }

  motion->angle_deltas.yaw = yaw_change;
  motion->angle_deltas.pitch = pitch_change;
  motion->angle_deltas.roll = roll_change;
  flight_apply_rotation(motion);
  motion->angles.yaw &= ANGLE_MASK;
  motion->angles.pitch &= ANGLE_MASK;
  motion->angles.roll &= ANGLE_MASK;
  displacement.x = motion->position.x;
  displacement.y = motion->position.y;
  displacement.z = motion->position.z;
  if (flight_smooth_value(&motion->speed, motion->max_speed, motion->desired_speed))
    flight_update_engine_draw(ship_address);
  travel_distance = motion->speed * elapsed;
  vec_from_angles(&displacement, travel_distance, motion->angles.yaw, motion->angles.pitch);
  motion->position.x += displacement.x;
  motion->position.y += displacement.y;
  motion->position.z += displacement.z;
  vec_from_angles(&displacement, motion->speed, motion->angles.yaw, motion->angles.pitch);
  motion->velocity.x = displacement.x;
  motion->velocity.y = displacement.y;
  motion->velocity.z = displacement.z;
  vec_to_renderer(&ship_address->model->pos, &motion->position);
  object_set_angles(ship_address->model, motion->angles.yaw, motion->angles.pitch, motion->angles.roll);
  motion->last_update_tick = g_game_clock;
  memmove(&ship_address->trail[1], &ship_address->trail[0], TRAIL_STEPS * sizeof(ship_address->trail[0]));
  ship_address->trail[0].position.x = ship_address->motion.position.x;
  ship_address->trail[0].position.y = ship_address->motion.position.y;
  ship_address->trail[0].position.z = ship_address->motion.position.z;
  ship_address->trail[0].angles.yaw = ship_address->motion.angles.yaw;
  ship_address->trail[0].angles.pitch = ship_address->motion.angles.pitch;
  ship_address->trail[0].angles.roll = ship_address->motion.angles.roll;
}


/** @brief Syncs a ship's position and Euler angles into its 3D render object.
 *  @note [asm] DOS VA 0x8c405, 86 bytes. */
void texture_sync_ship_model(CombatShip *ship)
{
  ShipMotion *motion;

  motion = &ship->motion;
  vec_to_renderer(&ship->model->pos, &motion->position);
  object_set_angles(ship->model, motion->angles.yaw, motion->angles.pitch, motion->angles.roll);
}

/** @brief Moves a billboard by its velocity.
 *  @note DOS VA 0x8c45b, 86 bytes. */
void texture_move_billboard(ShipBillboard *board)

{
  board->position.x = board->velocity.x + board->position.x;
  board->position.y = board->velocity.y + board->position.y;
  board->position.z = board->velocity.z + board->position.z;
  vec_to_renderer(&board->object->pos,&board->position);
  return;
}

/** @brief Computes masked 14-bit yaw and pitch angles from one point to another.
 *  @note [asm] DOS VA 0x8c4b1, 170 bytes. */
void texture_angles_to_point(Angles *out_angles, Vec3f from, Vec3f to)
{
  float dx;
  float dy;

  dx = from.x - to.x;
  dy = from.y - to.y;
  out_angles->yaw = angle_atan2(dx, dy);
  dx = from.z - to.z;
  from.z = to.z = 0.0f;
  dy = vec_distance(&from, &to);
  out_angles->pitch = angle_atan2(dx, dy);
  out_angles->yaw &= ANGLE_MASK;
  out_angles->pitch &= ANGLE_MASK;
}

/** Turn (yaw, pitch, roll) that brings a ship towards a point, at most 128, 128 and 64 units a step; steps below 32 become 0.
 *  @note DOS VA 0x8c55b, 785 bytes. */
void texture_turn_towards(CombatShip *ship, Vec3f *target, TurnRates *turn)
{
  ShipMotion *body = &ship->motion;
  Vec3f ahead;
  Vec3f side;
  Vec3f ahead_local;
  Vec3f side_local;
  float matrix[12];
  int yaw;
  int pitch;

  ahead.x = target->x - body->position.x;
  ahead.y = body->position.z - target->z;
  ahead.z = target->y - body->position.y;
  side.x = ahead.z;
  side.y = 0;
  side.z = -ahead.x;
  euler_to_matrix_zxy(body->angles.yaw, body->angles.pitch, body->angles.roll, matrix);
  vec_mul_matrix(&ahead_local, &ahead, matrix);
  vec_mul_matrix(&side_local, &side, matrix);
  ahead.x = ahead_local.x;
  ahead.z = ahead_local.z;
  ahead.y = 0;
  yaw = angle_atan2(ahead_local.x, ahead_local.z);
  turn->yaw = yaw;
  if (turn->yaw > HALF_TURN_F) {
    turn->yaw += -FULL_TURN_F;
  }
  if (turn->yaw > MOST_TURN) {
    turn->yaw = MOST_TURN;
  }
  else if (turn->yaw < -MOST_TURN) {
    turn->yaw = -MOST_TURN;
  }
  pitch = angle_atan2(-ahead_local.y, vec_length(&ahead));
  turn->pitch = pitch;
  if (turn->pitch > HALF_TURN_F) {
    turn->pitch += -FULL_TURN_F;
  }
  if (turn->pitch > MOST_TURN) {
    turn->pitch = MOST_TURN;
  }
  else if (turn->pitch < -MOST_TURN) {
    turn->pitch = -MOST_TURN;
  }
  euler_to_matrix_zxy(yaw, pitch, 0, matrix);
  vec_mul_matrix(&side, &side_local, matrix);
  turn->roll = angle_atan2(side.y, side.x);
  if (turn->roll > HALF_TURN_F) {
    turn->roll += -FULL_TURN_F;
  }
  if (turn->roll > MOST_ROLL) {
    turn->roll = MOST_ROLL;
  }
  else if (turn->roll < -MOST_ROLL) {
    turn->roll = -MOST_ROLL;
  }
  if (TACTICAL_ABS(turn->yaw) < STEERING_SLACK) {
    turn->yaw = 0;
  }
  if (TACTICAL_ABS(turn->pitch) < STEERING_SLACK) {
    turn->pitch = 0;
  }
  if (TACTICAL_ABS(turn->roll) < STEERING_SLACK) {
    turn->roll = 0;
  }
}

/** @brief Updates the player's steering and throttle from the current flight commands.
 *  @note Looks out of place in this file, but its address is among this module's functions, so the original compiled it here. [asm] */
void space_flight_keys(FlightControlState *controls)
{
  int binding_slot;
  unsigned command;
  unsigned yaw_active;
  unsigned pitch_active;
  unsigned roll_active;
  TurnRates *axes;
  unsigned manual_input;
  float throttle_fraction;
  float pitch_fraction;
  float yaw_fraction;
  float roll_fraction;
  KeyState *key_event;

  // This declaration order preserves the original Watcom stack slots.
  yaw_active = false;
  pitch_active = false;
  roll_active = false;
  manual_input = false;
  key_event = 0;
  axes = &controls->axes;
  key_event = key_read_struct();
  command = (unsigned)key_to_command_code(key_event);
  if (command != 0 && (command != controls->previous_command || controls->last_command_tick == 0)) {
    throttle_fraction = 0.01;
  }
  else {
    throttle_fraction = (float)(int)(g_game_clock - controls->last_command_tick) / SECONDS(3.0f);
  }
  controls->last_command_tick = g_game_clock;
  throttle_fraction = MAX(throttle_fraction, 0.01);
  throttle_fraction = MIN(throttle_fraction, 1.0);
  if (controls->last_pitch_tick != 0) {
    pitch_fraction = (float)(int)(g_game_clock - controls->last_pitch_tick) / SECONDS(3.0f);
  }
  else {
    pitch_fraction = 0.01;
  }
  if (controls->last_yaw_tick != 0) {
    yaw_fraction = (float)(int)(g_game_clock - controls->last_yaw_tick) / SECONDS(3.0f);
  }
  else {
    yaw_fraction = 0.01;
  }
  if (controls->last_roll_tick != 0) {
    roll_fraction = (int)(g_game_clock - controls->last_roll_tick) / SECONDS(3.0f);
  }
  else {
    roll_fraction = 0.01;
  }
  pitch_fraction = MAX(pitch_fraction, 0.01);
  pitch_fraction = MIN(pitch_fraction, 1.0);
  yaw_fraction = MAX(yaw_fraction, 0.01);
  yaw_fraction = MIN(yaw_fraction, 1.0);
  roll_fraction = MAX(roll_fraction, 0.01);
  roll_fraction = MIN(roll_fraction, 1.0);
  do {
    if (!command)
      break;
    binding_slot = key_to_binding_slot(command);
    if (binding_slot != -1) {
      switch (binding_slot) {
      case FLIGHT_ROLL_LEFT:
        axes->roll -= roll_fraction * 100.0;
        roll_active = true;
        break;
      case FLIGHT_ROLL_RIGHT:
        axes->roll += roll_fraction * 100.0;
        roll_active = true;
        break;
      case FLIGHT_PITCH_DOWN:
        axes->pitch -= pitch_fraction * 100.0;
        pitch_active = true;
        break;
      case FLIGHT_PITCH_UP:
        axes->pitch += pitch_fraction * 100.0;
        pitch_active = true;
        break;
      case FLIGHT_YAW_RIGHT:
        axes->yaw += yaw_fraction * 100.0;
        yaw_active = true;
        break;
      case FLIGHT_YAW_LEFT:
        axes->yaw -= yaw_fraction * 100.0;
        yaw_active = true;
        break;
      case FLIGHT_FASTER:
        controls->throttle += throttle_fraction * 100.0;
        controls->brake_requested = 0;
        manual_input = true;
        break;
      case FLIGHT_SLOWER:
        controls->throttle -= throttle_fraction * 100.0;
        controls->brake_requested = 0;
        manual_input = true;
        break;
      case FLIGHT_STOP:
        sound_cue_play(CUE_FULL_STOP,0);
        manual_input = true;
        controls->brake_requested = 1;
        yaw_active = false;
        pitch_active = false;
        roll_active = false;
        axes->pitch = 0.0f;
        axes->yaw = 0.0;
        axes->roll = 0.0f;
        break;
      case FLIGHT_PHASERS:
        if (g_flight_phaser_key_deadline < g_game_clock) {
          weapons_fire_phasers(g_combat_state->player);
          g_flight_phaser_key_deadline = g_game_clock + SECONDS(1);
        }
        else {
          if (SECONDS(15) < CLOCK_DISTANCE(g_flight_phaser_key_deadline)) {
            g_flight_phaser_key_deadline = g_game_clock;
          }
        }
        break;
      case FLIGHT_TORPEDO:
        if (g_flight_torpedo_key_deadline < g_game_clock) {
          weapons_fire_torpedo(g_combat_state->player,0,0);
          g_flight_torpedo_key_deadline = g_game_clock + SECONDS(1);
        }
        else {
          if (SECONDS(15) < CLOCK_DISTANCE(g_flight_torpedo_key_deadline)) {
            g_flight_torpedo_key_deadline = g_game_clock;
          }
        }
        break;
      case FLIGHT_GRID_ZOOM_IN:
        if (g_flight_zoom_in_key_deadline < g_game_clock) {
          texture_grid_zoom_in();
          g_flight_zoom_in_key_deadline = g_game_clock + SECONDS(1);
        }
        else {
          if (SECONDS(15) < CLOCK_DISTANCE(g_flight_zoom_in_key_deadline)) {
            g_flight_zoom_in_key_deadline = g_game_clock;
          }
        }
        break;
      case FLIGHT_GRID_ZOOM_OUT:
        if (g_flight_zoom_in_key_deadline < g_game_clock) {
          texture_grid_zoom_out();
          g_flight_zoom_out_key_deadline = g_game_clock + SECONDS(1);
        }
        else {
          if (SECONDS(15) < CLOCK_DISTANCE(g_flight_zoom_out_key_deadline)) {
            g_flight_zoom_out_key_deadline = g_game_clock;
          }
        }
        break;
      case FLIGHT_FULL_VIEW:
        if (g_flight_full_view_key_deadline < g_game_clock) {
          anim_toggle_full_view(0);
          g_flight_full_view_key_deadline = g_game_clock + SECONDS(1);
        }
        else {
          if (SECONDS(15) < CLOCK_DISTANCE(g_flight_full_view_key_deadline)) {
            g_flight_full_view_key_deadline = g_game_clock;
          }
        }
        break;
      case FLIGHT_NEXT_CAMERA:
        camera_auto_cycle();
        break;
      case FLIGHT_NEXT_TARGET:
        if (key_event->character & 3) {
          geoload_cycle_target(-1);
        }
        else {
          geoload_cycle_target(1);
        }
        break;
      }
    }
    else {
      switch (command) {
      case KEY_ESC:
        exit_esc_menu();
        break;
      case KEY_1:
        camera_cut_to(g_combat_state->player, CAMERA_OVER_SHOULDER);
        break;
      case KEY_2:
        camera_cut_to(g_combat_state->player, CAMERA_FRONT);
        break;
      case KEY_3:
        if (g_combat_state->target != 0)
          camera_cut_to(g_combat_state->target, CAMERA_OVER_SHOULDER);
        break;
      case KEY_4:
        camera_cut_to(g_combat_state->player, CAMERA_REAR_CHASE);
        break;
      case KEY_5:
        camera_cut_to(g_combat_state->player, CAMERA_BEHIND_TURRET);
        break;
      case KEY_6:
        camera_cut_to(g_combat_state->player, CAMERA_ALL_SHIPS);
        break;
      case KEY_7:
        camera_cut_to(g_combat_state->player, CAMERA_TURRET);
        break;
      case KEY_8:
        camera_cut_to(g_combat_state->player, CAMERA_ROLL_ORBIT);
        break;
      case KEY_9:
        camera_step_orbit((int)(g_frame_seconds * ORBIT_SPEED));
        camera_cut_to(g_combat_state->player, CAMERA_USER_ORBIT);
        break;
      case KEY_0:
        camera_step_orbit(-(int)(g_frame_seconds * ORBIT_SPEED));
        camera_cut_to(g_combat_state->player, CAMERA_USER_ORBIT);
        break;
      case KEY_F1:
        f1_help_screen();
        break;
      case KEY_NONE:
        break;
      default:
        break;
      }
    }
    if (g_flight_cheat_menu_active != 0) {
      if (g_flight_cheat_menu_deadline == 0) {
        g_flight_cheat_menu_deadline = g_game_clock + SECONDS(15);
        g_flight_cheat_key_deadline = g_game_clock + SECOND_PART(4);
      }
      else {
        if (SECONDS(15) < CLOCK_DISTANCE(g_flight_cheat_menu_deadline)) {
          g_flight_cheat_menu_deadline = g_game_clock;
        }
      }
      screen_save_text_state();
      screen_select_font(FONT_SMALL);
      screen_set_text_colors(COLOR_BLUE_5,0);
      cpputils_fill_rect(CHEAT_LINE,0);
      screen_draw_string(10,0x113,"<C>loak <T>orps <D>estroy <F>ix <W>arp <S>peed");
      g_flight_cheat_menu_drawn = '\x01';
      screen_mark_dirty(CHEAT_LINE);
      if ((g_flight_cheat_menu_deadline > g_game_clock) && (g_flight_cheat_key_deadline < g_game_clock)) {
        switch (command) {
        case KEY_D:
          mono_print("Destroy");
          if (g_combat_state->target != 0) {
            fx_ship_destroyed(g_combat_state->target);
            camera_cut_to(g_combat_state->target,CAMERA_OVER_SHOULDER);
          }
          g_flight_cheat_menu_active = 0;
          break;
        case KEY_F:
          mono_print("Fix\n");
          if (g_player_systems != 0) {
            int control_index;

            for (control_index = 0; control_index < (int)g_player_systems->unit_count; control_index++) {
              EngineeringUnit *control = &g_player_systems->units[control_index];
              control->power = control->max_power;
              control->damage = 0;
            }
          }
          g_flight_cheat_menu_active = 0;
          break;
        case KEY_C:
          mono_print("Cloak");
          if (g_combat_state->player != 0) {
            g_combat_state->player->flags |= SHIP_HAS_CLOAK;
            camera_cut_to(g_combat_state->player,CAMERA_FRONT);
            if (g_combat_state->player->cloak_level == 0) {
              fx_cloak_begin(g_combat_state->player);
            }
            else {
              fx_decloak_begin(g_combat_state->player);
            }
          }
          g_flight_cheat_menu_active = 0;
          break;
        case KEY_W:
          mono_print("Warp");
          flight_warp_out(g_combat_state->player);
          g_flight_cheat_menu_deadline = 0;
          g_flight_cheat_key_deadline = 0;
          break;
        case KEY_S:
          mono_print("Speed");
          if (g_combat_state->player != 0) {
            g_combat_state->player->motion.default_speed = 1800.0f;
            g_combat_state->player->motion.max_speed = 999.0f;
            g_combat_state->player->motion.desired_speed = 999.0f;
          }
          g_flight_cheat_menu_active = 0;
          break;
        case KEY_T:
          mono_print("Torps");
          if (g_combat_state->player != 0) {
            g_combat_state->player->systems->power.torpedoes = CHEAT_TORPEDOES;
          }
          g_flight_cheat_menu_active = 0;
          break;
        default:
          mono_print("blood key %d\n", command);
          break;
        }
      }
      if ((g_flight_cheat_menu_active == 0) || (g_flight_cheat_menu_deadline < g_game_clock)) {
        g_flight_cheat_menu_active = 0;
        g_flight_cheat_menu_deadline = 0;
        g_flight_cheat_key_deadline = 0;
        cpputils_fill_rect(CHEAT_LINE,0);
        screen_mark_dirty(CHEAT_LINE);
        g_flight_cheat_menu_drawn = 0;
      }
      screen_restore_text_state();
    }
    else {
      g_flight_cheat_menu_deadline = 0;
      if (!!g_flight_cheat_menu_drawn) {
        cpputils_fill_rect(CHEAT_LINE,0);
        screen_mark_dirty(CHEAT_LINE);
        g_flight_cheat_menu_drawn = 0;
      }
    }
    command = (unsigned)key_to_command_code(key_event);
  } while (command != 0);
  if (!pitch_active) {
    if (g_flight_pitch_release_time == 0) {
      g_flight_pitch_release_time = g_game_clock;
    }
    throttle_fraction = (g_game_clock - g_flight_pitch_release_time) / SECONDS(2.0f);
    if (throttle_fraction >= 1.0) {
      axes->pitch = 0.0f;
      g_flight_pitch_release_time = 0;
    }
    else {
      axes->pitch -= axes->pitch * throttle_fraction;
    }
    controls->last_pitch_tick = 0;
  }
  else {
    g_flight_pitch_release_time = 0;
    manual_input = true;
    controls->last_pitch_tick = g_game_clock;
  }
  if (!yaw_active) {
    if (g_flight_yaw_release_time == 0) {
      g_flight_yaw_release_time = g_game_clock;
    }
    throttle_fraction = (g_game_clock - g_flight_yaw_release_time) / SECONDS(2.0f);
    if (throttle_fraction >= 1.0) {
      axes->yaw = 0.0;
      g_flight_yaw_release_time = 0;
    }
    else {
      axes->yaw -= axes->yaw * throttle_fraction;
    }
    controls->last_yaw_tick = 0;
  }
  else {
    g_flight_yaw_release_time = 0;
    manual_input = true;
    controls->last_yaw_tick = g_game_clock;
  }
  if (!roll_active) {
    if (g_flight_roll_release_time == 0) {
      g_flight_roll_release_time = g_game_clock;
    }
    throttle_fraction = (g_game_clock - g_flight_roll_release_time) / SECONDS(2.0f);
    if (throttle_fraction >= 1.0) {
      axes->roll = 0.0f;
      g_flight_roll_release_time = 0;
    }
    else {
      axes->roll -= axes->roll * throttle_fraction;
    }
    controls->last_roll_tick = 0;
  }
  else {
    g_flight_roll_release_time = 0;
    manual_input = true;
    controls->last_roll_tick = g_game_clock;
  }
  if (manual_input && ((signed char)g_combat_state->player->autopilot != (signed char)'\0')) {
    PanelToggle *engage_panel = g_space_env->toggles;

    exit_engage_command(0);
    if (g_space_env->delegate_on != (signed char)'\0') {
      mech_toggle_tactical_delegate(0);
    }
    if ((g_space_page == SPACE_PAGE_OVERVIEW) && (g_ui_mode == SCREEN_TACTICAL)) {
      mech_space_toggle_button(engage_panel);
    }
    else {
      engage_panel->light = g_space_env->art[ART_OFF];
      engage_panel->pressed_light = g_space_env->art[ART_ON];
    }
    if ((signed char)g_combat_state->player->autopilot == (signed char)'\0') {
      sound_cue_play(CUE_MANUAL_CONTROL,0);
    }
  }
  axes->pitch = MAX(axes->pitch, -100.0);
  axes->pitch = MIN(axes->pitch, 100.0);
  axes->yaw = MAX(axes->yaw, -100.0);
  axes->yaw = MIN(axes->yaw, 100.0);
  axes->roll = MAX(axes->roll, -100.0);
  axes->roll = MIN(axes->roll, 100.0);
  controls->throttle = MAX(controls->throttle, -100.0);
  controls->throttle = MIN(controls->throttle, 100.0);
  controls->previous_command = command;
  return;
}

/** @brief Centres the steering and the throttle. [inf]
 *  @note DOS VA 0x8db70, 79 bytes. */
void texture_center_flight_controls(FlightControlState *controls)

{
  controls->axes.pitch = 0;
  controls->axes.yaw = 0;
  controls->axes.roll = 0;
  controls->throttle = 0;
  controls->last_command_tick = g_game_clock;
  controls->unused_zero = 0;
  return;
}

/* ---- the globals that this module owns ---- */
int g_tex_power_percent = 100;
byte g_grid_static_on = 1;
byte g_grid_ships_flash_on = 1;
TacticalGridView g_grid_view = {40000, 8, 208.34f, 208.34f, 526.32f, 833.32f, 1.0f, 2};
int g_tex_ship_table[13] = {200, 152, 174, 165, 211, 205, 137, 179, 176, 165, 152, 152, 2731};
const int ship_rotation_curve[84] = {1, 2, 3, 4, 6, 7, 8, 9, 11, 13, 15, 17, 19, 21, 23, 25, 27, 29, 31, 33, 36, 39, 42, 45, 48, 51, 54,
    57, 60, 63, 66, 69, 72, 75, 78, 81, 84, 87, 90, 93, 96, 99, 102, 105, 108, 111, 114, 117, 120, 123, 126, 129, 132, 135, 138, 141,
    144, 147, 150, 153, 156, 159, 162, 165, 168, 171, 174, 177, 180, 183, 186, 189, 192, 195, 198, 201, 204, 207, 210, 213, 216, 219,
    223, 228};
/* Full throttle is step 39: the original has no number for it and reads ship_turn_speed_limit, which lies behind the table. */
#if defined(FIX_1995_BUGS)
#define FULL_THROTTLE_SPEED , 1024.6521f
#else
#define FULL_THROTTLE_SPEED
#endif
const float ship_throttle_curve[] = {31.56f, 66.9251f, 133.2809f, 198.5173f, 262.1213f, 323.6321f, 382.6532f, 438.8601f, 492.0041f,
    541.9121f, 588.4831f, 631.6823f, 671.5333f, 708.1085f, 741.5207f, 771.9132f, 799.4516f, 824.3161f, 846.6951f, 866.7794f, 884.7579f,
    900.8145f, 915.1252f, 927.8564f, 939.164f, 949.1927f, 958.0757f, 965.9349f, 972.8813f, 979.0155f, 984.4282f, 989.2009f, 993.4068f,
    997.1111f, 1000.3722f, 1003.2418f, 1005.766f, 1007.9857f, 1009.9371f FULL_THROTTLE_SPEED};
float ship_turn_speed_limit = 1024.6521f;
const float ship_turn_at_speed[30] = {1.0f, 0.9688f, 0.9388f, 0.9172f, 0.9037f, 0.8883f, 0.8705f, 0.8501f, 0.8269f, 0.8003f, 0.7703f,
    0.7364f, 0.6983f, 0.6558f, 0.6087f, 0.5569f, 0.5004f, 0.4392f, 0.3737f, 0.3042f, 0.2814f, 0.2658f, 0.2284f, 0.209f, 256.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 256.0f};
int g_grid_static_deadline;
int g_grid_ships_flash_deadline;
int g_grid_dots[100];
Vec3f g_grid_previous_position;
Vec3f g_grid_camera_delta;
TacticalGridLine g_tactical_grid[36];
float g_grid_offset_x;
float g_grid_offset_y;
float g_grid_offset_depth;
int g_grid_pixel_x;
int g_grid_pixel_y;
int g_grid_pixel_depth;
int g_flight_phaser_key_deadline;
int g_flight_torpedo_key_deadline;
int g_flight_zoom_in_key_deadline;
int g_flight_zoom_out_key_deadline;
int g_flight_full_view_key_deadline;
byte g_flight_cheat_menu_drawn;
int g_flight_yaw_release_time;
int g_flight_pitch_release_time;
int g_flight_roll_release_time;
int g_flight_cheat_key_deadline;
