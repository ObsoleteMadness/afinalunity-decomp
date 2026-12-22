/** @file menu.cpp */

#define NOPROTO_menu_scale_model
#define NOPROTO_menu_rebuild_list
#define NOPROTO_menu_draw_target_arrow
#define NOPROTO_menu_draw_list
#define NOPROTO_exit_engage_command
#define NOPROTO_exit_reset

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"

/** Framebuffer width in pixels (used for the clip span in result_general/result_ship). [asm] (DOS 0x105340) */
extern undefined4 g_screen_width;  /**< DOS 0x105340 */

/** Framebuffer height in pixels. [asm] (DOS 0x105344) */
extern undefined4 g_screen_height;  /**< DOS 0x105344 */

/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] (DOS 0x1896a4) */
extern undefined4 g_space_env;  /**< DOS 0x1896a4 */

/** Flag set to 1 in flight_combined_reactor_output. [inf] (DOS 0x210e04) */
extern undefined1 g_space_redraw;  /**< DOS 0x210e04 */

/** Movie playback mode byte (0 = normal; other values select teaser/silent variants). [inf] (DOS 0x18955b) */
extern undefined1 g_movies_enabled;  /**< DOS 0x18955b */

/** Space effect mode passed to fx_set_alert_level; 4 = none. [inf] (DOS 0x210d5c) */
extern undefined4 g_alert_level;  /**< DOS 0x210d5c */

/** Set to 3 during space initialisation. [inf] (DOS 0x210e18) */
extern undefined4 g_space_init_mode;  /**< DOS 0x210e18 */

/** Double threshold compared in menu_update_pickup. [inf] (DOS 0xfd1a7) */
extern undefined1 g_menu_threshold;  /**< DOS 0xfd1a7 */

/** Float offset added to the parent's +0x12c value in menu_update_pickup. [inf] (DOS 0xfd1af) */
extern undefined1 g_menu_offset;  /**< DOS 0xfd1af */

/** Flag required (with Combat +4 set) before the space menu is drawn. [inf] (DOS 0x167f91) */
extern undefined1 g_space_menu_enabled;  /**< DOS 0x167f91 */

/** Width of a menu icon; centred as (w >> 1) - 6. [inf] (DOS 0x16839c) */
extern undefined4 g_view_width;  /**< DOS 0x16839c */

/** Height of a menu icon. [inf] (DOS 0x1683a0) */
extern undefined4 g_view_height;  /**< DOS 0x1683a0 */

/** Left of the menu layout rectangle. [inf] (DOS 0x16838c) */
extern undefined4 g_view_left;  /**< DOS 0x16838c */

/** Right of the menu layout rectangle. [inf] (DOS 0x168394) */
extern undefined4 g_view_right;  /**< DOS 0x168394 */

/** Top of the menu layout rectangle. [inf] (DOS 0x168390) */
extern undefined4 g_view_top;  /**< DOS 0x168390 */

/** Bottom of the menu layout rectangle. [inf] (DOS 0x168398) */
extern undefined4 g_view_bottom;  /**< DOS 0x168398 */

/** Head of the linked list of current menu items. [inf] (DOS 0x2113cc) */
extern undefined4 g_menu_items;  /**< DOS 0x2113cc */

/** Menu entry list (lists_nth by scroll + index). [inf] (DOS 0x2113d0) */
extern undefined4 g_menu_list;  /**< DOS 0x2113d0 */

/** Scroll offset into g_menu_list. [inf] (DOS 0x2113d4) */
extern undefined4 g_menu_scroll;  /**< DOS 0x2113d4 */

/** Non-zero while an 'engage' command is pending. [inf] (DOS 0x2113c4) */
extern undefined4 g_menu_engage_pending;  /**< DOS 0x2113c4 */

/** Byte flag set when the menu needs redrawing. [inf] (DOS 0x210d95) */
extern undefined1 g_tactic_unlocked;  /**< DOS 0x210d95 */

