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

/** Framebuffer width in pixels (used for the clip span in result_general/result_ship). [asm] Was Ghidra DAT_00105340 (DOS 0x105340). */
#define g_screen_width (DAT_00105340)

/** Framebuffer height in pixels. [asm] Was Ghidra DAT_00105344 (DOS 0x105344). */
#define g_screen_height (DAT_00105344)

/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] Was Ghidra DAT_001896a4 (DOS 0x1896a4). */
#define g_space_env_ptr (DAT_001896a4)

/** Flag set to 1 in flight_combined_reactor_output. [inf] Was Ghidra DAT_00210e04 (DOS 0x210e04). */
#define g_flight_flag_c (DAT_00210e04)

/** Movie playback mode byte (0 = normal; other values select teaser/silent variants). [inf] Was Ghidra DAT_0018955b (DOS 0x18955b). */
#define g_movie_mode (DAT_0018955b)

/** Space effect mode passed to fx_set_alert_level; 4 = none. [inf] Was Ghidra DAT_00210d5c (DOS 0x210d5c). */
#define g_space_fx_mode (DAT_00210d5c)

/** Set to 3 during space initialisation. [inf] Was Ghidra DAT_00210e18 (DOS 0x210e18). */
#define g_space_init_mode (DAT_00210e18)

/** Double threshold compared in menu_update_pickup. [inf] Was Ghidra DAT_000fd1a7 (DOS 0xfd1a7). */
#define g_menu_threshold (DAT_000fd1a7)

/** Float offset added to the parent's +0x12c value in menu_update_pickup. [inf] Was Ghidra DAT_000fd1af (DOS 0xfd1af). */
#define g_menu_offset (DAT_000fd1af)

/** Flag required (with Combat +4 set) before the space menu is drawn. [inf] Was Ghidra DAT_00167f91 (DOS 0x167f91). */
#define g_space_menu_enabled (DAT_00167f91)

/** Width of a menu icon; centred as (w >> 1) - 6. [inf] Was Ghidra DAT_0016839c (DOS 0x16839c). */
#define g_menu_icon_w (DAT_0016839c)

/** Height of a menu icon. [inf] Was Ghidra DAT_001683a0 (DOS 0x1683a0). */
#define g_menu_icon_h (DAT_001683a0)

/** Left of the menu layout rectangle. [inf] Was Ghidra DAT_0016838c (DOS 0x16838c). */
#define g_menu_rect_x0 (DAT_0016838c)

/** Right of the menu layout rectangle. [inf] Was Ghidra DAT_00168394 (DOS 0x168394). */
#define g_menu_rect_x1 (DAT_00168394)

/** Top of the menu layout rectangle. [inf] Was Ghidra DAT_00168390 (DOS 0x168390). */
#define g_menu_rect_y0 (DAT_00168390)

/** Bottom of the menu layout rectangle. [inf] Was Ghidra DAT_00168398 (DOS 0x168398). */
#define g_menu_rect_y1 (DAT_00168398)

/** Head of the linked list of current menu items. [inf] Was Ghidra DAT_002113cc (DOS 0x2113cc). */
#define g_menu_items (DAT_002113cc)

/** Menu entry list (lists_nth by scroll + index). [inf] Was Ghidra DAT_002113d0 (DOS 0x2113d0). */
#define g_menu_list (DAT_002113d0)

/** Scroll offset into g_menu_list. [inf] Was Ghidra DAT_002113d4 (DOS 0x2113d4). */
#define g_menu_scroll (DAT_002113d4)

/** Non-zero while an 'engage' command is pending. [inf] Was Ghidra DAT_002113c4 (DOS 0x2113c4). */
#define g_menu_engage_pending (DAT_002113c4)

/** Byte flag set when the menu needs redrawing. [inf] Was Ghidra DAT_00210d95 (DOS 0x210d95). */
#define g_menu_dirty (DAT_00210d95)

