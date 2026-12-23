/** @file menu.cpp */

#define NOPROTO_menu_scale_model
#define NOPROTO_menu_rebuild_list
#define NOPROTO_menu_draw_target_arrow
#define NOPROTO_menu_draw_list
#define NOPROTO_exit_engage_command
#define NOPROTO_exit_reset

#include "codes.h"
#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
#include "panel.h"
#include "space_env.h"

/** Framebuffer width in pixels (used for the clip span in result_general/result_ship). [asm] (DOS 0x105340) */
extern int g_screen_width;  /**< DOS 0x105340 */

/** Framebuffer height in pixels. [asm] (DOS 0x105344) */
extern int g_screen_height;  /**< DOS 0x105344 */

/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] (DOS 0x1896a4) */
extern SpcEnv *g_space_env;  /**< DOS 0x1896a4 */

/** Flag set to 1 in flight_combined_reactor_output. [inf] (DOS 0x210e04) */
extern byte g_space_redraw;  /**< DOS 0x210e04 */

/** Movie playback mode byte (0 = normal; other values select teaser/silent variants). [inf] (DOS 0x18955b) */
extern byte g_movies_enabled;  /**< DOS 0x18955b */

/** Space effect mode passed to fx_set_alert_level; 4 = none. [inf] (DOS 0x210d5c) */
extern int g_alert_level;  /**< DOS 0x210d5c */

/** The tactical page on show (SpacePage). [dec] (DOS 0x210e18) */
extern int g_space_page;  /**< DOS 0x210e18 */

/** Double threshold compared in menu_update_pickup. [inf] (DOS 0xfd1a7) */
extern byte g_menu_threshold;  /**< DOS 0xfd1a7 */

/** Float offset added to the parent's +0x12c value in menu_update_pickup. [inf] (DOS 0xfd1af) */
extern byte g_menu_offset;  /**< DOS 0xfd1af */

/** Flag required (with Combat +4 set) before the space menu is drawn. [inf] (DOS 0x167f91) */
extern byte g_space_menu_enabled;  /**< DOS 0x167f91 */

/** Width of a menu icon; centred as (w >> 1) - 6. [inf] (DOS 0x16839c) */
extern int g_view_width;  /**< DOS 0x16839c */

/** Height of a menu icon. [inf] (DOS 0x1683a0) */
extern int g_view_height;  /**< DOS 0x1683a0 */

/** Left of the menu layout rectangle. [inf] (DOS 0x16838c) */
extern int g_view_left;  /**< DOS 0x16838c */

/** Right of the menu layout rectangle. [inf] (DOS 0x168394) */
extern int g_view_right;  /**< DOS 0x168394 */

/** Top of the menu layout rectangle. [inf] (DOS 0x168390) */
extern int g_view_top;  /**< DOS 0x168390 */

/** Bottom of the menu layout rectangle. [inf] (DOS 0x168398) */
extern int g_view_bottom;  /**< DOS 0x168398 */

/** Head of the linked list of current menu items. [inf] (DOS 0x2113cc) */
extern ListNode *g_menu_items;  /**< DOS 0x2113cc */

/** Menu entry list (lists_nth by scroll + index). [inf] (DOS 0x2113d0) */
extern ListNode *g_menu_list;  /**< DOS 0x2113d0 */

/** Scroll offset into g_menu_list. [inf] (DOS 0x2113d4) */
extern int g_menu_scroll;  /**< DOS 0x2113d4 */

/** Non-zero while an 'engage' command is pending. [inf] (DOS 0x2113c4) */
extern int g_menu_engage_pending;  /**< DOS 0x2113c4 */

/** Byte flag set when the menu needs redrawing. [inf] (DOS 0x210d95) */
extern byte g_tactic_unlocked;  /**< DOS 0x210d95 */

/** Selected menu item, 0xffffffff = none. [inf] (DOS 0x1680f0) */
extern int g_menu_selected;  /**< DOS 0x1680f0 */
void menu_scale_model(Object3D *object,float scale);
void menu_rebuild_list(void);

int angle_atan2(float a, float b);
float vec_distance(float *a, float *b);
float vec_length(float *vec);
extern "C" void euler_to_matrix_zxy(unsigned a, unsigned b, unsigned c, float *m);
extern "C" void vec_mul_matrix(float *out, float *v, float *m);
void crt_sleep(int seconds);
void menu_draw_target_arrow(void);
void menu_draw_list(void);