/** Selected menu item, 0xffffffff = none. [inf] (DOS 0x1680f0) */
extern undefined4 g_menu_selected;  /**< DOS 0x1680f0 */
void menu_scale_model(int object,float scale);
void menu_rebuild_list(void);

int angle_atan2(float a, float b);
float vec_distance(float *a, float *b);
float vec_length(float *vec);
int euler_to_matrix_zxy(...);
int vec_mul_matrix(...);
int crt_sleep(...);
void menu_draw_target_arrow(void);
void menu_draw_list(void);

/** @brief Advances a rotating space object and triggers the docking/pickup movie when the player ship nears it.
 *  @note [asm] DOS VA 0x9677d, 463 bytes. */
void menu_update_pickup(int obj)
{
  undefined1 movie_name[16];

  if (*(int *)(obj + 0x7cc) <= (int)g_game_clock) {
    *(int *)(obj + 0x7cc) = g_game_clock + 0x12;
    *(int *)(obj + 0x150) += 0x10;
    if (vec_distance((float *)(obj + 300), (float *)(*(int *)&g_combat_state->player + 300)) < *(double *)&g_menu_threshold) {
      int player = *(int *)&g_combat_state->player;
      if (*(int *)(player + 0x24) == 0) {
        sounds_fade(2, 2);
        movie_filename_by_id(0x13, movie_name);
        movie_play(movie_name);
        if (!g_movies_enabled) {
          crt_sleep(3);
        }
        ai_restore_combat_screen();
        cpputils_show_palette();
        screen_mark_dirty(0, 0, g_screen_width - 1, g_screen_height - 1);
        g_space_redraw = 1;
        damage_modify_system(0, 0x100e, 1);
        *(float *)(player + 300) = *(float *)(obj + 300) + (*(float *)&g_menu_offset);
        *(float *)(player + 0x130) = *(float *)(obj + 0x130);
        *(float *)(player + 0x134) = *(float *)(obj + 0x134);
        *(undefined1 *)(player + 0x1c4) = 0;
        *(undefined4 *)(player + 0x144) = 0;
        *(undefined4 *)(player + 0x148) = 0;
        *(undefined4 *)(player + 0x14c) = 0;
        *(undefined4 *)(player + 0x150) = 0;
        *(undefined4 *)(player + 0x154) = 0;
        *(undefined4 *)(player + 0x158) = 0;
        *(undefined4 *)(player + 0x16c) = 0;
        memset((void *)(player + 0x1c8), 0, 0x2d0);
        camera_cut_to(*(undefined4 *)&g_combat_state->player, 0);
      }
    }
  }
}

/** @brief Draws the directional off-screen target indicator arrow around the tactical HUD border.
 *  @note [asm] DOS VA 0x9694c, 807 bytes. */