/** Selected menu item, 0xffffffff = none. [inf] Was Ghidra DAT_001680f0 (DOS 0x1680f0). */
#define g_menu_selected (DAT_001680f0)
void menu_scale_model(int param_1,float param_2);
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
    if (vec_distance((float *)(obj + 300), (float *)(*(int *)&g_Combat_211380->field_0xc + 300)) < *(double *)&g_menu_threshold) {
      int player = *(int *)&g_Combat_211380->field_0xc;
      if (*(int *)(player + 0x24) == 0) {
        sounds_fade(2, 2);
        movie_filename_by_id(0x13, movie_name);
        movie_play(movie_name);
        if (!g_movie_mode) {
          crt_sleep(3);
        }
        ai_restore_combat_screen();
        cpputils_show_palette();
        screen_mark_dirty(0, 0, g_screen_width - 1, g_screen_height - 1);
        g_flight_flag_c = 1;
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
        camera_cut_to(*(undefined4 *)&g_Combat_211380->field_0xc, 0);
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
  if (*(int *)&g_Combat_211380->field_0x4 != 0) {
    if (g_space_menu_enabled) {
      player_pos = (float *)(*(int *)&g_Combat_211380->field_0xc + 300);
      target_pos = (float *)(*(int *)&g_Combat_211380->field_0x4 + 300);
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
      half_w = ((int)g_menu_icon_w >> 1) - 6;
      half_h = ((int)g_menu_icon_h >> 1) - 6;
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
        draw_x += (int)(g_menu_rect_x0 + g_menu_rect_x1) >> 1;
        draw_y += (int)(g_menu_rect_y0 + g_menu_rect_y1) >> 1;
        screen_draw_image_clipped(draw_x, draw_y, *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + sprite_id * 4));
      }
    }
  }
}

/** @brief Scales all vertices of an object's model.
 *  @note Mac TrekGame.ppc: 0x14646c.
 *  @note DOS VA 0x96c73, 150 bytes. */
void menu_scale_model(int param_1,float param_2)