/** @brief Advances a rotating space object and triggers the docking/pickup movie when the player ship nears it.
 *  @note [asm] DOS VA 0x9677d, 463 bytes. */
void menu_update_pickup(CombatShip *obj)
{
  byte movie_name[16];

  if (obj->tactics_tick <= (int)g_game_clock) {
    obj->tactics_tick = g_game_clock + 0x12;
    obj->angles[0] += 0x10;
    if (vec_distance(obj->position, g_combat_state->player->position) < *(double *)&g_menu_threshold) {
      CombatShip *player = g_combat_state->player;
      if (player->destroyed == 0) {
        sounds_fade(2, 2);
        movie_filename_by_id(0x13, (char *)movie_name);
        movie_play((char *)movie_name);
        if (!g_movies_enabled) {
          crt_sleep(3);
        }
        ai_restore_combat_screen();
        cpputils_show_palette();
        screen_mark_dirty(0, 0, g_screen_width - 1, g_screen_height - 1);
        g_space_redraw = 1;
        damage_modify_system(0, 0x100e, 1);
        player->position[0] = obj->position[0] + (*(float *)&g_menu_offset);
        player->position[1] = obj->position[1];
        player->position[2] = obj->position[2];
        player->has_waypoint = 0;
        player->angle_deltas[0] = 0;
        player->angle_deltas[1] = 0;
        player->angle_deltas[2] = 0;
        player->angles[0] = 0;
        player->angles[1] = 0;
        player->angles[2] = 0;
        player->steering.throttle = 0.0f;
        memset(player->trail, 0, 0x2d0);
        camera_cut_to(g_combat_state->player, 0);
      }
    }
  }
}

/** @brief Draws the directional off-screen target indicator arrow around the tactical HUD border.
 *  @note [asm] DOS VA 0x9694c, 807 bytes. */
void menu_draw_target_arrow(void)
{
  byte rot_mat[48];
  float rotated[3];
  float diff[3];
  float *target_pos;
  float *player_pos;
  int yaw;
  int pitch;
  int yaw_neg;
  int pitch_neg;
  int sprite_id;
  int draw_x;
  int draw_y;
  int half_w;
  int half_h;
  int side_flag;

  yaw_neg = 0;
  pitch_neg = 0;
  if (g_combat_state->target != 0) {
    if (g_space_menu_enabled) {
      player_pos = g_combat_state->player->position;
      target_pos = g_combat_state->target->position;
      diff[0] = target_pos[0] - player_pos[0];
      diff[1] = player_pos[2] - target_pos[2];
      diff[2] = target_pos[1] - player_pos[1];
      euler_to_matrix_zxy(((ShipMotion *)player_pos)->angles[0], ((ShipMotion *)player_pos)->angles[1], ((ShipMotion *)player_pos)->angles[2], (float *)rot_mat);
      vec_mul_matrix(rotated, diff, (float *)rot_mat);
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
      half_w = (g_view_width >> 1) - 6;
      half_h = (g_view_height >> 1) - 6;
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
        draw_x += (g_view_left + g_view_right) >> 1;
        draw_y += (g_view_top + g_view_bottom) >> 1;
        screen_draw_image_clipped(draw_x, draw_y, (void *)(*(int *)((int)g_space_env->art + sprite_id * 4)));
      }
    }
  }
}

/** @brief Scales all vertices of an object's model.
 *  @note Mac TrekGame.ppc: 0x14646c.
 *  @note DOS VA 0x96c73, 150 bytes. */
void menu_scale_model(Object3D *object,float scale)