void menu_draw_target_arrow(void)
{
  undefined1 rot_mat[48];
  float rotated[3];
  float diff[3];
  float *target_pos;
  float *player_pos;
  int yaw;
  int pitch;
  undefined4 yaw_neg;
  undefined4 pitch_neg;
  int sprite_id;
  int draw_x;
  int draw_y;
  int half_w;
  int half_h;
  int side_flag;

  yaw_neg = 0;
  pitch_neg = 0;
  if (*(int *)&g_combat_state->target != 0) {
    if (g_space_menu_enabled) {
      player_pos = (float *)(*(int *)&g_combat_state->player + 300);
      target_pos = (float *)(*(int *)&g_combat_state->target + 300);
      diff[0] = target_pos[0] - player_pos[0];
      diff[1] = player_pos[2] - target_pos[2];
      diff[2] = target_pos[1] - player_pos[1];
      euler_to_matrix_zxy(*(undefined4 *)((char *)player_pos + 0x24), *(undefined4 *)((char *)player_pos + 0x28), *(undefined4 *)((char *)player_pos + 0x2c), rot_mat);
      vec_mul_matrix(rotated, diff, rot_mat);
      diff[0] = rotated[0];
      diff[2] = rotated[2];
      diff[1] = 0.0f;
      yaw = angle_atan2(rotated[0], rotated[2]);
      if (yaw > 0x2000) {
        yaw -= 0x4000;
      }
      if (yaw < 0) {
        yaw_neg = 1;
      }
      pitch = angle_atan2(-rotated[1], vec_length(diff));
      if (pitch > 0x2000) {
        pitch -= 0x4000;
      }
      pitch = -pitch;
      if (pitch < 0) {
        pitch_neg = 1;
      }
      half_w = ((int)g_view_width >> 1) - 6;
      half_h = ((int)g_view_height >> 1) - 6;
      side_flag = 0;
      if (yaw > 0xa80 || yaw < -0xa80) {
        side_flag = 1;
      }
      if (pitch != 0 && yaw != 0) {
        if (side_flag == 0) {
          if (pitch > 0) {
            sprite_id = 0x87;
            draw_y = half_h;
          } else {
            sprite_id = 0x82;
            draw_y = -half_h;
          }
          draw_x = (half_h * yaw) / ((pitch > 0) ? pitch : -pitch);
        } else {
          if (yaw > 0) {
            sprite_id = 0x85;
            draw_x = half_w;
          } else {
            sprite_id = 0x84;
            draw_x = -half_w;
          }
          draw_y = (half_w * pitch) / ((yaw > 0) ? yaw : -yaw);
        }
        draw_x = (draw_x < half_w) ? draw_x : half_w;
        draw_x = (draw_x > -half_w) ? draw_x : -half_w;
        draw_y = (draw_y < half_h) ? draw_y : half_h;
        draw_y = (draw_y > -half_h) ? draw_y : -half_h;
        draw_x += (int)(g_view_left + g_view_right) >> 1;
        draw_y += (int)(g_view_top + g_view_bottom) >> 1;
        screen_draw_image_clipped(draw_x, draw_y, *(undefined4 *)(*(int *)(g_space_env + 0xc) + sprite_id * 4));
      }
    }
  }
}

/** @brief Scales all vertices of an object's model.
 *  @note Mac TrekGame.ppc: 0x14646c.
 *  @note DOS VA 0x96c73, 150 bytes. */
void menu_scale_model(int object,float scale)

{
  int model;
  int *part;
  float *vertex;
  int vertex_index;
  int part_index;
  
  model = *(int *)(*(int *)(object + 0x18) + 8);
  for (part_index = 0; part_index < *(int *)(model + 4); part_index++) {
    part = (int *)(*(int *)(model + 8) + part_index * 0x2c);
    for (vertex_index = 0; vertex_index < *part; vertex_index++) {
      vertex = (float *)(part[3] + vertex_index * 0xc);
      *vertex = *vertex * scale;
      vertex[1] = vertex[1] * scale;
      vertex[2] = vertex[2] * scale;
    }
  }
  return;
}

/** @brief Finds a menu heading record in g_menu_items matching the given data pointer.
 *  @note [asm] DOS VA 0x96d18, 101 bytes. */
int menu_find_heading(int data_ptr)
{
  int item;
  int *node;

  if (g_menu_items == 0) {
    return 0;
  }
  for (node = (int *)(g_menu_items); node != (int *)0; node = (int *)node[2]) {
    item = *node;
    if (*(int *)(item + 8) == data_ptr) {
      return item;
    }
  }
  return 0;
}

/** @brief Finds a menu heading record in g_menu_items whose descriptor ID (+4) matches target_id.
 *  @note [asm] Mac TrekGame.ppc: 0x196ee0; DOS VA 0x96d7d, 104 bytes. */
int menu_find_heading_by_id(int target_id)
{
  int item;
  int *node;

  if (g_menu_items == 0) {
    return 0;
  }
  for (node = (int *)(g_menu_items); node != (int *)0; node = (int *)node[2]) {
    item = *node;
    if (*(int *)(*(int *)(item + 8) + 4) == target_id) {
      return item;
    }
  }
  return 0;
}