{
  int iVar1;
  int *piVar2;
  float *pfVar3;
  int local_18;
  int local_14;
  
  iVar1 = *(int *)(*(int *)(param_1 + 0x18) + 8);
  for (local_14 = 0; local_14 < *(int *)(iVar1 + 4); local_14++) {
    piVar2 = (int *)(*(int *)(iVar1 + 8) + local_14 * 0x2c);
    for (local_18 = 0; local_18 < *piVar2; local_18++) {
      pfVar3 = (float *)(piVar2[3] + local_18 * 0xc);
      *pfVar3 = *pfVar3 * param_2;
      pfVar3[1] = pfVar3[1] * param_2;
      pfVar3[2] = pfVar3[2] * param_2;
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
void menu_heading_open(int param_1)

{
  int iVar1;
  
  iVar1 = menu_find_heading(*(undefined4 *)(param_1 + 8));
  if (iVar1 != 0) {
    *(undefined4 *)(iVar1 + 4) = 1;
    menu_rebuild_list();
  }
  return;
}

/** @brief Closes a menu heading and rebuilds the visible list.
 *  @note DOS VA 0x96ea7, 67 bytes. */
void menu_heading_close(int param_1)

{
  int iVar1;
  
  iVar1 = menu_find_heading(*(undefined4 *)(param_1 + 8));
  if (iVar1 != 0) {
    *(undefined4 *)(iVar1 + 4) = 0;
    g_menu_scroll = 0;
    menu_rebuild_list();
  }
  return;
}

/** @brief Appends a new button item to the currently active menu heading.
 *  @note [asm] DOS VA 0x96eea, 163 bytes. */
void menu_add_button(undefined4 data_ptr)
{
  undefined4 *btn;

  if (g_Menu_2113c8 == (Menu *)0) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "No current menu heading. Cannot add button yet.\n", "..\\space\\menu.cpp", 0x12d);
  } else {
    btn = (undefined4 *)(mem_alloc(0x10, "Button", "..\\space\\menu.cpp", 0x131));
    *btn = 1;
    btn[2] = data_ptr;
    btn[1] = 0;
    btn[3] = 0;
    g_Menu_2113c8->field7_0xc = (undefined *)lists_append((Menu *)g_Menu_2113c8->field7_0xc, btn);
    menu_rebuild_list();
  }
}

/** @brief Removes and frees a button matching data_ptr from its parent menu heading.
 *  @note [asm] DOS VA 0x96f8d, 205 bytes. */
void menu_remove_button(int data_ptr)
{
  int heading;
  Menu *item;
  Menu *found;
  int *outer;
  int inner;

  found = (Menu *)0;
  if (g_menu_items != 0) {
    for (outer = (int *)(g_menu_items); outer != (int *)0 && found == (Menu *)0; outer = (int *)outer[2]) {
      heading = *outer;
      for (inner = *(int *)(heading + 0xc); inner != 0 && found == (Menu *)0; inner = *(int *)(inner + 8)) {
        item = (Menu *)*outer;
        if (*(int *)((int)&item->field5_0x6 + 2) == data_ptr) {
          found = item;
          break;
        }
      }
    }
    if (found != (Menu *)0) {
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
  Menu *heading;

  heading = (Menu *)(mem_alloc(0x10, "Menu", "..\\space\\menu.cpp", 0x17a));
  *(undefined4 *)((int)&heading->field5_0x6 + 2) = data_ptr;
  *(undefined4 *)&heading->field_0x4 = 0;
  heading->field7_0xc = (undefined *)0;
  *(undefined4 *)heading = 2;
  g_menu_items = (undefined4)((Menu *)lists_append(g_menu_items, heading));
  g_Menu_2113c8 = heading;
  menu_rebuild_list();
}

/** @brief Removes a menu heading matching target_id, frees its buttons, and updates the active heading.
 *  @note [asm] DOS VA 0x970d5, 213 bytes. */
void menu_remove_heading(int target_id)
{
  Menu *candidate;
  Menu *found;
  Menu *node;

  if (g_menu_items != 0) {
    for (node = (Menu *)(g_menu_items); node != (Menu *)0; node = *(Menu **)((int)&node->field5_0x6 + 2)) {
      candidate = *(Menu **)node;
      if (target_id == *(int *)(*(int *)((int)&candidate->field5_0x6 + 2) + 4)) {
        found = candidate;
        break;
      }
    }
    if (found != (Menu *)0) {
      g_menu_items = (undefined4)((Menu *)lists_remove(g_menu_items, found));
      lists_free((Menu *)found->field7_0xc, mem_free);
      mem_free(found, "..\\space\\menu.cpp", 0x1ab);
    }
    if (g_Menu_2113c8 == found) {
      for (node = (Menu *)(g_menu_items); node != (Menu *)0; node = *(Menu **)((int)&node->field5_0x6 + 2)) {
        g_Menu_2113c8 = *(Menu **)node;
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
  int iVar1;
  int *local_18;
  undefined4 *local_14;
  
  lists_free(g_menu_list,0);
  g_menu_list = (undefined4)((Menu *)0x0);
  if (g_menu_items != 0) {
    for (local_18 = (int *)(g_menu_items); local_18 != (int *)0x0; local_18 = (int *)local_18[2]) {
      iVar1 = *local_18;
      g_menu_list = (undefined4)((Menu *)lists_append(g_menu_list,iVar1));
      if (*(int *)(iVar1 + 4) != 0) {
        for (local_14 = *(undefined4 **)(iVar1 + 0xc); local_14 != (undefined4 *)0x0;
            local_14 = (undefined4 *)local_14[2]) {
          g_menu_list = (undefined4)((Menu *)lists_append(g_menu_list,*local_14));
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
    slot = *(int *)((char *)((idx + 0x1e) * 0x54) + *(int *)(g_space_env_ptr + 0x58) + 0x20);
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
            *(undefined4 *)(slot + 0x38) = *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x1b0);
            *(undefined4 *)(slot + 0x3c) = *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x1ac);
          }
          else {
            *(undefined4 *)(slot + 0x38) = *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x1b8);
            *(undefined4 *)(slot + 0x3c) = *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x1b4);
          }
          *(undefined4 *)(slot + 0x44) = 0xffffffff;
          break;
        case 1:
          btn_data = item[2];
          text_len = *(int *)(btn_data + 0xc);
          text_ptr = btn_data + 0x10;
          *(undefined4 *)(slot + 0x48) = 1;
          *(undefined4 *)(slot + 0x38) = *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x1c0);
          *(undefined4 *)(slot + 0x3c) = *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x1bc);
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
        *(undefined4 *)(slot + 0x38) = *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x1c0);
        *(undefined4 *)(slot + 0x3c) = *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x1bc);
        *(undefined4 *)(slot + 0x4c) = 0;
        *(undefined4 *)(slot + 0x40) = 0;
      }
    }
    else if (slot != 0) {
      *(undefined4 *)(slot + 0x38) = *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x1c0);
      *(undefined4 *)(slot + 0x3c) = *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x1bc);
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
    engage_button = MENU_I(MENU_I(g_space_env_ptr, 0x58), 0xcec);
    if (g_space_init_mode == 4 && g_ui_mode == 7) {
      screen_draw_image_clipped((MENU_I(engage_button, 0x18) >> 1) + MENU_I(engage_button, 8), (MENU_I(engage_button, 0x1c) >> 1) + MENU_I(engage_button, 0xc), MENU_I(engage_button, 0x38));
      screen_mark_dirty(MENU_I(engage_button, 8), MENU_I(engage_button, 0xc) + -1, MENU_I(engage_button, 0x10), MENU_I(engage_button, 0x14));
    }
    MENU_B(engage_button, 1) = 0;
    MENU_B(*(int *)&g_Combat_211380->field_0xc, 0x554) = 0;
    if (g_menu_engage_pending == 0) {
      if (MENU_I(*(int *)&g_Combat_211380->field_0xc, 0x550) != 0) {
        tactics_reset(MENU_I(*(int *)&g_Combat_211380->field_0xc, 0x550));
      }
    }
    MENU_I(*(int *)&g_Combat_211380->field_0xc, 0x160) = 0;
    MENU_I(*(int *)&g_Combat_211380->field_0xc, 0x164) = 0;
    MENU_I(*(int *)&g_Combat_211380->field_0xc, 0x168) = 0;
    break;
  case 1:
    if (g_menu_engage_pending != 0)
      break;
    engage_button = MENU_I(MENU_I(g_space_env_ptr, 0x58), 0xcec);
    if (g_space_init_mode == 4 && g_ui_mode == 7) {
      screen_draw_image_clipped((MENU_I(engage_button, 0x18) >> 1) + MENU_I(engage_button, 8), (MENU_I(engage_button, 0x1c) >> 1) + MENU_I(engage_button, 0xc), MENU_I(engage_button, 0x3c));
      screen_mark_dirty(MENU_I(engage_button, 8), MENU_I(engage_button, 0xc) + -1, MENU_I(engage_button, 0x10), MENU_I(engage_button, 0x14));
    }
    MENU_B(engage_button, 1) = 1;
    MENU_B(*(int *)&g_Combat_211380->field_0xc, 0x554) = 1;
    if (g_menu_engage_pending == 0) {
      if (MENU_I(*(int *)&g_Combat_211380->field_0xc, 0x550) != 0) {
        tactics_reset(MENU_I(*(int *)&g_Combat_211380->field_0xc, 0x550));
      }
    }
    break;
  case 2:
    g_menu_engage_pending = 1;
    break;
  case 3:
    if (*(char *)&g_menu_dirty != '\0') {
      if (g_space_fx_mode == 4) {
        tactics_delegate(MENU_I(*(int *)&g_Combat_211380->field_0xc, 0x550));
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
  char field_0x0[0x20];
  int control;                      /* +0x20: the on-screen control */
  char field_0x24[0x30];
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
    button = (*(MenuButtonSlot **)(g_space_env_ptr + 0x58))[i + 0x1e].control;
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
    g_Menu_2113c8 = 0;
  }
}