{
  Model *model;
  int *part;
  float *vertex;
  int vertex_index;
  int part_index;
  
  model = object->lods->model;
  for (part_index = 0; part_index < model->count; part_index++) {
    part = &model->polys[part_index].count;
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
MenuHeading *menu_find_heading(MenuHeading *data_ptr)
{
  MenuHeading *item;
  ListNode *node;

  if (g_menu_items == 0) {
    return 0;
  }
  for (node = g_menu_items; node != 0; node = node->next) {
    item = (MenuHeading *)node->data;
    if (item->item == (int)data_ptr) {
      return item;
    }
  }
  return 0;
}

/** @brief Finds a menu heading record in g_menu_items whose descriptor ID (+4) matches target_id.
 *  @note [asm] Mac TrekGame.ppc: 0x196ee0; DOS VA 0x96d7d, 104 bytes. */
int menu_find_heading_by_id(int target_id)
{
  MenuHeading *item;
  ListNode *node;

  if (g_menu_items == 0) {
    return 0;
  }
  for (node = g_menu_items; node != 0; node = node->next) {
    item = (MenuHeading *)node->data;
    if (((TacticMenu *)item->item)->id == target_id) {
      return (int)item;
    }
  }
  return 0;
}

/** @brief Searches all menu heading sub-lists for a button record matching data_ptr.
 *  @note [asm] DOS VA 0x96de5, 137 bytes. */
int menu_find_button(int data_ptr)
{
  MenuHeading *btn;
  MenuHeading *heading;
  ListNode *outer;
  ListNode *inner;

  if (g_menu_items == 0) {
    return 0;
  }
  for (outer = g_menu_items; outer != 0; outer = outer->next) {
    heading = (MenuHeading *)outer->data;
    for (inner = heading->buttons; inner != 0; inner = inner->next) {
      btn = (MenuHeading *)inner->data;
      if (btn->item == data_ptr) {
        return (int)btn;
      }
    }
  }
  return 0;
}

/** @brief Opens a menu heading and rebuilds the visible list.
 *  @note DOS VA 0x96e6e, 57 bytes. */
void menu_heading_open(MenuHeading *button)

{
  MenuHeading *heading;
  
  heading = menu_find_heading((MenuHeading *)button->item);
  if (heading != 0) {
    heading->open = 1;
    menu_rebuild_list();
  }
  return;
}

/** @brief Closes a menu heading and rebuilds the visible list.
 *  @note DOS VA 0x96ea7, 67 bytes. */
void menu_heading_close(MenuHeading *button)

{
  MenuHeading *heading;
  
  heading = menu_find_heading((MenuHeading *)button->item);
  if (heading != 0) {
    heading->open = 0;
    g_menu_scroll = 0;
    menu_rebuild_list();
  }
  return;
}

#define g_open_heading (*(MenuHeading **)&g_combat_menu)

/** @brief Appends a new button item to the currently active menu heading.
 *  @note [asm] DOS VA 0x96eea, 163 bytes. */
void menu_add_button(void *data_ptr)
{
  MenuHeading *button;

  if (g_combat_menu == 0) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "No current menu heading. Cannot add button yet.\n", "..\\space\\menu.cpp", 0x12d);
  } else {
    button = (MenuHeading *)(mem_alloc(sizeof(MenuHeading), "Button", "..\\space\\menu.cpp", 0x131));
    button->kind = MENU_ROW_BUTTON;
    button->item = (int)data_ptr;
    button->open = 0;
    button->buttons = 0;
    g_open_heading->buttons = lists_append(g_open_heading->buttons, button);
    menu_rebuild_list();
  }
}

/** @brief Removes and frees a button matching data_ptr from its parent menu heading.
 *  @note [asm] DOS VA 0x96f8d, 205 bytes. */
void menu_remove_button(void *data_ptr)
{
  MenuHeading *heading;
  MenuHeading *item;
  MenuHeading *found;
  ListNode *outer;
  ListNode *inner;

  found = 0;
  if (g_menu_items != 0) {
    for (outer = g_menu_items; outer != 0 && found == 0; outer = outer->next) {
      heading = (MenuHeading *)outer->data;
      for (inner = heading->buttons; inner != 0 && found == 0; inner = inner->next) {
        item = (MenuHeading *)outer->data;
        if (item->item == (int)data_ptr) {
          found = item;
          break;
        }
      }
    }
    if (found != 0) {
      heading->buttons = lists_remove(heading->buttons, found);
      mem_free((int)found, "..\\space\\menu.cpp", 0x165);
    }
    menu_rebuild_list();
  }
}

/** @brief Creates and appends a new menu heading item and sets it as the current heading.
 *  @note [asm] DOS VA 0x9705a, 123 bytes. */