/** @brief Searches all menu heading sub-lists for a button record matching data_ptr.
 *  @note [asm] DOS VA 0x96de5, 137 bytes. */
int menu_find_button(int data_ptr)
{
  int btn;
  int heading;
  int *outer;
  int *inner;

  if (g_menu_items == 0) {
    return 0;
  }
  for (outer = (int *)(g_menu_items); outer != (int *)0; outer = (int *)outer[2]) {
    heading = *outer;
    for (inner = *(int **)(heading + 0xc); inner != (int *)0; inner = (int *)inner[2]) {
      btn = *inner;
      if (*(int *)(btn + 8) == data_ptr) {
        return btn;
      }
    }
  }
  return 0;
}

/** @brief Opens a menu heading and rebuilds the visible list.
 *  @note DOS VA 0x96e6e, 57 bytes. */
void menu_heading_open(int button)

{
  int heading;
  
  heading = menu_find_heading(*(undefined4 *)(button + 8));
  if (heading != 0) {
    *(undefined4 *)(heading + 4) = 1;
    menu_rebuild_list();
  }
  return;
}

/** @brief Closes a menu heading and rebuilds the visible list.
 *  @note DOS VA 0x96ea7, 67 bytes. */
void menu_heading_close(int button)

{
  int heading;
  
  heading = menu_find_heading(*(undefined4 *)(button + 8));
  if (heading != 0) {
    *(undefined4 *)(heading + 4) = 0;
    g_menu_scroll = 0;
    menu_rebuild_list();
  }
  return;
}

/** A heading of the pop-up menu, or one of its buttons (0x10 bytes). */
struct MenuHeading {
  int kind;                        /**< +0x00 1 button, 2 heading */
  int open;                        /**< +0x04 its buttons are shown */
  int item;                        /**< +0x08 what it stands for: the operands of the tactics action that added it */
  Menu *buttons;                   /**< +0x0c list of its buttons */
};
#define g_open_heading (*(MenuHeading **)&g_combat_menu)

/** @brief Appends a new button item to the currently active menu heading.
 *  @note [asm] DOS VA 0x96eea, 163 bytes. */
void menu_add_button(undefined4 data_ptr)
{
  undefined4 *btn;

  if (g_combat_menu == (Menu *)0) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "No current menu heading. Cannot add button yet.\n", "..\\space\\menu.cpp", 0x12d);
  } else {
    btn = (undefined4 *)(mem_alloc(0x10, "Button", "..\\space\\menu.cpp", 0x131));
    *btn = 1;
    btn[2] = data_ptr;
    btn[1] = 0;
    btn[3] = 0;
    g_open_heading->buttons = (Menu *)lists_append(g_open_heading->buttons, btn);
    menu_rebuild_list();
  }
}

/** @brief Removes and frees a button matching data_ptr from its parent menu heading.
 *  @note [asm] DOS VA 0x96f8d, 205 bytes. */
void menu_remove_button(int data_ptr)
{
  int heading;
  MenuHeading *item;
  MenuHeading *found;
  int *outer;
  int inner;

  found = (MenuHeading *)0;
  if (g_menu_items != 0) {
    for (outer = (int *)(g_menu_items); outer != (int *)0 && found == (MenuHeading *)0; outer = (int *)outer[2]) {
      heading = *outer;
      for (inner = *(int *)(heading + 0xc); inner != 0 && found == (MenuHeading *)0; inner = *(int *)(inner + 8)) {
        item = (MenuHeading *)*outer;
        if (item->item == data_ptr) {
          found = item;
          break;
        }
      }
    }
    if (found != (MenuHeading *)0) {
      *(int **)(heading + 0xc) = lists_remove(*(Menu **)(heading + 0xc), found);
      mem_free(found, "..\\space\\menu.cpp", 0x165);
    }
    menu_rebuild_list();
  }
}

/** @brief Creates and appends a new menu heading item and sets it as the current heading.
 *  @note [asm] DOS VA 0x9705a, 123 bytes. */
void menu_add_heading(undefined4 data_ptr)
{
  MenuHeading *heading;

  heading = (MenuHeading *)(mem_alloc(0x10, "Menu", "..\\space\\menu.cpp", 0x17a));
  heading->item = data_ptr;
  heading->open = 0;
  heading->buttons = (Menu *)0;
  heading->kind = 2;
  g_menu_items = (undefined4)((Menu *)lists_append(g_menu_items, heading));
  g_open_heading = heading;
  menu_rebuild_list();
}

/** @brief Removes a menu heading matching target_id, frees its buttons, and updates the active heading.
 *  @note [asm] DOS VA 0x970d5, 213 bytes. */
void menu_remove_heading(int target_id)
{
  MenuHeading *candidate;
  MenuHeading *found;
  Menu *node;

  if (g_menu_items != 0) {
    for (node = (Menu *)(g_menu_items); node != (Menu *)0; node = node->next) {
      candidate = *(MenuHeading **)node;
      if (target_id == *(int *)(candidate->item + 4)) {
        found = candidate;
        break;
      }
    }
    if (found != (MenuHeading *)0) {
      g_menu_items = (undefined4)((Menu *)lists_remove(g_menu_items, found));
      lists_free(found->buttons, mem_free);
      mem_free(found, "..\\space\\menu.cpp", 0x1ab);
    }
    if (g_open_heading == found) {
      for (node = (Menu *)(g_menu_items); node != (Menu *)0; node = node->next) {
        g_combat_menu = *(Menu **)node;
      }
    }
    menu_rebuild_list();
  }
}

/** @brief Rebuilds the list of visible menu rows from the headings and the open ones' buttons.
 *  @note Mac TrekGame.ppc: 0x149648.
 *  @note DOS VA 0x971aa, 182 bytes. */
void menu_rebuild_list(void)

{
  int heading;
  int *heading_node;
  undefined4 *button_node;
  
  lists_free(g_menu_list,0);
  g_menu_list = (undefined4)((Menu *)0x0);
  if (g_menu_items != 0) {
    for (heading_node = (int *)(g_menu_items); heading_node != (int *)0x0; heading_node = (int *)heading_node[2]) {
      heading = *heading_node;
      g_menu_list = (undefined4)((Menu *)lists_append(g_menu_list,heading));
      if (*(int *)(heading + 4) != 0) {
        for (button_node = *(undefined4 **)(heading + 0xc); button_node != (undefined4 *)0x0;
            button_node = (undefined4 *)button_node[2]) {
          g_menu_list = (undefined4)((Menu *)lists_append(g_menu_list,*button_node));
        }
      }
    }
    menu_draw_list();
  }
  return;
}

/** @brief Populates the seven visible space menu UI slots from g_menu_list starting at g_menu_scroll.
 *  @note [asm] DOS VA 0x97260, 741 bytes. */