void menu_add_heading(int data_ptr)
{
  MenuHeading *heading;

  heading = (MenuHeading *)(mem_alloc(sizeof(MenuHeading), "Menu", "..\\space\\menu.cpp", 0x17a));
  heading->item = data_ptr;
  heading->open = 0;
  heading->buttons = 0;
  heading->kind = MENU_ROW_HEADING;
  g_menu_items = lists_append(g_menu_items, heading);
  g_open_heading = heading;
  menu_rebuild_list();
}

/** @brief Removes a menu heading matching target_id, frees its buttons, and updates the active heading.
 *  @note [asm] DOS VA 0x970d5, 213 bytes. */
void menu_remove_heading(int target_id)
{
  MenuHeading *candidate;
  MenuHeading *found;
  ListNode *node;

  if (g_menu_items != 0) {
    for (node = g_menu_items; node != 0; node = node->next) {
      candidate = (MenuHeading *)node->data;
      if (target_id == ((TacticMenu *)candidate->item)->id) {
        found = candidate;
        break;
      }
    }
    if (found != 0) {
      g_menu_items = lists_remove(g_menu_items, found);
      lists_free(found->buttons, (ListRelease)mem_free);
      mem_free((int)found, "..\\space\\menu.cpp", 0x1ab);
    }
    if (g_open_heading == found) {
      for (node = g_menu_items; node != 0; node = node->next) {
        g_combat_menu = (ListNode *)node->data;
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
  MenuHeading *heading;
  ListNode *heading_node;
  ListNode *button_node;
  
  lists_free(g_menu_list,0);
  g_menu_list = 0x0;
  if (g_menu_items != 0) {
    for (heading_node = g_menu_items; heading_node != 0; heading_node = heading_node->next) {
      heading = (MenuHeading *)heading_node->data;
      g_menu_list = lists_append(g_menu_list, heading);
      if (heading->open != 0) {
        for (button_node = heading->buttons; button_node != 0;
            button_node = button_node->next) {
          g_menu_list = lists_append(g_menu_list, button_node->data);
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
  PanelTextButton *slot;
  PanelTextButton *active_slot;
  MenuHeading *item;
  uint btn_data;
  MenuHeading *heading_data;
  int text_len;
  int text_ptr;

  active_slot = 0;
  btn_data = 0;
  heading_data = 0;
  for (idx = 0; idx < 7; idx++) {
    slot = (PanelTextButton *)g_space_env->panels[4].items[(idx + 0x1e)].widget;
    list_node = (int *)lists_nth(g_menu_list, idx + g_menu_scroll);
    if (list_node != 0 && slot != 0) {
      item = (MenuHeading *)(uint *)*list_node;
      switch (item->kind) {
        case MENU_ITEM_HEADING:
          heading_data = (MenuHeading *)item->item;
          text_len = (int)heading_data->buttons;
          text_ptr = (int)heading_data + 0x10;
          slot->selectable = 0;
          if (item->open != 0) {
            slot->image = g_space_env->art[108];
            slot->pressed_image = g_space_env->art[107];
          }
          else {
            slot->image = g_space_env->art[110];
            slot->pressed_image = g_space_env->art[109];
          }
          slot->item = 0xffffffff;
          break;
        case MENU_ITEM_BUTTON:
          btn_data = item->item;
          text_len = *(int *)(btn_data + 0xc);
          text_ptr = btn_data + 0x10;
          slot->selectable = 1;
          slot->image = g_space_env->art[112];
          slot->pressed_image = g_space_env->art[111];
          slot->item = idx;
          break;
        default:
          mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Unknown menu item type!", "..\\space\\menu.cpp", 0x228);
          break;
      }
      if (text_len > 0) {
        slot->text = (char *)text_ptr;
        slot->menu = item;
      }
      else {
        slot->image = g_space_env->art[112];
        slot->pressed_image = g_space_env->art[111];
        slot->text = 0;
        slot->menu = 0;
      }
    }
    else if (slot != 0) {
      slot->image = g_space_env->art[112];
      slot->pressed_image = g_space_env->art[111];
      slot->text = 0;
      slot->menu = 0;
    }
    if (g_space_page == SPACE_PAGE_TACTICS && g_ui_mode == 7) {
      panel_button_draw_text(slot);
    }
    if (slot->pressed != (signed char)'\0') {
      active_slot = slot;
    }
  }
  if (heading_data != 0 && btn_data != 0) {
    menu_find_heading(heading_data);
    menu_find_heading_by_id(0);
    menu_find_button(btn_data);
  }
  if (g_space_page == SPACE_PAGE_TACTICS && g_ui_mode == 7) {
    if (active_slot != 0) {
      panel_button_draw_text(active_slot);
    }
  }
}


/** @brief Engage commands of the combat UI: 0 stop, 1 engage, 2 pause, 3 resume.
 *  @note [asm] DOS VA 0x97545, 613 bytes.
 *  @note Looks out of place in this file, but its address is among this module's functions, so the original compiled it here. [asm] */
void exit_engage_command(int cmd)
{
  PanelTextButton *engage_button;

  switch (cmd) {
  case ENGAGE_OFF:
    if (g_menu_engage_pending != 0)
      break;
    engage_button = (PanelTextButton *)g_space_env->panels[4].items[39].widget;
    if (g_space_page == SPACE_PAGE_TACTICS && g_ui_mode == 7) {
      screen_draw_image_clipped((engage_button->width >> 1) + engage_button->left, (engage_button->height >> 1) + engage_button->top, engage_button->image);
      screen_mark_dirty(engage_button->left, engage_button->top + -1, engage_button->right, engage_button->bottom);
    }
    *((char *)engage_button + 1) = 0;
    g_combat_state->player->autopilot = 0;
    if (g_menu_engage_pending == 0) {
      if (g_combat_state->player->tactics != 0) {
        g_combat_state->player->tactics->reset_script();
      }
    }
    g_combat_state->player->steering.axis[0] = 0.0f;
    g_combat_state->player->steering.axis[1] = 0.0f;
    g_combat_state->player->steering.axis[2] = 0.0f;
    break;
  case ENGAGE_ON:
    if (g_menu_engage_pending != 0)
      break;
    engage_button = (PanelTextButton *)g_space_env->panels[4].items[39].widget;
    if (g_space_page == SPACE_PAGE_TACTICS && g_ui_mode == 7) {
      screen_draw_image_clipped((engage_button->width >> 1) + engage_button->left, (engage_button->height >> 1) + engage_button->top, engage_button->pressed_image);
      screen_mark_dirty(engage_button->left, engage_button->top + -1, engage_button->right, engage_button->bottom);
    }
    *((char *)engage_button + 1) = 1;
    g_combat_state->player->autopilot = 1;
    if (g_menu_engage_pending == 0) {
      if (g_combat_state->player->tactics != 0) {
        g_combat_state->player->tactics->reset_script();
      }
    }
    break;
  case ENGAGE_LOCK:
    g_menu_engage_pending = 1;
    break;
  case ENGAGE_UNLOCK:
    if (*(char *)&g_tactic_unlocked != '\0') {
      if (g_alert_level == ALERT_SHIELDS_UP) {
        g_combat_state->player->tactics->delegate_control();
      }
    }
    g_menu_engage_pending = 0;
    break;
  default:
    mono_print("ERROR: Unknown engage command (%d?).\n", cmd);
  }
}


/** @brief Clears the seven space menu button slots and frees the menu lists.
 *  @note [asm] DOS VA 0x977aa, 301 bytes.
 *  @note Looks out of place in this file, but its address is among this module's functions, so the original compiled it here. [asm] */
void exit_reset(void)
{
  PanelTextButton *button;
  MenuHeading *rec;
  ListNode *node;
  unsigned i;

  for (i = 0; i < 7; i++) {
    button = (PanelTextButton *)g_space_env->panels[4].items[i + 0x1e].widget;
    button->time = 0;
    button->item = 0xffffffff;
    button->pressed = 0;
    button->menu = 0;
    button->text = 0;
    button->selectable = 0xffffffff;
  }
  if (g_menu_items != 0 && g_menu_list != 0) {
    for (node = g_menu_items; node != 0; node = node->next) {
      rec = (MenuHeading *)node->data;
      rec->kind = 0;
      rec->open = 0;
      lists_free(rec->buttons, (ListRelease)mem_free);
      rec->buttons = 0;
    }
    lists_free(g_menu_items, (ListRelease)mem_free);
    g_menu_items = 0;
    g_menu_list = 0;
    g_menu_selected = 0xffffffff;
    g_menu_scroll = 0;
    g_combat_menu = 0;
  }
}