void menu_draw_list(void)
{
  uint idx;
  int *list_node;
  int slot;
  int active_slot;
  uint *item;
  uint btn_data;
  uint heading_data;
  int text_len;
  int text_ptr;

  active_slot = 0;
  btn_data = 0;
  heading_data = 0;
  for (idx = 0; idx < 7; idx++) {
    slot = *(int *)((char *)((idx + 0x1e) * 0x54) + *(int *)(g_space_env + 0x58) + 0x20);
    list_node = (int *)lists_nth(g_menu_list, idx + g_menu_scroll);
    if (list_node != (int *)0 && slot != 0) {
      item = (uint *)*list_node;
      switch (*item) {
        case 2:
          heading_data = item[2];
          text_len = *(int *)(heading_data + 0xc);
          text_ptr = heading_data + 0x10;
          *(undefined4 *)(slot + 0x48) = 0;
          if (item[1] != 0) {
            *(undefined4 *)(slot + 0x38) = *(undefined4 *)(*(int *)(g_space_env + 0xc) + 0x1b0);
            *(undefined4 *)(slot + 0x3c) = *(undefined4 *)(*(int *)(g_space_env + 0xc) + 0x1ac);
          }
          else {
            *(undefined4 *)(slot + 0x38) = *(undefined4 *)(*(int *)(g_space_env + 0xc) + 0x1b8);
            *(undefined4 *)(slot + 0x3c) = *(undefined4 *)(*(int *)(g_space_env + 0xc) + 0x1b4);
          }
          *(undefined4 *)(slot + 0x44) = 0xffffffff;
          break;
        case 1:
          btn_data = item[2];
          text_len = *(int *)(btn_data + 0xc);
          text_ptr = btn_data + 0x10;
          *(undefined4 *)(slot + 0x48) = 1;
          *(undefined4 *)(slot + 0x38) = *(undefined4 *)(*(int *)(g_space_env + 0xc) + 0x1c0);
          *(undefined4 *)(slot + 0x3c) = *(undefined4 *)(*(int *)(g_space_env + 0xc) + 0x1bc);
          *(uint *)(slot + 0x44) = idx;
          break;
        default:
          mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Unknown menu item type!", "..\\space\\menu.cpp", 0x228);
          break;
      }
      if (text_len > 0) {
        *(int *)(slot + 0x4c) = text_ptr;
        *(uint **)(slot + 0x40) = item;
      }
      else {
        *(undefined4 *)(slot + 0x38) = *(undefined4 *)(*(int *)(g_space_env + 0xc) + 0x1c0);
        *(undefined4 *)(slot + 0x3c) = *(undefined4 *)(*(int *)(g_space_env + 0xc) + 0x1bc);
        *(undefined4 *)(slot + 0x4c) = 0;
        *(undefined4 *)(slot + 0x40) = 0;
      }
    }
    else if (slot != 0) {
      *(undefined4 *)(slot + 0x38) = *(undefined4 *)(*(int *)(g_space_env + 0xc) + 0x1c0);
      *(undefined4 *)(slot + 0x3c) = *(undefined4 *)(*(int *)(g_space_env + 0xc) + 0x1bc);
      *(undefined4 *)(slot + 0x4c) = 0;
      *(undefined4 *)(slot + 0x40) = 0;
    }
    if (g_space_init_mode == 4 && g_ui_mode == 7) {
      panel_button_draw_text(slot);
    }
    if (*(signed char *)(slot + 1) != (signed char)'\0') {
      active_slot = slot;
    }
  }
  if (heading_data != 0 && btn_data != 0) {
    menu_find_heading(heading_data);
    menu_find_heading_by_id(0);
    menu_find_button(btn_data);
  }
  if (g_space_init_mode == 4 && g_ui_mode == 7) {
    if (active_slot != 0) {
      panel_button_draw_text(active_slot);
    }
  }
}

#define MENU_I(p, off)  (*(int *)((char *)(p) + (off)))
#define MENU_B(p, off)  (*(char *)((char *)(p) + (off)))

/** @brief Engage commands of the combat UI: 0 stop, 1 engage, 2 pause, 3 resume.
 *  @note [asm] DOS VA 0x97545, 613 bytes. */
void exit_engage_command(undefined4 cmd)
{
  int engage_button;

  switch (cmd) {
  case 0:
    if (g_menu_engage_pending != 0)
      break;
    engage_button = MENU_I(MENU_I(g_space_env, 0x58), 0xcec);
    if (g_space_init_mode == 4 && g_ui_mode == 7) {
      screen_draw_image_clipped((MENU_I(engage_button, 0x18) >> 1) + MENU_I(engage_button, 8), (MENU_I(engage_button, 0x1c) >> 1) + MENU_I(engage_button, 0xc), MENU_I(engage_button, 0x38));
      screen_mark_dirty(MENU_I(engage_button, 8), MENU_I(engage_button, 0xc) + -1, MENU_I(engage_button, 0x10), MENU_I(engage_button, 0x14));
    }
    MENU_B(engage_button, 1) = 0;
    MENU_B(*(int *)&g_combat_state->player, 0x554) = 0;
    if (g_menu_engage_pending == 0) {
      if (MENU_I(*(int *)&g_combat_state->player, 0x550) != 0) {
        tactics_reset(MENU_I(*(int *)&g_combat_state->player, 0x550));
      }
    }
    MENU_I(*(int *)&g_combat_state->player, 0x160) = 0;
    MENU_I(*(int *)&g_combat_state->player, 0x164) = 0;
    MENU_I(*(int *)&g_combat_state->player, 0x168) = 0;
    break;
  case 1:
    if (g_menu_engage_pending != 0)
      break;
    engage_button = MENU_I(MENU_I(g_space_env, 0x58), 0xcec);
    if (g_space_init_mode == 4 && g_ui_mode == 7) {
      screen_draw_image_clipped((MENU_I(engage_button, 0x18) >> 1) + MENU_I(engage_button, 8), (MENU_I(engage_button, 0x1c) >> 1) + MENU_I(engage_button, 0xc), MENU_I(engage_button, 0x3c));
      screen_mark_dirty(MENU_I(engage_button, 8), MENU_I(engage_button, 0xc) + -1, MENU_I(engage_button, 0x10), MENU_I(engage_button, 0x14));
    }
    MENU_B(engage_button, 1) = 1;
    MENU_B(*(int *)&g_combat_state->player, 0x554) = 1;
    if (g_menu_engage_pending == 0) {
      if (MENU_I(*(int *)&g_combat_state->player, 0x550) != 0) {
        tactics_reset(MENU_I(*(int *)&g_combat_state->player, 0x550));
      }
    }
    break;
  case 2:
    g_menu_engage_pending = 1;
    break;
  case 3:
    if (*(char *)&g_tactic_unlocked != '\0') {
      if (g_alert_level == 4) {
        tactics_delegate(MENU_I(*(int *)&g_combat_state->player, 0x550));
      }
    }
    g_menu_engage_pending = 0;
    break;
  default:
    mono_print("ERROR: Unknown engage command (%d?).\n", cmd);
  }
}

struct SpaceMenuSlot {
  char pad_00[0x20];
  int button;
  char pad_24[0x30];
};

/** One button of a space panel (0x54 bytes). */
struct MenuButtonSlot {
  char reserved_00[0x20];
  int control;                      /* +0x20: the on-screen control */
  char reserved_24[0x30];
};
/** @brief Clears the seven space menu button slots and frees the menu lists.
 *  @note [asm] DOS VA 0x977aa, 301 bytes. */
void exit_reset(void)
{
  int button;
  int *rec;
  void *node;
  unsigned i;

  for (i = 0; i < 7; i++) {
    button = (*(MenuButtonSlot **)(g_space_env + 0x58))[i + 0x1e].control;
    MENU_I(button, 4) = 0;
    MENU_I(button, 0x44) = 0xffffffff;
    MENU_B(button, 1) = 0;
    MENU_I(button, 0x40) = 0;
    MENU_I(button, 0x4c) = 0;
    MENU_I(button, 0x48) = 0xffffffff;
  }
  if (g_menu_items != 0 && g_menu_list != 0) {
    for (node = (void *)g_menu_items; node != 0; node = (void *)MENU_I(node, 8)) {
      rec = (int *)*(int *)node;
      *rec = 0;
      rec[1] = 0;
      lists_free((Menu *)rec[3], mem_free);
      rec[3] = 0;
    }
    lists_free((Menu *)g_menu_items, mem_free);
    g_menu_items = 0;
    g_menu_list = 0;
    g_menu_selected = 0xffffffff;
    g_menu_scroll = 0;
    g_combat_menu = 0;
  }
}
