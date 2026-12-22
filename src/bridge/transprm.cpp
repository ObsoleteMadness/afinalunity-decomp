/** @file transprm.cpp */

#define NOPROTO_awayteam_3cc3c
#define NOPROTO_resmgr_entry_ptr
#define NOPROTO_energize_run_sprite_effect
#define NOPROTO_awaycurs_idle_cursor_timer
#define NOPROTO_transprm_scroll_callback
#define NOPROTO_transprm_6a7fe
#define NOPROTO_transprm_668f5
#define NOPROTO_transprm_66995
#define NOPROTO_transprm_66bdd
#define NOPROTO_transprm_67015
#define NOPROTO_transprm_670f8
#define NOPROTO_transprm_redraw_destination_slots
#define NOPROTO_transprm_scroll_destinations_up
#define NOPROTO_transprm_scroll_destinations_down
#define NOPROTO_transprm_67449
#define NOPROTO_transprm_67569
#define NOPROTO_transprm_677bf
#define NOPROTO_transprm_678c0
#define NOPROTO_transprm_67a19
#define NOPROTO_transprm_67e6e
#define NOPROTO_transprm_68036
#define NOPROTO_transprm_6810a
#define NOPROTO_transprm_6830c
#define NOPROTO_transprm_68355
#define NOPROTO_transprm_694db
#define NOPROTO_transprm_6955c
#define NOPROTO_transporter_room_loop
#define NOPROTO_transprm_sprite_obj

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
class Sprite { public: ~Sprite(); byte data[0xb8]; };
int awayteam_3cc3c(...);
int resmgr_entry_ptr(int archive, short index);
void energize_run_sprite_effect(int *sprites, int count, char beam_out, code *callback, char effect);
void awaycurs_idle_cursor_timer(char enable);
int transprm_scroll_callback(undefined4 window, undefined4 event_unused, undefined4 user_data);
void transprm_6a7fe(void);

extern int g_transporter_dst_scroll; /**< DOS 0x210aa0. First visible slot in the transporter destination list. */
extern int g_transporter_dst_count; /**< DOS 0x210aa4. Number of transporter destinations. */

int runtime_b0b03(...);
int runtime_b595a(...);
void transprm_668f5(void);
void transprm_66995(int slot, char entering);
undefined4 transprm_66bdd(void);
undefined4 transprm_67015(void);
undefined4 transprm_670f8(void);
void transprm_redraw_destination_slots(void);
undefined4 transprm_scroll_destinations_up(void);
undefined4 transprm_scroll_destinations_down(void);
undefined4 transprm_67449(undefined4 window, int control, int event);
undefined4 transprm_67569(undefined4 window, int control, int event);
undefined4 transprm_677bf(undefined4 window, int control, int event);
undefined4 transprm_678c0(undefined4 window, undefined4 control, int event);
undefined4 transprm_67a19(undefined4 param_1,char *param_2,int param_3);
undefined4 transprm_67e6e(undefined4 param_1,undefined1 *param_2,int param_3);
int transprm_68036(void);
undefined4 transprm_6810a(int param_1,undefined4 param_2,undefined4 param_3);
undefined4 transprm_6830c(void);
undefined4 transprm_68355(int param_1,int param_2,undefined4 param_3);
void transprm_694db(void);
void transprm_6955c(void);
int transporter_room_loop(void);
void transprm_sprite_obj(void);

extern char * PTR_s_Picard_spt_00161324;
#ifndef HAVE_NEW_sprite_23ce6_b8
#define HAVE_NEW_sprite_23ce6_b8 1
struct NEW_sprite_23ce6_b8 { char pad[184]; NEW_sprite_23ce6_b8(...); };
#endif

/** @brief Assigns a crew member from the available list onto a transporter pad slot and spawns their sprite.
 *  @note [asm] DOS VA 0x6659e, 492 bytes. */
void transprm_picard_spt(undefined4 list_index, int pad_slot)
{
  void *list_node;
  Menu *crew_entry;
  Menu *copied_node;

  DAT_00210a8c = (int)DAT_00210a8c - 1;
  list_node = (void *)lists_nth(DAT_00210a80, list_index);
  crew_entry = *(Menu **)list_node;
  copied_node = (Menu *)lists_2b8a7((Menu *)lists_find_node(DAT_00210a80, (Object *)crew_entry));
  DAT_00210aac = lists_2b5a2(DAT_00210aac, copied_node);
  DAT_00210a80 = (undefined4)((Menu *)lists_find_prev(DAT_00210a80, crew_entry));
  if ((int)DAT_00210a8c <= (int)DAT_00210a84 + 4) {
    DAT_00210a84 = (int)DAT_00210a8c - 5;
  }
  if ((int)DAT_00210a88 >= (int)DAT_00210a8c) {
    DAT_00210a88 = (int)DAT_00210a8c - 1;
  }
  *(undefined4 *)(&DAT_00160f80 + pad_slot * 0x20) = *(undefined4 *)crew_entry;
  if (g_vmstate->beamWorld != 6) {
    *(int **)(&DAT_00160f88 + pad_slot * 0x20) =
        (int *)new("..\\bridge\\transprm.cpp", 0x259) NEW_sprite_23ce6_b8((&PTR_s_Picard_spt_00161324)[*(int *)crew_entry], 1);
    bridge_62b9c(*(undefined4 *)(&DAT_00160f88 + pad_slot * 0x20), (Object *)crew_entry);
    sprite_2421e(*(undefined4 *)(&DAT_00160f88 + pad_slot * 0x20),
                 *(undefined4 *)(&DAT_00160f74 + pad_slot * 0x20),
                 *(undefined4 *)(&DAT_00160f78 + pad_slot * 0x20), 0);
    sprite_24749(*(undefined4 *)(&DAT_00160f88 + pad_slot * 0x20),
                 *(undefined4 *)(&DAT_00160f7c + pad_slot * 0x20));
    sprite_24492(*(undefined4 *)(&DAT_00160f88 + pad_slot * 0x20), 0x18);
  }
  if (*(int *)crew_entry == 5) {
    if (DAT_00210ab8 == 0) {
      speeches_663e5(0x7004);
    }
    if (DAT_00210abc == 0) {
      speeches_663e5(0x7000);
    }
  }
  *(byte *)(DAT_00210a4c + 0x14) |= 2;
}

/** @brief Removes a crew member from a transporter pad slot, destroys their sprite, and returns them to the crew list.
 *  @note [asm] DOS VA 0x6678a, 363 bytes. */
void transprm_6678a(int pad_slot)
{
  Menu *node;
  Menu *copied_node;
  int *crew_entry;
  int search_id;

  copied_node = (Menu *)0;
  DAT_00210a8c = (int)DAT_00210a8c + 1;
  search_id = (*(int *)(&DAT_00160f80 + pad_slot * 0x20) == -1)
                  ? *(int *)(&DAT_00160f84 + pad_slot * 0x20)
                  : *(int *)(&DAT_00160f80 + pad_slot * 0x20);
  for (node = (Menu *)DAT_00210aac; node != (Menu *)0; node = *(Menu **)((char *)node + 8)) {
    crew_entry = *(int **)node;
    if (*crew_entry == search_id) {
      copied_node = node;
      break;
    }
  }
  copied_node = (Menu *)lists_2b8a7(node);
  DAT_00210a80 = lists_2b5a2(DAT_00210a80, copied_node);
  DAT_00210aac = (undefined4)((Menu *)lists_find_prev(DAT_00210aac, crew_entry));
  *(undefined4 *)(&DAT_00160f84 + pad_slot * 0x20) = 0xffffffff;
  *(undefined4 *)(&DAT_00160f80 + pad_slot * 0x20) = 0xffffffff;
  delete *(Sprite **)(&DAT_00160f88 + pad_slot * 0x20);
  *(undefined4 *)(&DAT_00160f88 + pad_slot * 0x20) = 0;
  if (*crew_entry == 5) {
    if (DAT_00210ab8 == 0) {
      speeches_66541(0x7004);
    }
    if (DAT_00210abc == 0) {
      speeches_66541(0x7000);
    }
  }
  *(byte *)(DAT_00210a4c + 0x14) |= 2;
}

/** @brief Polls all four transporter pad slots to finalize walk-off removals or settle idle pad animations.
 *  @note [asm] DOS VA 0x668f5, 160 bytes. */
void transprm_668f5(void)
{
  int pad_slot;

  for (pad_slot = 0; pad_slot < 4; ++pad_slot) {
    if (*(int *)(&DAT_00160f80 + pad_slot * 0x20) == -1) {
      if (*(int *)(&DAT_00160f88 + pad_slot * 0x20) != 0) {
        if (awayteam_3cc3c(*(undefined4 *)(&DAT_00160f88 + pad_slot * 0x20)) == 0) {
          transprm_6678a(pad_slot);
        }
      }
    } else {
      if (awayteam_3cc3c(*(undefined4 *)(&DAT_00160f88 + pad_slot * 0x20)) == 0) {
        sprite_24492(*(undefined4 *)(&DAT_00160f88 + pad_slot * 0x20), 0x18);
      }
    }
  }
}

/** @brief Walks a crew sprite onto or off a transporter pad slot along a waypoint path.
 *  @note [asm] DOS VA 0x66995, 584 bytes. */
void transprm_66995(int slot, char entering)
{
  undefined4 pad_sprite;

  pad_sprite = *(undefined4 *)(&DAT_00160f88 + slot * 0x20);
  if (entering != '\0') {
    DAT_0016103c = *(int *)(&DAT_00160f74 + slot * 0x20);
    DAT_00161040 = *(int *)(&DAT_00160f78 + slot * 0x20);
    switch (slot) {
    case 0:
      DAT_00161024 = 0;
      DAT_00161034 = 9;
      DAT_00161044 = 9;
      break;
    case 1:
      DAT_00161024 = 3;
      DAT_00161034 = 3;
      DAT_00161044 = 3;
      break;
    case 2:
      DAT_00161024 = 0;
      DAT_00161034 = 9;
      DAT_00161044 = 9;
      break;
    case 3:
      DAT_00161024 = 3;
      DAT_00161034 = 3;
      DAT_00161044 = 3;
      break;
    }
    DAT_0016104a = (ushort)(uint)(byte)(&DAT_00160f7c)[slot * 0x20];
    DAT_0016102c = ((int)DAT_0016103c - (int)DAT_0016101c) / 2 + (int)DAT_0016101c;
    DAT_00161030 = ((int)DAT_00161040 - (int)DAT_00161020) / 2 + (int)DAT_00161020 - 5;
    sprite_2421e(pad_sprite, DAT_00160fec, DAT_00160ff0, 0);
    speeches_66154();
    newwins_20d30(pad_sprite);
    sprite_24b72(pad_sprite, 6, &DAT_00160fec, 0);
  } else {
    newwins_20d30(pad_sprite);
    sprite_24492(pad_sprite, 0);
    DAT_0016104c = *(undefined4 *)(&DAT_00160f74 + slot * 0x20);
    DAT_00161050 = *(undefined4 *)(&DAT_00160f78 + slot * 0x20);
    DAT_0016105a = (ushort)(byte)(&DAT_00160f7c)[slot * 0x20];
    if (slot == 1 || slot == 3) {
      DAT_00161064 = 9;
    } else {
      DAT_00161064 = 3;
    }
    sprite_2421e(pad_sprite, DAT_0016104c, DAT_00161050, 0);
    sprite_24b72(pad_sprite, 4, &DAT_0016104c, 0);
  }
  sprite_24de3(pad_sprite, 0, transprm_668f5);
}

/** @brief Redraws the transporter room equipment and crew roster panels, portrait preview, and scroll buttons.
 *  @note [asm] DOS VA 0x66bdd, 1080 bytes. */
undefined4 transprm_66bdd(void)
{
  int preview_sprite;
  int row;
  int *list_node;

  if (DAT_00161320 != 0) {
    return 0xffffffff;
  }
  awayteam_save_draw_state();
  cpputils_fill_rect(0xcf, 0x126, 0x104, 0x159, 0x80);
  awayteam_update_span_bounds(0xcf, 0x126, 0x104, 0x159);
  for (row = 0; row < 5; ++row) {
    cpputils_fill_rect(0x32, *(undefined4 *)(&DAT_00161280 + row * 4), 199,
                       *(int *)(&DAT_00161284 + row * 4) - 2, 0x80);
    if (row < (int)DAT_00210a94) {
      if ((int)DAT_00210a98 + row == (int)DAT_00210a9c && DAT_00161318 == 0x32) {
        list_node = (int *)lists_nth(DAT_00210a90, (int)DAT_00210a98 + row);
        if (list_node != (int *)0) {
          preview_sprite = list_node[1];
          if (preview_sprite != 0) {
            sprite_2421e(preview_sprite, 0xeb, 0x159, 0);
            if (DAT_00210a3c != 0) {
              sprite_24090(DAT_00210a3c);
            }
            newwins_20d30(preview_sprite);
            DAT_00210a3c = preview_sprite;
          }
        }
        awayteam_select_font(3);
      } else {
        awayteam_select_font(2);
      }
      awayteam_33e06(0x37, *(int *)(&DAT_00161280 + row * 4) + 5,
                     (Menu *)transprm_6a4cf((int)DAT_00210a98 + row));
    }
  }
  for (row = 0; row < 5; ++row) {
    cpputils_fill_rect(0x10b, *(undefined4 *)(&DAT_00161280 + row * 4), 0x1a0,
                       *(int *)(&DAT_00161284 + row * 4) - 2, 0x80);
    if (row < (int)DAT_00210a8c) {
      if ((int)DAT_00210a84 + row == (int)DAT_00210a88 && DAT_00161318 == 0x10b) {
        list_node = (int *)lists_nth(DAT_00210a80, (int)DAT_00210a84 + row);
        if (list_node != (int *)0) {
          int crew_record = list_node[0];
          preview_sprite = list_node[1];
          if (preview_sprite != 0) {
            sprite_2421e(preview_sprite, 0xe7, 0x159, 0);
            if (DAT_00210a3c != 0) {
              sprite_24090(DAT_00210a3c);
            }
            newwins_20d30(preview_sprite);
            DAT_00210a3c = preview_sprite;
            awayteam_36e54(0xff, 0x126,
                           ((*(int *)(*(int *)(crew_record + 0x44) + 4) >> 0x18) * 100) /
                               (*(int *)(*(int *)(crew_record + 0x44) + 3) >> 0x18),
                           ((*(int *)(*(int *)(crew_record + 0x44) + 6) >> 0x18) * 100) /
                               (*(int *)(*(int *)(crew_record + 0x44) + 3) >> 0x18));
          }
        }
        awayteam_select_font(3);
      } else {
        awayteam_select_font(2);
      }
      awayteam_33e06(0x110, *(int *)(&DAT_00161280 + row * 4) + 5,
                     (Menu *)transprm_6a514((int)DAT_00210a84 + row));
    }
  }
  if (DAT_00161318 == 0x10b) {
    if (DAT_00210a88 == 0) {
      *(byte *)(DAT_00210a54 + 0x15) |= 0x10;
      if ((int)DAT_00210a8c <= 1) {
        *(byte *)(DAT_00210a58 + 0x15) |= 0x10;
      } else {
        *(byte *)(DAT_00210a58 + 0x15) &= 0xef;
      }
    } else {
      *(byte *)(DAT_00210a54 + 0x15) &= 0xef;
      if ((int)DAT_00210a8c - 1 == (int)DAT_00210a88) {
        *(byte *)(DAT_00210a58 + 0x15) |= 0x10;
      } else {
        *(byte *)(DAT_00210a58 + 0x15) &= 0xef;
      }
    }
  } else if (DAT_00210a9c == 0) {
    *(byte *)(DAT_00210a54 + 0x15) |= 0x10;
    if ((int)DAT_00210a94 <= 1) {
      *(byte *)(DAT_00210a58 + 0x15) |= 0x10;
    } else {
      *(byte *)(DAT_00210a58 + 0x15) &= 0xef;
    }
  } else {
    *(byte *)(DAT_00210a54 + 0x15) &= 0xef;
    if ((int)DAT_00210a94 - 1 == (int)DAT_00210a9c) {
      *(byte *)(DAT_00210a58 + 0x15) |= 0x10;
    } else {
      *(byte *)(DAT_00210a58 + 0x15) &= 0xef;
    }
  }
  *(byte *)(DAT_00210a54 + 0x14) |= 4;
  *(byte *)(DAT_00210a58 + 0x14) |= 4;
  awayteam_update_span_bounds(0x32, 300, 0x1a1, 0x19e);
  sprite_2769f();
  awayteam_restore_draw_state();
  return 0xffffffff;
}

/** @brief Moves the selection up one item in the active transporter crew or equipment list.
 *  @note [asm] DOS VA 0x67015, 227 bytes. */
undefined4 transprm_67015(void)
{
  int click_sound;

  click_sound = 0;
  if (DAT_00161318 == 0x10b) {
    if (DAT_00210a88 == DAT_00210a84) {
      if ((int)DAT_00210a84 > 0) {
        click_sound = DAT_0021092c;
        DAT_00210a88 = (int)DAT_00210a88 - 1;
        DAT_00210a84 = (int)DAT_00210a84 - 1;
      }
    } else {
      click_sound = DAT_0021092c;
      DAT_00210a88 = (int)DAT_00210a88 - 1;
    }
  } else {
    if (DAT_00210a94 == 0) {
      DAT_00161318 = 0x10b;
      return 0xfffffffe;
    }
    if (DAT_00210a9c == DAT_00210a98) {
      if ((int)DAT_00210a98 > 0) {
        click_sound = DAT_0021092c;
        DAT_00210a9c = (int)DAT_00210a9c - 1;
        DAT_00210a98 = (int)DAT_00210a98 - 1;
      }
    } else {
      click_sound = DAT_0021092c;
      DAT_00210a9c = (int)DAT_00210a9c - 1;
    }
  }
  if (click_sound != 0) {
    sounds_play_sample(click_sound, adminmnu_get_dat_102ac4());
  }
  *(byte *)(DAT_00210a4c + 0x14) |= 2;
  return 0xfffffffe;
}

/** @brief Moves the selection down one item in the active transporter crew or equipment list.
 *  @note [asm] DOS VA 0x670f8, 277 bytes. */
undefined4 transprm_670f8(void)
{
  int click_sound;

  click_sound = 0;
  if (DAT_00161318 == 0x10b) {
    if ((int)DAT_00210a84 + 4 == (int)DAT_00210a88) {
      if ((int)DAT_00210a88 < (int)DAT_00210a8c - 1) {
        click_sound = DAT_0021092c;
        DAT_00210a88 = (int)DAT_00210a88 + 1;
        DAT_00210a84 = (int)DAT_00210a84 + 1;
      }
    } else if ((int)DAT_00210a88 < (int)DAT_00210a8c - 1) {
      click_sound = DAT_0021092c;
      DAT_00210a88 = (int)DAT_00210a88 + 1;
    }
  } else {
    if (DAT_00210a94 == 0) {
      DAT_00161318 = 0x10b;
      return 0xfffffffe;
    }
    if ((int)DAT_00210a98 + 4 == (int)DAT_00210a9c) {
      if ((int)DAT_00210a9c < (int)DAT_00210a94 - 1) {
        click_sound = DAT_0021092c;
        DAT_00210a9c = (int)DAT_00210a9c + 1;
        DAT_00210a98 = (int)DAT_00210a98 + 1;
      }
    } else if ((int)DAT_00210a9c < (int)DAT_00210a94 - 1) {
      click_sound = DAT_0021092c;
      DAT_00210a9c = (int)DAT_00210a9c + 1;
    }
  }
  if (click_sound != 0) {
    sounds_play_sample(click_sound, adminmnu_get_dat_102ac4());
  }
  *(byte *)(DAT_00210a4c + 0x14) |= 2;
  return 0xfffffffe;
}

/** @brief Redraws the visible transporter destination slots and updates their scroll button states.
 *  @note [asm] DOS VA 0x6720d, 427 bytes. */
void transprm_redraw_destination_slots(void)
{
  int icon_sprite;
  int node;
  int slot_idx;
  int col;
  int skipped;

  node = DAT_00210aa8;
  skipped = 0;
  if (g_transporter_dst_count != 0) {
    while (skipped < g_transporter_dst_scroll) {
      sprite_24090(*(undefined4 *)(node + 4));
      node = *(int *)(node + 8);
      skipped++;
    }
  }
  col = 0;
  for (slot_idx = 0; slot_idx < 8; ++slot_idx, ++col) {
    if (slot_idx == 4) {
      col = 5;
    }
    awayteam_32b99(*(undefined4 *)(&DAT_00161298 + col * 4), 0x1a8, resmgr_entry_ptr(DAT_00210a20, 0xd));
    awayteam_update_span_bounds(*(undefined4 *)(&DAT_00161298 + col * 4), 0x1a8,
                                *(undefined4 *)(&DAT_0016129c + col * 4), 0x1d8);
    if (node != 0) {
      icon_sprite = *(int *)(node + 4);
      if (icon_sprite != 0) {
        sprite_2421e(icon_sprite, *(int *)(&DAT_00161298 + col * 4) + 0x1a, 0x1d8, 0);
        newwins_20d30(icon_sprite);
      }
      node = *(int *)(node + 8);
    }
  }
  while (node != 0) {
    icon_sprite = *(int *)(node + 4);
    if (icon_sprite != 0) {
      sprite_24090(icon_sprite);
    }
    node = *(int *)(node + 8);
  }
  if (g_transporter_dst_scroll == 0) {
    *(byte *)(DAT_00210a5c + 0x15) |= 0x10;
  } else {
    *(byte *)(DAT_00210a5c + 0x15) &= 0xef;
  }
  if (g_transporter_dst_scroll >= g_transporter_dst_count - 8) {
    *(byte *)(DAT_00210a60 + 0x15) |= 0x10;
  } else {
    *(byte *)(DAT_00210a60 + 0x15) &= 0xef;
  }
  *(byte *)(DAT_00210a5c + 0x14) |= 4;
  *(byte *)(DAT_00210a60 + 0x14) |= 4;
}

/** @brief Scrolls the transporter destination list up one slot.
 *  @note DOS VA 0x673b8, 69 bytes. */
undefined4 transprm_scroll_destinations_up(void)

{
  
  if (0 < g_transporter_dst_scroll) {
    sounds_play_sample(DAT_0021092c,adminmnu_get_dat_102ac4());
    g_transporter_dst_scroll = g_transporter_dst_scroll + -1;
    transprm_redraw_destination_slots();
  }
  return 0xffffffff;
}

/** @brief Scrolls the transporter destination list down one slot when more slots remain.
 *  @note DOS VA 0x673fd, 76 bytes. */
undefined4 transprm_scroll_destinations_down(void)

{
  
  if (g_transporter_dst_scroll < g_transporter_dst_count + -8) {
    sounds_play_sample(DAT_0021092c,adminmnu_get_dat_102ac4());
    g_transporter_dst_scroll = g_transporter_dst_scroll + 1;
    transprm_redraw_destination_slots();
  }
  return 0xffffffff;
}

/** @brief Handles clicks and double-clicks on an equipment row in the transporter room.
 *  @note [asm] DOS VA 0x67449, 288 bytes. */
undefined4 transprm_67449(undefined4 window, int control, int event)
{
  int mouse_event;

  mouse_event = event;
  if (*(int *)(control + 0xc) >= (int)DAT_00210a94) {
    return 0xffffffff;
  }
  sounds_play_sample(DAT_00210924, adminmnu_get_dat_102ac4());
  if (DAT_00161318 != 0x32) {
    DAT_00161318 = 0x32;
  }
  if ((int)(g_game_clock - DAT_00210ac0) < 0x7d) {
    if (DAT_00210a94 != 0) {
      speeches_662a2((int)DAT_00210a98 + *(int *)(control + 0xc), 0);
    }
    DAT_00210ac0 = -1;
    return 0xfffffffe;
  }
  if ((int)DAT_00210a98 + *(int *)(control + 0xc) < (int)DAT_00210a94) {
    DAT_00210a9c = (int)DAT_00210a98 + *(int *)(control + 0xc);
  }
  DAT_00210ab0 = 1;
  *(byte *)(DAT_00210a4c + 0x14) |= 2;
  DAT_0016131c = (int)DAT_00210a98 + *(int *)(control + 0xc);
  *(ushort *)&DAT_00210ab2 = *(ushort *)(mouse_event + 0xc);
  DAT_00210ab4 = *(undefined2 *)(mouse_event + 0x10);
  DAT_00210a7c = 0;
  DAT_00210ac0 = g_game_clock;
  return 0xffffffff;
}

/** @brief Handles clicks and double-clicks on a crew row in the transporter room, assigning double-clicked crew to an open pad.
 *  @note [asm] DOS VA 0x67569, 470 bytes. */
undefined4 transprm_67569(undefined4 window, int control, int event)
{
  int mouse_event;

  mouse_event = event;
  if (*(int *)(control + 0xc) >= (int)DAT_00210a8c) {
    return 0xffffffff;
  }
  sounds_play_sample(DAT_00210924, adminmnu_get_dat_102ac4());
  if (DAT_00161318 != 0x10b) {
    DAT_00161318 = 0x10b;
  }
  if ((int)(g_game_clock - DAT_00210ac4) < 0x7d) {
    if (DAT_00210a8c != 0) {
      for (int pad_slot = 0; pad_slot < 4; ++pad_slot) {
        if (*(int *)(&DAT_00160f80 + pad_slot * 0x20) == -1 &&
            *(int *)(&DAT_00160f84 + pad_slot * 0x20) == -1) {
          int crew_id;
          int *crew_entry;
          undefined4 *list_node;
          int crew_index;
          char voice_file[20];
          crew_index = (int)DAT_00210a84 + *(int *)(control + 0xc);
          list_node = (undefined4 *)lists_nth(DAT_00210a80, crew_index);
          crew_entry = (int *)*list_node;
          crew_id = *crew_entry;
          runtime_b0b03(voice_file, "fe09%04x.vac", *(undefined4 *)(&DAT_0016125c + crew_id * 4));
          voice_play(voice_file, 1);
          transprm_picard_spt(crew_index, pad_slot);
          transprm_66995(pad_slot, 1);
          break;
        }
      }
    }
    DAT_00210ac4 = -1;
    return 0xffffffff;
  }
  if ((int)DAT_00210a84 + *(int *)(control + 0xc) < (int)DAT_00210a8c) {
    DAT_00210a88 = (int)DAT_00210a84 + *(int *)(control + 0xc);
  }
  DAT_00210ab0 = 0;
  *(byte *)(DAT_00210a4c + 0x14) |= 2;
  DAT_0016131c = (int)DAT_00210a84 + *(int *)(control + 0xc);
  *(ushort *)&DAT_00210ab2 = *(ushort *)(mouse_event + 0xc);
  DAT_00210ab4 = *(undefined2 *)(mouse_event + 0x10);
  DAT_00210a7c = 0;
  DAT_00210ac4 = g_game_clock;
  return 0xffffffff;
}

#define g_transp_list_mode    DAT_00161318 /**< DOS 0x161318: active list panel (0x10b = crew, 0x32 = equipment) */
#define g_crew_scroll_top     DAT_00210a84 /**< DOS 0x210a84: crew list scroll start index */
#define g_crew_scroll_bottom  DAT_00210a88 /**< DOS 0x210a88: crew list scroll end index */
#define g_equip_scroll_top    DAT_00210a98 /**< DOS 0x210a98: equipment list scroll start index */
#define g_equip_scroll_bottom DAT_00210a9c /**< DOS 0x210a9c: equipment list scroll end index */

enum {
  TRANSP_PANEL_CREW      = 0x10b,
  TRANSP_PANEL_EQUIPMENT = 0x32
};
/** @brief Transporter list scroll callback: computes the visible span for the active panel
 *  (crew = 0x10b, equipment = 0x32) and forwards to transprm_67569 or transprm_67449.
 *  @return Callback result, or -2 if no recognized list panel is active.
 *  @note [asm] DOS VA 0x6773f, 128 bytes. */
int transprm_scroll_callback(undefined4 window, undefined4 event_unused, undefined4 user_data)

{
  {
    // The scroll callbacks read the visible row span at offset 12.
    struct ScrollEvent {
      int reserved[3];
      int visible_span;
      int reserved_tail;
    } scroll_event;
    if (g_transp_list_mode == TRANSP_PANEL_CREW) {
      scroll_event.visible_span = g_crew_scroll_bottom - g_crew_scroll_top;
      return transprm_67569(window, (int)&scroll_event, user_data);
    }
    else if (g_transp_list_mode == TRANSP_PANEL_EQUIPMENT) {
      scroll_event.visible_span = g_equip_scroll_bottom - g_equip_scroll_top;
      return transprm_67449(window, (int)&scroll_event, user_data);
    }
  }
  return -2;
}

/** @brief Handles clicks and double-clicks on a transporter pad slot, walking double-clicked crew off the pad.
 *  @note [asm] DOS VA 0x677bf, 257 bytes. */
undefined4 transprm_677bf(undefined4 window, int control, int event)
{
  int mouse_event;

  mouse_event = event;
  if (*(int *)(&DAT_00160f80 + *(int *)(control + 0xc) * 0x20) == -1) {
    return 0xffffffff;
  }
  if ((int)(g_game_clock - DAT_00210ac8) < 0x7d) {
    if (awayteam_3cc3c(*(undefined4 *)(&DAT_00160f88 + *(int *)(control + 0xc) * 0x20)) == 0) {
      transprm_66995(*(int *)(control + 0xc), 0);
      *(undefined4 *)(&DAT_00160f84 + *(int *)(control + 0xc) * 0x20) =
          *(undefined4 *)(&DAT_00160f80 + *(int *)(control + 0xc) * 0x20);
      *(undefined4 *)(&DAT_00160f80 + *(int *)(control + 0xc) * 0x20) = 0xffffffff;
    }
    DAT_00210ac8 = -1;
    return 0xffffffff;
  }
  DAT_00210ab0 = 2;
  DAT_0016131c = *(undefined4 *)(control + 0xc);
  *(ushort *)&DAT_00210ab2 = *(ushort *)(mouse_event + 0xc);
  DAT_00210ab4 = *(undefined2 *)(mouse_event + 0x10);
  DAT_00210a7c = 0;
  DAT_00210ac8 = g_game_clock;
  return 0xffffffff;
}

/** @brief Handles clicks and double-clicks on the transporter destination strip.
 *  @note [asm] DOS VA 0x678c0, 345 bytes. */
undefined4 transprm_678c0(undefined4 window, undefined4 control, int event)
{
  int mouse_event;
  int idx;
  int selected_slot;

  mouse_event = event;
  selected_slot = -1;
  for (idx = 0; idx < 4; ++idx) {
    if (*(int *)(mouse_event + 0xc) >= *(int *)(&DAT_00161298 + idx * 4) &&
        *(int *)(mouse_event + 0xc) < *(int *)(&DAT_0016129c + idx * 4)) {
      selected_slot = idx;
    }
  }
  for (idx = 0; idx < 4; ++idx) {
    if (*(int *)(mouse_event + 0xc) >= (int)(&DAT_001612ac)[idx] &&
        *(int *)(mouse_event + 0xc) < (int)(&DAT_001612b0)[idx]) {
      selected_slot = idx + 4;
    }
  }
  if (selected_slot == -1 || selected_slot >= g_transporter_dst_count) {
    return 0xffffffff;
  }
  sounds_play_sample(DAT_00210924, adminmnu_get_dat_102ac4());
  if ((int)(g_game_clock - DAT_00210acc) < 0x7d) {
    speeches_66442(g_transporter_dst_scroll + selected_slot, 0);
    DAT_00210acc = -1;
    return 0xffffffff;
  }
  DAT_00210ab0 = 3;
  DAT_0016131c = selected_slot;
  *(ushort *)&DAT_00210ab2 = *(ushort *)(mouse_event + 0xc);
  DAT_00210ab4 = *(undefined2 *)(mouse_event + 0x10);
  DAT_00210a7c = 0;
  DAT_00210acc = g_game_clock;
  return 0xffffffff;
}

undefined4 transprm_67a19(undefined4 param_1,char *param_2,int param_3)

{
  Menu *self;
  void *pvVar4;
  int local_4c;
  int *local_48;
  int local_44;
  undefined4 local_40;
  int local_3c;
  int local_38;
  int local_34;
  int local_30;
  int local_2c;
  int local_28;
  int local_24;
  int local_20;
  int local_1c;
  int local_18;
  uint local_14;
  
  local_20 = param_3;
  local_14 = false;
  if (DAT_0016131c != -1) {
    if (*param_2 == '\x04') {
      awaycurs_install_cursor(0,0xffffffff);
      local_1c = 0;
      while( true ) {
        if (3 < local_1c) goto LAB_00067b64;
        if ((((*(int *)(&DAT_00160f6c + local_1c * 0x20) < *(int *)(local_20 + 0xc)) && (*(int *)(local_20 + 0xc) < *(int *)(&DAT_00160f6c + local_1c * 0x20) + 0x32)) && (*(int *)(&DAT_00160f70 + local_1c * 0x20) < *(int *)(local_20 + 0x10))) && (*(int *)(local_20 + 0x10) < *(int *)(&DAT_00160f70 + local_1c * 0x20) + 0x91)) break;
        local_1c = local_1c + 1;
      }
      if (!!(DAT_00210ab0)) goto LAB_00067b56;
      if ((*(int *)(&DAT_00160f80 + local_1c * 0x20) == -1) && (*(int *)(&DAT_00160f84 + local_1c * 0x20) == -1)) goto LAB_00067b44;
      for (local_18 = 0;
          (local_18 < 4 && ((*(int *)(&DAT_00160f80 + local_18 * 0x20) != -1 || (*(int *)(&DAT_00160f84 + local_18 * 0x20) != -1)))); local_18 = local_18 + 1) {
      }
      if (local_18 != 4) {
        local_1c = local_18;
LAB_00067b44:
        transprm_picard_spt(DAT_0016131c,local_1c);
LAB_00067b56:
        local_14 = true;
      }
LAB_00067b64:
      if (!local_14) {
        if ((((*(int *)(local_20 + 0xc) <= 0x32) || (0x1a0 < *(int *)(local_20 + 0xc))) || (*(int *)(local_20 + 0x10) <= 0x12c)) || (0x19d < *(int *)(local_20 + 0x10))) {
          if (((*(int *)(DAT_00210a50 + 0x1e) >> 0x10 < *(int *)(local_20 + 0xc)) && (*(int *)(local_20 + 0xc) < *(int *)(DAT_00210a50 + 0x22) >> 0x10)) && ((*(int *)(DAT_00210a50 + 0x20) >> 0x10 < *(int *)(local_20 + 0x10) && ((*(int *)(local_20 + 0x10) < *(int *)(DAT_00210a50 + 0x24) >> 0x10 && (DAT_00210ab0 == '\x01')))))) {
            speeches_662a2(DAT_0016131c,0);
          }
        }
        else if (DAT_00210ab0 == '\x02') {
          if (*(int *)(&DAT_00160f80 + DAT_0016131c * 0x20) != -1) {
            transprm_6678a(DAT_0016131c);
          }
        }
        else if (DAT_00210ab0 == '\x03') {
          speeches_66442(g_transporter_dst_scroll + DAT_0016131c,0);
        }
      }
      DAT_0016131c = 0xffffffff;
      DAT_00210ab2 = 0xffff;
      DAT_00210ab4 = 0xffff;
      return 0xffffffff;
    }
    if ((((DAT_00210ab2 != -1) && (DAT_00210a7c == 0)) && (DAT_00161320 == 0)) && ((0xf < runtime_b595a((int)DAT_00210ab2 - *(int *)(local_20 + 0xc)) || (0xf < runtime_b595a((int)DAT_00210ab4 - *(int *)(local_20 + 0x10)))))) {
      switch(DAT_00210ab0) {
      case '\0':
        local_40 = *(undefined4 *)*(undefined4 *)lists_nth(DAT_00210a80,DAT_0016131c);
        break;
      case '\x01':
        local_40 = *(undefined4 *)*(undefined4 *)lists_nth(DAT_00210a90,DAT_0016131c);
        break;
      case '\x02':
        local_40 = *(undefined4 *)(&DAT_00160f80 + DAT_0016131c * 0x20);
        break;
      case '\x03':
        local_40 = *(undefined4 *)*(undefined4 *)lists_nth(DAT_00210aa8,DAT_0016131c);
      }
      pvVar4 = util_alloc_zeroed(0xb8,"..\\bridge\\transprm.cpp",0x589);
      if (pvVar4 != (void *)0x0) {
        local_48 = sprite_23ce6(pvVar4,newwins_1cb23(local_40),0);
      }
      else {
        local_48 = (int *)0x0;
      }
      sprite_update_all(&DAT_0020fa10,1);
      awaycurs_install_cursor(local_48,local_40);
      if (local_48 != (int *)0x0) {
        self = (Menu *)sprite_destroy(local_48,0);
        util_free(self);
      }
      DAT_00210a7c = 1;
    }
  }
  return 0xffffffff;
}

/** @brief Handles mouse press, drag, and hover events on the transporter energize console bar.
 *  @note [asm] DOS VA 0x67e6e, 456 bytes. */
undefined4 transprm_67e6e(undefined4 window, undefined1 *control, int event)
{
  int mouse_event;
  int pad_slot;

  mouse_event = event;
  switch (*control) {
  case 6:
    *(short *)&DAT_002109dc = -1;
    *((short *)&DAT_002109dc + 1) = -1;
    awaycurs_select_cursor(3, 1);
    return 0xffffffff;
  case 7:
    *(short *)&DAT_002109dc = -1;
    *((short *)&DAT_002109dc + 1) = -1;
    awaycurs_select_cursor(0xffffffff, 0);
    return 0xffffffff;
  case 1:
    if (((int)DAT_002109dc >> 0x10) != -1 && DAT_00210a40 != 0) {
      if (DAT_00161320 == 0 || (DAT_00210a38 != 0 && (sttng_142c8(DAT_00210a38) & 1) != 0)) {
        if (runtime_b595a(((int)DAT_002109dc >> 0x10) - *(int *)(mouse_event + 0x10)) > 0x14) {
          for (pad_slot = 0; pad_slot < 4; ++pad_slot) {
            if (*(int *)(&DAT_00160f80 + pad_slot * 0x20) != -1) {
              if (awayteam_3cc3c(*(undefined4 *)(&DAT_00160f88 + pad_slot * 0x20)) != 0) {
                return 0xfffffffe;
              }
            }
          }
          for (pad_slot = 0; pad_slot < 4; ++pad_slot) {
            if (*(int *)(&DAT_00160f80 + pad_slot * 0x20) != -1) {
              return 0xb;
            }
          }
        }
      }
    }
    return 0xffffffff;
  case 3:
    *(short *)&DAT_002109dc = *(short *)(mouse_event + 0xc);
    *((short *)&DAT_002109dc + 1) = *(short *)(mouse_event + 0x10);
    return 0xffffffff;
  }
  return 0xfffffffe;
}

extern char * PTR_s_Bridge_00161348;
/** @brief (not yet identified)
 *  @note DOS VA 0x68036, 212 bytes. */
int transprm_68036(void)

{
  Menu *self;
  void *pvVar1;
  int local_30;
  int local_2c;
  int local_28;
  int local_24;
  int local_20;
  int local_1c;
  int *local_18;
  int local_14;
  
  speeches_66154();
  pvVar1 = util_alloc_zeroed(0x90,"..\\bridge\\transprm.cpp",0x5e7);
  if (pvVar1 != (void *)0x0) {
    local_18 = newwins_build_popup_menu((PopupMenu *)pvVar1, 0, 0x6f,
                                     (PopupMenuRow *)&PTR_s_Bridge_00161348, 3);
  }
  else {
    local_18 = (int *)0x0;
  }
  local_2c = (int)(short)newwins_run_window_events(local_18,1);
  if (local_18 != (int *)0x0) {
    self = (Menu *)newwins_1dece(local_18,0);
    util_free(self);
  }
  if (local_2c == -3) {
    local_2c = -2;
  }
  speeches_661f2();
  if (local_2c != -2) {
    awaycurs_select_cursor(0xffffffff,0);
  }
  return local_2c;
}

/** @brief Per-frame tick for the transporter map scanlines and ambient speech cues.
 *  @note [asm] DOS VA 0x6810a, 514 bytes. */
undefined4 transprm_6810a(int tick_speech, undefined4 unused_a, undefined4 unused_b)
{
  int scan_complete;

  scan_complete = 0;
  if (DAT_00210a24 != 0 && (sttng_142c8(DAT_00210a24) & 1) != 0) {
    if ((int)DAT_00210ad0 < (int)g_game_clock) {
      if ((int)DAT_00210a64 < (int)DAT_00210a68) {
        sprite_2421e(DAT_00210a34, 0xeb, DAT_00210a64, 0);
        DAT_00210a64 = (int)DAT_00210a64 + 2;
      } else if (((int)DAT_001612c0 >> 0x10) == (int)DAT_00210a68) {
        DAT_00210a64 = 0x129;
      } else {
        if (DAT_00210a74 == 0) {
          sprite_2421e(DAT_00210a34, 0xeb, DAT_00210a68, 0);
          DAT_00210a74 = 1;
          if (DAT_00210a78 != 0) {
            scan_complete = 1;
          }
        }
        if ((int)DAT_00210a6c < (int)DAT_00210a70) {
          sprite_2421e(DAT_00210a28, DAT_00210a6c, 0x19e, 0);
          DAT_00210a6c = (int)DAT_00210a6c + 3;
        } else if (DAT_00210a78 == 0) {
          sprite_2421e(DAT_00210a28, DAT_00210a70, 0x19e, 0);
          DAT_00210a78 = 1;
          if (DAT_00210a74 != 0) {
            scan_complete = 1;
          }
        }
      }
      DAT_00210ad0 = g_game_clock + 0x14;
    }
    if (scan_complete) {
      sprite_2421e(DAT_00210a38, DAT_00210a70, (int)DAT_00210a68 + 0x12, 0);
      newwins_20d30(DAT_00210a38);
      sprite_24492(DAT_00210a38, 1);
      sounds_tried_stop_null(DAT_001612ec);
      voice_play("fe0900b3.vac", 1);
    }
  }
  if (tick_speech == 0) {
    return 0xffffffff;
  }
  switch (speeches_66098()) {
  case 1:
    speeches_66154();
    break;
  case 3:
    speeches_661f2();
    break;
  }
  return 0xffffffff;
}

/** @brief Event filter that swallows clicks while the destination planet map overlay is visible.
 *  @note [asm] DOS VA 0x6830c, 73 bytes. */
undefined4 transprm_6830c(void)
{
  return (DAT_00210a24 != 0 && (sttng_142c8(DAT_00210a24) & 1) != 0) ? 0xfffffffe : 0xffffffff;
}

/** @brief Switches the transporter console between the crew/equipment roster and the destination map view.
 *  @note [asm] DOS VA 0x68355, 1371 bytes. */
undefined4 transprm_68355(int play_click, int control, undefined4 unused_event)
{
  int btn_left_art;
  int btn_right_art;

  if (play_click != 0) {
    sounds_play_sample(DAT_00210938, adminmnu_get_dat_102ac4());
  }
  sounds_tried_stop_null(DAT_001612ec);
  DAT_00161320 = *(int *)(control + 0xc);
  if (DAT_00161320 == 0) {
    btn_left_art = resmgr_entry_ptr(DAT_00210a20, 0xf);
    btn_right_art = resmgr_entry_ptr(DAT_00210a20, 0x10);
    if (DAT_00210a24 != 0) {
      sprite_24090(DAT_00210a34);
      sprite_24090(DAT_00210a28);
      sprite_24090(DAT_00210a38);
      newwins_run_window_events(&DAT_0018aa44, 0);
      sprite_24090(DAT_00210a24);
    }
    *(byte *)(DAT_00210a4c + 0x14) |= 2;
  } else {
    btn_left_art = resmgr_entry_ptr(DAT_00210a20, 0xe);
    btn_right_art = resmgr_entry_ptr(DAT_00210a20, 0x11);
    int world_idx = g_vmstate->beamWorld;
    if (world_idx == -1) {
      world_idx = 0;
    }
    if (DAT_00210a24 == 0) {
      byte event_item[12];
      undefined4 event_arg;
      code *event_cb;
      DAT_00210a24 = (undefined4)new("..\\bridge\\transprm.cpp", 0x664) NEW_sprite_23ce6_b8("tmaps.spr", 1);
      *(byte *)(DAT_00210a24 + 0x15) |= 0x20;
      event_item[0] = 3;
      event_arg = 0;
      event_cb = (code *)transprm_6830c;
      newwins_add_item(DAT_00210a24, event_item);
      event_item[0] = 4;
      event_arg = 0;
      event_cb = (code *)transprm_6830c;
      newwins_add_item(DAT_00210a24, event_item);
      event_item[0] = 1;
      event_arg = 0;
      event_cb = (code *)transprm_6830c;
      newwins_add_item(DAT_00210a24, event_item);
      sprite_24492(DAT_00210a24, world_idx);
      DAT_00210a28 = (undefined4)new("..\\bridge\\transprm.cpp", 0x66d) NEW_sprite_23ce6_b8("beamvert.spr", 1);
      *(byte *)(DAT_00210a28 + 0x15) |= 4;
      DAT_00210a34 = (undefined4)new("..\\bridge\\transprm.cpp", 0x66f) NEW_sprite_23ce6_b8("beamhori.spr", 1);
      *(byte *)(DAT_00210a34 + 0x15) |= 4;
      DAT_00210a38 = (undefined4)new("..\\bridge\\transprm.cpp", 0x671) NEW_sprite_23ce6_b8("tranblip.spr", 1);
      *(byte *)(DAT_00210a38 + 0x15) |= 0x20;
      adminmnu_124b8(DAT_00210a24, 0xfffffc13);
      adminmnu_124b8(DAT_00210a38, 0xfffffc12);
      adminmnu_124b8(DAT_00210a34, 0xfffffc11);
      adminmnu_124b8(DAT_00210a28, 0xfffffc11);
    }
    sprite_24090(DAT_00210a38);
    sprite_24090(DAT_00210a28);
    sprite_24090(DAT_00210a34);
    sprite_2421e(DAT_00210a34, 0xeb, 0x129, 0);
    sprite_2421e(DAT_00210a28, 0x33, 0x19e, 0);
    sprite_24492(DAT_00210a24, world_idx);
    newwins_20d30(DAT_00210a24);
    newwins_run_window_events(&DAT_0018aa44, 0);
    newwins_20d30(DAT_00210a28);
    newwins_20d30(DAT_00210a34);
    DAT_00210a74 = 0;
    DAT_00210a78 = 0;
    DAT_00210a64 = 0x129;
    DAT_00210a6c = 0x33;
    DAT_00210a68 = ((int *)&DAT_001612c0)[world_idx] >> 0x10;
    DAT_00210a70 = *(int *)(&DAT_001612be + world_idx * 4) >> 0x10;
    if (DAT_001612ec != 0) {
      sounds_play_sample(DAT_001612ec, (int)DAT_00102ac4 / 3);
    }
    if (((int)DAT_001612c0 >> 0x10) == (int)DAT_00210a68) {
      voice_play("fe0900b0.vac", 0);
    }
  }
  awayteam_32b99(*(int *)(DAT_00210a44 + 0x1e) >> 0x10, *(int *)(DAT_00210a44 + 0x20) >> 0x10, btn_left_art);
  awayteam_32b99(*(int *)(DAT_00210a48 + 0x1e) >> 0x10, *(int *)(DAT_00210a48 + 0x20) >> 0x10, btn_right_art);
  awayteam_update_span_bounds(*(int *)(DAT_00210a44 + 0x1e) >> 0x10, *(int *)(DAT_00210a44 + 0x20) >> 0x10,
                              *(int *)(DAT_00210a44 + 0x22) >> 0x10, *(int *)(DAT_00210a44 + 0x24) >> 0x10);
  awayteam_update_span_bounds(*(int *)(DAT_00210a48 + 0x1e) >> 0x10, *(int *)(DAT_00210a48 + 0x20) >> 0x10,
                              *(int *)(DAT_00210a48 + 0x22) >> 0x10, *(int *)(DAT_00210a48 + 0x24) >> 0x10);
  return 0xfffffffe;
}

/** A window event and its callback argument as stored by the DOS window manager. */
struct TransportWindowEvent {
  unsigned char kind;
  unsigned char reserved_01[3];
  unsigned int registration;
  unsigned int reserved_08;
  undefined4 argument;
  code *callback;
};

/** Raw storage and the saved null check used for constructing each control. */
struct TransportControlStorage {
  int *checked;
  int *allocated;
};

/** Window construction scratch for the transporter room. */
struct TransportPanelFrame {
  int *transporterDoor;
  int *roomDoor;
  int *nextDestination;
  int *previousDestination;
  int *destinationPane;
  int *coordinates;
  int *lowerListButton;
  int *upperListButton;
  int *listBackdrop;
  int *listScrollArea;
  int *rightListRow;
  TransportControlStorage rightListRowStorage;
  int *leftListRow;
  TransportControlStorage leftListRowStorage;
  int *equipmentSelector;
  int *crewSelector;
  int *background;
  int *bottomPane;
  int *padHotspot;
  TransportControlStorage padHotspotStorage;
  TransportWindowEvent event;
  int *childWindow;
  int *padPane;
  int *controlPane;
  unsigned int reserved_84;
  int index;
  TransportControlStorage topPaneStorage;
  TransportControlStorage bottomPaneStorage;
  TransportControlStorage backgroundStorage;
  TransportControlStorage crewSelectorStorage;
  TransportControlStorage equipmentSelectorStorage;
  TransportControlStorage listScrollAreaStorage;
  TransportControlStorage listBackdropStorage;
  TransportControlStorage upperListButtonStorage;
  TransportControlStorage lowerListButtonStorage;
  TransportControlStorage coordinatesStorage;
  TransportControlStorage destinationPaneStorage;
  TransportControlStorage previousDestinationStorage;
  TransportControlStorage nextDestinationStorage;
  TransportControlStorage roomDoorStorage;
  TransportControlStorage transporterDoorStorage;
  int *topPane;
};

struct MrgArchive;
void *resmgr_entry_ptr(MrgArchive *archive, short entry_index);

/** Build the transporter room's panes, hotspots, list buttons, and door sprites.
 *  @note DOS VA 0x688b0, 3115 bytes. */
void transprm_build_room_controls(undefined4 screen_window)
{
  TransportPanelFrame frame;
  frame.event.reserved_01[0] = 0;
  frame.event.reserved_01[1] = 0;
  frame.event.reserved_01[2] = 0;
  frame.event.registration = 0;
  frame.event.reserved_08 = 0;

  frame.event.kind = 1;
  frame.event.argument = 0;
  frame.event.callback = (code *)(transprm_67a19);
  newwins_add_item(screen_window,(byte *)&frame.event);
  frame.event.kind = 4;
  frame.event.argument = 0;
  frame.event.callback = (code *)(transprm_67a19);
  newwins_add_item(screen_window,(byte *)&frame.event);
  frame.event.kind = 10;
  frame.event.argument = 0;
  frame.event.callback = (code *)(transprm_6810a);
  newwins_add_item(screen_window,(byte *)&frame.event);
  /* Create the upper pane and the four transporter pad hotspots. */
  frame.topPaneStorage.allocated = (int *)util_alloc_zeroed(0x38,"..\\bridge\\transprm.cpp",0x6c0);
  frame.topPaneStorage.checked = frame.topPaneStorage.allocated;
  if (frame.topPaneStorage.checked) {
    frame.topPane = newwins_1ae45(frame.topPaneStorage.allocated,screen_window,0,0,DAT_00105340 - 1,0x11f,0);
  }
  else {
    frame.topPane = frame.topPaneStorage.checked;
  }
  frame.padPane = frame.topPane;
  for (frame.index = 0; frame.index < 4; ++frame.index) {
    frame.padHotspotStorage.allocated = (int *)util_alloc_zeroed(0x38,"..\\bridge\\transprm.cpp",0x6c3);
    frame.padHotspotStorage.checked = frame.padHotspotStorage.allocated;
    if (frame.padHotspotStorage.checked) {
      frame.padHotspot = newwins_1ae45(
        frame.padHotspotStorage.allocated, frame.padPane,
        *(undefined4 *)(&DAT_00160f6c + frame.index * 0x20),
        *(undefined4 *)(&DAT_00160f70 + frame.index * 0x20),
        *(int *)(&DAT_00160f6c + frame.index * 0x20) + 0x32,
        *(int *)(&DAT_00160f70 + frame.index * 0x20) + 0x91, 0);
    }
    else {
      frame.padHotspot = frame.padHotspotStorage.checked;
    }
    frame.childWindow = frame.padHotspot;
    frame.event.kind = 3;
    frame.event.argument = (undefined4)frame.index;
    frame.event.callback = (code *)(transprm_677bf);
    newwins_add_item(frame.childWindow,(byte *)&frame.event);
  }
  /* Create the lower pane with list selectors, rows, and scroll controls. */
  frame.bottomPaneStorage.allocated = (int *)util_alloc_zeroed(0x38,"..\\bridge\\transprm.cpp",0x6ca);
  frame.bottomPaneStorage.checked = frame.bottomPaneStorage.allocated;
  if (frame.bottomPaneStorage.checked) {
    frame.bottomPane = newwins_1ae45(frame.bottomPaneStorage.allocated,screen_window,0,0x120,DAT_00105340 - 1,DAT_00105344 - 1,0);
  }
  else {
    frame.bottomPane = frame.bottomPaneStorage.checked;
  }
  frame.controlPane = frame.bottomPane;
  frame.backgroundStorage.allocated = (int *)util_alloc_zeroed(0x38,"..\\bridge\\transprm.cpp",0x6d3);
  frame.backgroundStorage.checked = frame.backgroundStorage.allocated;
  if (frame.backgroundStorage.checked) {
    frame.background = newwins_1ae45(frame.backgroundStorage.allocated,frame.controlPane,1,0x120,2,0x121,0);
  }
  else {
    frame.background = frame.backgroundStorage.checked;
  }
  DAT_00210a4c = (undefined4)(frame.background);
  frame.event.kind = 8;
  frame.event.argument = 0;
  frame.event.callback = (code *)(transprm_66bdd);
  newwins_add_item(DAT_00210a4c,(byte *)&frame.event);
  frame.crewSelectorStorage.allocated = (int *)util_alloc_zeroed(0x38,"..\\bridge\\transprm.cpp",0x6d6);
  frame.crewSelectorStorage.checked = frame.crewSelectorStorage.allocated;
  if (frame.crewSelectorStorage.checked) {
    frame.crewSelector = newwins_1ae45(frame.crewSelectorStorage.allocated,frame.controlPane,7,0x47,0x34,0x86,0);
  }
  else {
    frame.crewSelector = frame.crewSelectorStorage.checked;
  }
  DAT_00210a48 = (undefined4)(frame.crewSelector);
  frame.event.kind = 3;
  frame.event.argument = 1;
  frame.event.callback = (code *)(transprm_68355);
  newwins_add_item(DAT_00210a48,(byte *)&frame.event);
  frame.equipmentSelectorStorage.allocated = (int *)util_alloc_zeroed(0x38,"..\\bridge\\transprm.cpp",0x6d9);
  frame.equipmentSelectorStorage.checked = frame.equipmentSelectorStorage.allocated;
  if (frame.equipmentSelectorStorage.checked) {
    frame.equipmentSelector = newwins_1ae45(frame.equipmentSelectorStorage.allocated,frame.controlPane,7,0xc,0x34,0x4b,0);
  }
  else {
    frame.equipmentSelector = frame.equipmentSelectorStorage.checked;
  }
  DAT_00210a44 = (undefined4)(frame.equipmentSelector);
  frame.event.kind = 3;
  frame.event.argument = 0;
  frame.event.callback = (code *)(transprm_68355);
  newwins_add_item(DAT_00210a44,(byte *)&frame.event);
  for (frame.index = 0; frame.index < 5; ++frame.index) {
    frame.leftListRowStorage.allocated = (int *)util_alloc_zeroed(0x38,"..\\bridge\\transprm.cpp",0x6dd);
    frame.leftListRowStorage.checked = frame.leftListRowStorage.allocated;
    if (frame.leftListRowStorage.checked) {
      frame.leftListRow = newwins_1ae45(frame.leftListRowStorage.allocated,frame.controlPane,0x3c,frame.index * 0x17 + 0xc,0xc4,frame.index * 0x17 + 0x22 ,0);
    }
    else {
      frame.leftListRow = frame.leftListRowStorage.checked;
    }
    frame.childWindow = frame.leftListRow;
    frame.event.kind = 3;
    frame.event.argument = (undefined4)frame.index;
    frame.event.callback = (code *)(transprm_67449);
    newwins_add_item(frame.childWindow,(byte *)&frame.event);
    frame.rightListRowStorage.allocated = (int *)util_alloc_zeroed(0x38,"..\\bridge\\transprm.cpp",0x6df);
    frame.rightListRowStorage.checked = frame.rightListRowStorage.allocated;
    if (frame.rightListRowStorage.checked) {
      frame.rightListRow = newwins_1ae45(frame.rightListRowStorage.allocated,frame.controlPane,0x107,frame.index * 0x17 + 0xc,399,frame.index * 0x17 + 0x22 ,0);
    }
    else {
      frame.rightListRow = frame.rightListRowStorage.checked;
    }
    frame.childWindow = frame.rightListRow;
    frame.event.kind = 3;
    frame.event.argument = (undefined4)frame.index;
    frame.event.callback = (code *)(transprm_67569);
    newwins_add_item(frame.childWindow,(byte *)&frame.event);
  }
  frame.listScrollAreaStorage.allocated = (int *)util_alloc_zeroed(0x38,"..\\bridge\\transprm.cpp",0x6e2);
  frame.listScrollAreaStorage.checked = frame.listScrollAreaStorage.allocated;
  if (frame.listScrollAreaStorage.checked) {
    frame.listScrollArea = newwins_1ae45(frame.listScrollAreaStorage.allocated,frame.controlPane,0xd0,5,0x104,0x39,0);
  }
  else {
    frame.listScrollArea = frame.listScrollAreaStorage.checked;
  }
  frame.childWindow = frame.listScrollArea;
  frame.event.kind = 3;
  frame.event.argument = 0;
  frame.event.callback = (code *)(transprm_scroll_callback);
  newwins_add_item(frame.childWindow,(byte *)&frame.event);
  frame.listBackdropStorage.allocated = (int *)util_alloc_zeroed(0x38,"..\\bridge\\transprm.cpp",0x6e5);
  frame.listBackdropStorage.checked = frame.listBackdropStorage.allocated;
  if (frame.listBackdropStorage.checked) {
    frame.listBackdrop = newwins_1ae45(frame.listBackdropStorage.allocated,frame.controlPane,0xcb,7,0xff,0x38,0);
  }
  else {
    frame.listBackdrop = frame.listBackdropStorage.checked;
  }
  frame.childWindow = frame.listBackdrop;
  frame.upperListButtonStorage.allocated = (int *)util_alloc_zeroed(0x4c,"..\\bridge\\transprm.cpp",0x6e6);
  frame.upperListButtonStorage.checked = frame.upperListButtonStorage.allocated;
  if (frame.upperListButtonStorage.checked) {
    frame.upperListButton = newwins_1c959(frame.upperListButtonStorage.allocated,frame.controlPane,0xd2,0x47,0x101,0x5e,(int)resmgr_entry_ptr((MrgArchive *)DAT_00210a20, (short)0),(int)resmgr_entry_ptr((MrgArchive *)DAT_00210a20, (short)1),(int)resmgr_entry_ptr((MrgArchive *)DAT_00210a20, (short)2),transprm_67015);
  }
  else {
    frame.upperListButton = frame.upperListButtonStorage.checked;
  }
  DAT_00210a54 = (undefined4)(frame.upperListButton);
  frame.lowerListButtonStorage.allocated = (int *)util_alloc_zeroed(0x4c,"..\\bridge\\transprm.cpp",0x6ed);
  frame.lowerListButtonStorage.checked = frame.lowerListButtonStorage.allocated;
  if (frame.lowerListButtonStorage.checked) {
    frame.lowerListButton = newwins_1c959(frame.lowerListButtonStorage.allocated,frame.controlPane,0xd2,0x5f,0x101,0x76,(int)resmgr_entry_ptr((MrgArchive *)DAT_00210a20, (short)3),(int)resmgr_entry_ptr((MrgArchive *)DAT_00210a20, (short)4),(int)resmgr_entry_ptr((MrgArchive *)DAT_00210a20, (short)5),transprm_670f8);
  }
  else {
    frame.lowerListButton = frame.lowerListButtonStorage.checked;
  }
  DAT_00210a58 = (undefined4)(frame.lowerListButton);
  /* Install the coordinate controls and destination selector. */
  frame.coordinatesStorage.allocated = (int *)util_alloc_zeroed(0x38,"..\\bridge\\transprm.cpp",0x6f5);
  frame.coordinatesStorage.checked = frame.coordinatesStorage.allocated;
  if (frame.coordinatesStorage.checked) {
    frame.coordinates = newwins_1ae45(frame.coordinatesStorage.allocated,frame.controlPane,0x1a2,3,0x21e,0x77,0);
  }
  else {
    frame.coordinates = frame.coordinatesStorage.checked;
  }
  frame.childWindow = frame.coordinates;
  frame.event.kind = 3;
  frame.event.argument = 0;
  frame.event.callback = (code *)(transprm_67e6e);
  newwins_add_item(frame.childWindow,(byte *)&frame.event);
  frame.event.kind = 6;
  frame.event.argument = 0;
  frame.event.callback = (code *)(transprm_67e6e);
  newwins_add_item(frame.childWindow,(byte *)&frame.event);
  frame.event.kind = 7;
  frame.event.argument = 0;
  frame.event.callback = (code *)(transprm_67e6e);
  newwins_add_item(frame.childWindow,(byte *)&frame.event);
  frame.event.kind = 1;
  frame.event.argument = 0;
  frame.event.callback = (code *)(transprm_67e6e);
  newwins_add_item(frame.childWindow,(byte *)&frame.event);
  frame.destinationPaneStorage.allocated = (int *)util_alloc_zeroed(0x38,"..\\bridge\\transprm.cpp",0x6fd);
  frame.destinationPaneStorage.checked = frame.destinationPaneStorage.allocated;
  if (frame.destinationPaneStorage.checked) {
    frame.destinationPane = newwins_1ae45(frame.destinationPaneStorage.allocated,frame.controlPane,0x47,0x88,0x23a,0xb7,0);
  }
  else {
    frame.destinationPane = frame.destinationPaneStorage.checked;
  }
  DAT_00210a50 = (undefined4)(frame.destinationPane);
  frame.event.kind = 3;
  frame.event.argument = (undefined4)frame.index;
  frame.event.callback = (code *)(transprm_678c0);
  newwins_add_item(DAT_00210a50,(byte *)&frame.event);
  frame.previousDestinationStorage.allocated = (int *)util_alloc_zeroed(0x4c,"..\\bridge\\transprm.cpp",0x700);
  frame.previousDestinationStorage.checked = frame.previousDestinationStorage.allocated;
  if (frame.previousDestinationStorage.checked) {
    frame.previousDestination = newwins_1c959(frame.previousDestinationStorage.allocated,frame.controlPane,0x129,0x88,0x140,0xbc,(int)resmgr_entry_ptr((MrgArchive *)DAT_00210a20, (short)6),(int)resmgr_entry_ptr((MrgArchive *)DAT_00210a20, (short)7),(int)resmgr_entry_ptr((MrgArchive *)DAT_00210a20, (short)8),transprm_scroll_destinations_up);
  }
  else {
    frame.previousDestination = frame.previousDestinationStorage.checked;
  }
  DAT_00210a5c = (undefined4)(frame.previousDestination);
  frame.nextDestinationStorage.allocated = (int *)util_alloc_zeroed(0x4c,"..\\bridge\\transprm.cpp",0x707);
  frame.nextDestinationStorage.checked = frame.nextDestinationStorage.allocated;
  if (frame.nextDestinationStorage.checked) {
    frame.nextDestination = newwins_1c959(frame.nextDestinationStorage.allocated,frame.controlPane,0x141,0x88,0x15a,0xbc,(int)resmgr_entry_ptr((MrgArchive *)DAT_00210a20, (short)9),(int)resmgr_entry_ptr((MrgArchive *)DAT_00210a20, (short)10),(int)resmgr_entry_ptr((MrgArchive *)DAT_00210a20, (short)0xb),transprm_scroll_destinations_down);
  }
  else {
    frame.nextDestination = frame.nextDestinationStorage.checked;
  }
  DAT_00210a60 = (undefined4)(frame.nextDestination);
  /* The door sprites participate in the window animation and event loop. */
  frame.roomDoorStorage.allocated = (int *)util_alloc_zeroed(0xb8,"..\\bridge\\transprm.cpp",0x70e);
  frame.roomDoorStorage.checked = frame.roomDoorStorage.allocated;
  if (frame.roomDoorStorage.checked) {
    frame.roomDoor = sprite_23ce6(frame.roomDoorStorage.allocated,"tdoor.spr",0);
  }
  else {
    frame.roomDoor = frame.roomDoorStorage.checked;
  }
  DAT_00210a2c = (undefined4)(frame.roomDoor);
  adminmnu_124b8(DAT_00210a2c,0xfffffc18);
  newwins_20d30(DAT_00210a2c);
  frame.transporterDoorStorage.allocated = (int *)util_alloc_zeroed(0xb8,"..\\bridge\\transprm.cpp",0x712);
  frame.transporterDoorStorage.checked = frame.transporterDoorStorage.allocated;
  if (frame.transporterDoorStorage.checked) {
    frame.transporterDoor = sprite_23ce6(frame.transporterDoorStorage.allocated,"trnsdoor.spr",0);
  }
  else {
    frame.transporterDoor = frame.transporterDoorStorage.checked;
  }
  DAT_00210a30 = (undefined4)(frame.transporterDoor);
  frame.event.kind = 3;
  frame.event.argument = 0;
  frame.event.callback = (code *)(transprm_68036);
  newwins_add_item(DAT_00210a30,(byte *)&frame.event);
  frame.event.kind = 6;
  frame.event.argument = (undefined4)(DAT_00210a30);
  frame.event.callback = (code *)(speeches_66058);
  newwins_add_item(DAT_00210a30,(byte *)&frame.event);
  frame.event.kind = 7;
  frame.event.argument = 0;
  frame.event.callback = (code *)(speeches_66058);
  newwins_add_item(DAT_00210a30,(byte *)&frame.event);
  newwins_20d30(DAT_00210a30);
  return;
}

/** @brief Collects all occupied transporter pad sprites and runs the beam-out energize effect.
 *  @note [asm] DOS VA 0x694db, 129 bytes. Mac TrekGame.ppc: 0x180460. */
void transprm_694db(void)
{
  undefined4 pad_sprites[4];
  int sprite_count;
  int pad_slot;

  sprite_count = 0;
  newwins_run_window_events(&DAT_0018aa44, 0);
  for (pad_slot = 0; pad_slot < 4; ++pad_slot) {
    if (*(int *)(&DAT_00160f80 + pad_slot * 0x20) != -1) {
      pad_sprites[sprite_count++] = *(undefined4 *)(&DAT_00160f88 + pad_slot * 0x20);
    }
  }
  energize_run_sprite_effect((int *)pad_sprites, sprite_count, 1, (code *)0, 0);
}

/** @brief Animates the three transporter console energy sliders upward while playing the energize sound.
 *  @note [asm] DOS VA 0x6955c, 279 bytes. */
void transprm_6955c(void)
{
  int slider_idx;
  int slider_y;
  int next_tick;

  if (DAT_00161310 != 0) {
    sounds_play_sample(DAT_00161310, DAT_00102ac4);
  }
  next_tick = g_game_clock + 3;
  slider_y = 0x18c;
  while (slider_y > 0x124) {
    if (next_tick < (int)g_game_clock) {
      for (slider_idx = 0; slider_idx < 3; ++slider_idx) {
        awayteam_32b99(slider_idx * 0x2e + 0x1a6, slider_y, resmgr_entry_ptr(DAT_00210a20, 0xc));
      }
      awayteam_update_span_bounds(0x1a6, slider_y, 0x230, slider_y + 3);
      slider_y -= 3;
      if (slider_y < 0x169 && slider_y > 0x15a) {
        slider_y = 0x15a;
      }
      newwins_run_window_events(&DAT_0018aa44, 0);
      sprite_2769f();
      next_tick = g_game_clock + 3;
    }
  }
  while (sound_is_playing(DAT_00161310)) {
    sounds_sound_confused();
  }
}

/** @brief Destroys and clears all preview sprites attached to a transporter list.
 *  @note [asm] DOS VA 0x69673, 104 bytes. */
void transprm_69673(Menu *node)
{
  while (node != (Menu *)0) {
    if (*(Sprite **)&node->field_0x4 != (Sprite *)0) {
      delete *(Sprite **)&node->field_0x4;
    }
    *(undefined4 *)&node->field_0x4 = 0;
    node = *(Menu **)((int)&node->field5_0x6 + 2);
  }
}

/** One of the four transporter pad slots (0x20 bytes each, DOS 0x160f80). */
struct TranspPadSlot {
  int crew_obj_id;       /**< +0x00 object ID assigned to this pad (-1 = empty) */
  int pad_state;         /**< +0x04 pad state (-1 = idle) */
  int sprite_ptr;        /**< +0x08 active beam-out sprite handle (0 = none) */
  byte reserved[0x14];   /**< +0x0c..+0x1f */
};

/** Transporter room sound-effect table entry (0x0c bytes each, DOS 0x1612e4). */
struct TranspSoundEntry {
  char *filename;        /**< +0x00 .rac/.voc filename */
  signed char flag;      /**< +0x04 load flag passed to sound_load_sample */
  byte pad[3];
  undefined4 handle;     /**< +0x08 loaded sample handle (DOS 0x1612ec + i*0xc) */
};

#define g_transp_pads         ((TranspPadSlot *)&DAT_00160f80)
#define g_transp_sounds       ((TranspSoundEntry *)&DAT_001612e4)
#define g_transp_mrg          DAT_00210a20 /**< DOS 0x210a20: opened transp.mrg resource archive */
#define g_transp_crew_avail   DAT_00210a80 /**< DOS 0x210a80: crew remaining on ship */
#define g_transp_crew_away    DAT_00210aac /**< DOS 0x210aac: crew selected for away team */
#define g_transp_equip_avail  DAT_00210a90 /**< DOS 0x210a90: equipment remaining on ship */
#define g_transp_equip_away   DAT_00210aa8 /**< DOS 0x210aa8: equipment selected for away team */
#define g_transp_list_mode    DAT_00161318 /**< DOS 0x161318: active list panel (0x10b = crew) */
#define g_screen_width        DAT_00105340 /**< DOS 0x105340: framebuffer width */
#define g_screen_height       DAT_00105344 /**< DOS 0x105344: framebuffer height */

enum {
  TRANSP_RESULT_BEAM_DOWN  = 0x0b,
  TRANSP_WORLD_NO_TRICORD  = 3,
  TRANSP_WORLD_AUTO_BEAM   = 6,
  TRANSP_OBJ_TRICORDER     = 0x7003,
  TRANSP_PAD_COUNT         = 4,
  TRANSP_SOUND_COUNT       = 4
};
/** Storage used to destroy and release a room resource. */
struct TransportRelease {
  int result;  /**< Deallocator return value preserved by the DOS build. */
  int object;  /**< Handle passed to the destructor. */
};

/** Resource and event state kept through the room teardown. */
struct TransportRoomScratch {
  int window_release;
  TransportRelease archive;
  TransportRelease transporter_door;
  TransportRelease room_door;
  TransportRelease pad_sprite;
  int *party_member;
  ListNode *party_node;
  TransportRelease destination_blip;
  TransportRelease horizontal_beam;
  TransportRelease vertical_beam;
  TransportRelease destination_map;
  Object *stowed_item;
  Object *carried_item;
  ListNode *away_equip_node;
  int *required_crew;
  TransportWindowEvent event;
};

/** @brief Transporter room main mode handler: allocates the full-screen window and opens transp.mrg,
 *  resets transporter pad/UI state, updates the tricorder's availability, runs the transporter UI
 *  loop (or auto-beam path for world 6), commits the chosen away team and equipment to g_vmstate on
 *  beam-down (result 0x0b) or restores ship lists on cancel, and tears down all allocated resources.
 *  @return Mode exit code (0x0b = beam down to away mission).
 *  @note [dec] DOS VA 0x696db, 2590 bytes. */
int transporter_room_loop(void)
{
  TransportRoomScratch scratch;
  int screen_win;
  int result_code;
  uint slot;
  int win_mem_copy;
  int win_mem;
  int mrg_mem_copy;
  int mrg_mem;
  Object *tricorder;
  ListNode *ship_equip_node;
  int win_cleanup;
  int win_constructed;
  int mrg_constructed;

  /* 1. Allocate the full-screen transporter window and open transp.mrg. */
  win_mem = (int)util_alloc_zeroed(0x38,"..\\bridge\\transprm.cpp",0x768);
  win_mem_copy = win_mem;
  if (win_mem_copy != 0) {
    win_constructed = (int)newwins_1ae45(win_mem,&DAT_0018aa44,0,0,g_screen_width - 1,g_screen_height - 1,0);
  }
  else {
    win_constructed = win_mem_copy;
  }
  screen_win = win_constructed;

  mrg_mem = (int)util_alloc_zeroed(0x10,"..\\bridge\\transprm.cpp",0x76a);
  mrg_mem_copy = mrg_mem;
  if (mrg_mem_copy != 0) {
    mrg_constructed = (int)resmgr_21aa9(mrg_mem,"transp.mrg");
  }
  else {
    mrg_constructed = mrg_mem_copy;
  }
  g_transp_mrg = mrg_constructed;
  awayteam_set_dat_1041b0(0xd);

  /* 2. Reset transporter pads, scroll positions, and UI selection state. */
  for (slot = 0; (int)slot < TRANSP_PAD_COUNT; ++slot) {
    g_transp_pads[slot].crew_obj_id = -1;
    g_transp_pads[slot].pad_state = -1;
    g_transp_pads[slot].sprite_ptr = 0;
  }
  *(undefined4 *)&DAT_00210ac0 = 0;
  *(undefined4 *)&DAT_00210ac4 = 0;
  DAT_00210ad0 = 0;
  *(undefined4 *)&DAT_00210ac8 = 0xffffffff;
  *(undefined4 *)&DAT_00210acc = 0xffffffff;
  DAT_00210a98 = 0;
  DAT_00210a9c = 0;
  DAT_00210a84 = 0;
  DAT_00210a88 = 0;
  g_transporter_dst_scroll = 0;
  g_transporter_dst_count = 0;
  DAT_00210a3c = 0;
  DAT_00161314 = 3;
  DAT_00210ab8 = 0;
  DAT_00210abc = 0;
  g_transp_list_mode = 0x10b;
  DAT_0016131c = 0xffffffff;
  *(undefined2 *)&DAT_00210ab2 = 0xffff;
  *(undefined2 *)&DAT_00210ab4 = 0xffff;
  awaycurs_install_cursor(0,0xffffffff);

  /* 3. Ensure object 0x7003 (tricorder) is absent in world 3 and present in all other worlds. */
  tricorder = (Object *)object_find(TRANSP_OBJ_TRICORDER);
  if (tricorder != 0) {
    tricorder->flags |= 0x20;
  }
  if (g_vmstate->beamWorld == TRANSP_WORLD_NO_TRICORD) {
    g_vmstate->shipInventory = lists_find_prev(g_vmstate->shipInventory, tricorder);
  }
  else if (lists_find_node(g_vmstate->shipInventory, tricorder) == 0) {
    g_vmstate->shipInventory = lists_append(g_vmstate->shipInventory, tricorder);
  }

  /* 4. Run either the world-6 auto-beam path or the full interactive transporter room UI. */
  if (g_vmstate->beamWorld == TRANSP_WORLD_AUTO_BEAM) {
    DAT_00210a4c = 0;
    DAT_00210a48 = 0;
    DAT_00210a44 = 0;
    DAT_00210a58 = 0;
    DAT_00210a50 = 0;
    DAT_00210a5c = 0;
    DAT_00210a2c = 0;
    DAT_00210a30 = 0;
    transprm_sprite_obj();
    away_ui_build();
    result_code = transprm_6a559(0);
  }
  else {
    cpputils_1499c("transp.rm",0x23);
    awayteam_update_span_bounds(0,0,g_screen_width - 1,g_screen_height - 1);
    sounds_load_ambient_track("bridgamb.rac",1,0,0x3fff);
    for (slot = 0; slot < TRANSP_SOUND_COUNT; ++slot) {
      g_transp_sounds[slot].handle = (undefined4)sound_load_sample(g_transp_sounds[slot].filename,0,g_transp_sounds[slot].flag);
    }
    transprm_build_room_controls(screen_win);
    transprm_sprite_obj();
    away_ui_build();
    scratch.event.argument = 1;
    transprm_68355(0, (int)&scratch.event, 0);
    result_code = transprm_6a559(g_difficulty);
    if (g_difficulty != 0 || result_code == 1) {
      result_code = newwins_run_window_events(screen_win, 2);
    }
    else if (g_difficulty == 0) {
      /* Let the Ensign briefing animation finish before beaming. */
      while (DAT_00161320 == 1 && DAT_00210a38 != 0 &&
             (sttng_142c8(DAT_00210a38) & 1) == 0) {
        newwins_run_window_events(&DAT_0018aa44, 0);
        sprite_2769f();
        transprm_6810a(0, 0, 0);
        sounds_sound_confused();
      }
    }
  }

  /* 5. Commit the away team on beam-down (0x0b), or merge lists back into ship inventory on cancel. */
  if (result_code == TRANSP_RESULT_BEAM_DOWN) {
    for (slot = 0; (int)slot < TRANSP_PAD_COUNT; ++slot) {
      while ((g_transp_pads[slot].sprite_ptr != 0 &&
             awayteam_3cc3c(g_transp_pads[slot].sprite_ptr) != 0)) {
        newwins_run_window_events(&DAT_0018aa44,0);
        transprm_6810a(0,0,0);
        sprite_2769f();
      }
    }
    if (g_vmstate->beamWorld != TRANSP_WORLD_AUTO_BEAM) {
      transprm_6955c();
    }
    awaycurs_select_cursor(0xffffffff,0);
    awaycurs_idle_cursor_timer(1);
    g_vmstate->selectedId = object_first_crew(g_transp_crew_away);
    g_vmstate->selected = (Object *)object_find(g_vmstate->selectedId);

    /* On Lieutenant difficulty, missing a recommended crew member raises away difficulty. */
    if (g_difficulty == 1) {
      scratch.required_crew = (int *)((char *)&g_mission_crew + (g_vmstate->beamWorld - 1) * 0x18);
      while (*scratch.required_crew != -1) {
        if (lists_find_node((void *)g_transp_crew_away, object_find(*scratch.required_crew)) == 0) {
          break;
        }
        scratch.required_crew++;
      }
      if (*scratch.required_crew == -1) {
        *(int *)&g_vmstate->field_0xe4 = 0;
      }
      else {
        *(int *)&g_vmstate->field_0xe4 = 2;
      }
    }
    else {
      *(int *)&g_vmstate->field_0xe4 = g_difficulty;
    }

    if (g_vmstate->beamWorld != TRANSP_WORLD_AUTO_BEAM) {
      transprm_694db();
    }
    transprm_6a7fe();
    transprm_69673(g_transp_crew_avail);
    transprm_69673(g_transp_crew_away);
    transprm_69673(g_transp_equip_away);
    transprm_69673(g_transp_equip_avail);
    g_vmstate->crewAboard = (void *)g_transp_crew_avail;
    g_vmstate->awayTeam = (void *)g_transp_crew_away;
    g_vmstate->inventory = (void *)g_transp_equip_away;
    g_vmstate->shipInventory = (void *)g_transp_equip_avail;
    scratch.away_equip_node = (ListNode *)g_vmstate->inventory;
    while (scratch.away_equip_node != 0) {
      scratch.carried_item = (Object *)scratch.away_equip_node->data;
      scratch.carried_item->flags |= 0x40;
      scratch.away_equip_node = scratch.away_equip_node->next;
    }
  }
  else {
    transprm_69673(g_transp_crew_avail);
    transprm_69673(g_transp_crew_away);
    transprm_69673(g_transp_equip_away);
    transprm_69673(g_transp_equip_avail);
    /* Preserve the DOS cancellation check before merging the inventories. */
    if ((result_code & 0xff) != 0xff00) {
      g_vmstate->crewAboard = (void *)lists_2b5a2((void *)g_transp_crew_avail,(void *)g_transp_crew_away);
      g_vmstate->shipInventory = (void *)lists_2b5a2((void *)g_transp_equip_avail,(void *)g_transp_equip_away);
    }
  }

  /* Clear the carried bit (0x40) on all equipment left on the ship. */
  for (ship_equip_node = (ListNode *)g_vmstate->shipInventory; ship_equip_node != 0;
      ship_equip_node = ship_equip_node->next) {
    scratch.stowed_item = (Object *)ship_equip_node->data;
    scratch.stowed_item->flags &= 0xbf;
  }

  /* 6. Release transporter UI sprites, pad sprites, sound samples, transp.mrg, and window. */
  if (DAT_00210a24 != 0) {
    scratch.destination_map.object = DAT_00210a24;
    if (scratch.destination_map.object != 0) {
      scratch.destination_map.result = util_free(sprite_destroy(scratch.destination_map.object, 0));
    }
    else {
      scratch.destination_map.result = 0;
    }
    scratch.vertical_beam.object = DAT_00210a28;
    if (scratch.vertical_beam.object != 0) {
      scratch.vertical_beam.result = util_free(sprite_destroy(scratch.vertical_beam.object, 0));
    }
    else {
      scratch.vertical_beam.result = 0;
    }
    scratch.horizontal_beam.object = DAT_00210a34;
    if (scratch.horizontal_beam.object != 0) {
      scratch.horizontal_beam.result = util_free(sprite_destroy(scratch.horizontal_beam.object, 0));
    }
    else {
      scratch.horizontal_beam.result = 0;
    }
    scratch.destination_blip.object = DAT_00210a38;
    if (scratch.destination_blip.object != 0) {
      scratch.destination_blip.result = util_free(sprite_destroy(scratch.destination_blip.object, 0));
    }
    else {
      scratch.destination_blip.result = 0;
    }
    DAT_00210a24 = 0;
    DAT_00210a28 = 0;
    DAT_00210a34 = 0;
    DAT_00210a38 = 0;
  }
  g_transp_crew_avail = g_transp_equip_avail = g_transp_equip_away = g_transp_crew_away = 0;

  for (slot = 0; (int)slot < TRANSP_PAD_COUNT; ++slot) {
    if (g_transp_pads[slot].sprite_ptr != 0) {
      for (scratch.party_node = (ListNode *)g_vmstate->awayTeam; scratch.party_node != 0;
          scratch.party_node = scratch.party_node->next) {
        scratch.party_member = (int *)scratch.party_node->data;
        if (g_transp_pads[slot].crew_obj_id == *scratch.party_member) {
          *(unsigned int *)&scratch.party_node->field_0x4 = slot;
          break;
        }
      }
      scratch.pad_sprite.object = g_transp_pads[slot].sprite_ptr;
      if (scratch.pad_sprite.object != 0) {
        scratch.pad_sprite.result = util_free(sprite_destroy(scratch.pad_sprite.object, 0));
      }
      else {
        scratch.pad_sprite.result = 0;
      }
      g_transp_pads[slot].sprite_ptr = 0;
    }
  }
  for (slot = 0; slot < TRANSP_SOUND_COUNT; ++slot) {
    if (g_transp_sounds[slot].handle != 0) {
      sound_free_sample(g_transp_sounds[slot].handle);
    }
    g_transp_sounds[slot].handle = 0;
  }
  if (DAT_00210a2c != 0) {
    scratch.room_door.object = DAT_00210a2c;
    if (scratch.room_door.object != 0) {
      scratch.room_door.result = util_free(sprite_destroy(scratch.room_door.object, 0));
    }
    else {
      scratch.room_door.result = 0;
    }
  }
  if (DAT_00210a30 != 0) {
    scratch.transporter_door.object = DAT_00210a30;
    if (scratch.transporter_door.object != 0) {
      scratch.transporter_door.result = util_free(sprite_destroy(scratch.transporter_door.object, 0));
    }
    else {
      scratch.transporter_door.result = 0;
    }
  }
  if (g_transp_mrg != 0) {
    scratch.archive.object = g_transp_mrg;
    if (scratch.archive.object != 0) {
      scratch.archive.result = util_free(resmgr_free_entry_data(scratch.archive.object, 0));
    }
    else {
      scratch.archive.result = 0;
    }
    g_transp_mrg = 0;
  }
  win_cleanup = screen_win;
  if (win_cleanup != 0) {
    scratch.window_release = util_free(newwins_1af91(win_cleanup, 0));
  }
  else {
    scratch.window_release = 0;
  }
  return (short)result_code;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x6a0f9, 106 bytes. */
undefined * transprm_6a0f9(char *param_1)

{
  
  strcpy(&DAT_002109e0,param_1);
  while( true ) {
    if ((int)awayteam_33d30((Menu *)&DAT_002109e0,strlen(&DAT_002109e0)) < 0x96) break;
    *(undefined1 *)((int)&DAT_002109dc + strlen(&DAT_002109e0) + 3) = 0;
  }
  return &DAT_002109e0;
}

/** @brief Populates the transporter equipment and crew lists, creates their preview sprites, and updates phaser charge.
 *  @note [asm] DOS VA 0x6a163, 876 bytes. */
void transprm_sprite_obj(void)
{
  Menu *tricorder;
  int i;
  Menu *list_node;
  undefined4 *item_obj;
  int *phaser_map;
  int hide_tricorder;
  Menu *obj_handle;

  DAT_00210a90 = (undefined4)(g_vmstate->shipInventory);
  DAT_00210a94 = 0;
  obj_handle = (Menu *)object_find(0x7002);
  if (lists_find_node(DAT_00210a90, (Object *)obj_handle) != (int *)0) {
    DAT_00210a90 = (undefined4)((Menu *)lists_find_prev(DAT_00210a90, obj_handle));
  }
  hide_tricorder = 1;
  phaser_map = loader_load_phaser_map(g_vmstate->beamWorld);
  if (phaser_map != (int *)0) {
    for (i = 0; i < *phaser_map; ++i) {
      if (phaser_map[i + 1] >> 0x10 != 0) {
        hide_tricorder = 0;
        break;
      }
    }
    sprite_free(phaser_map, "..\\bridge\\transprm.cpp", 0x889);
  }
  if (hide_tricorder) {
    tricorder = (Menu *)object_find(0x7003);
    if (lists_find_node(DAT_00210a90, (Object *)tricorder) != (int *)0) {
      DAT_00210a90 = (undefined4)((Menu *)lists_find_prev(DAT_00210a90, tricorder));
    }
  }
  for (list_node = (Menu *)DAT_00210a90; list_node != (Menu *)0;
       list_node = *(Menu **)((int)&list_node->field5_0x6 + 2)) {
    item_obj = *(undefined4 **)list_node;
    *(undefined1 *)(item_obj + 0xc) = 0xff;
    *(byte *)(item_obj + 1) |= 0x40;
    DAT_00210a94 = (int)DAT_00210a94 + 1;
    *(int **)&list_node->field_0x4 =
        (int *)new("..\\bridge\\transprm.cpp", 0x89a) NEW_sprite_23ce6_b8(newwins_1cb23(*item_obj), 0);
    sprite_24090(*(undefined4 *)&list_node->field_0x4);
    mono_print("SPRITE FOR OBJ: %x\n", **(undefined4 **)list_node);
  }
  DAT_00210a8c = 0;
  DAT_00210a80 = (undefined4)(g_vmstate->crewAboard);
  for (list_node = (Menu *)DAT_00210a80; list_node != (Menu *)0;
       list_node = *(Menu **)((char *)list_node + 8)) {
    Object *crew = *(Object **)list_node;
    DAT_00210a8c = (int)DAT_00210a8c + 1;
    *(int **)((char *)list_node + 4) =
        (int *)new("..\\bridge\\transprm.cpp", 0x8a9) NEW_sprite_23ce6_b8(newwins_1cb23(crew->id), 0);
    sprite_24090(*(undefined4 *)((char *)list_node + 4));
    crew->region = 0xffffffff;
    if (crew->phaser != (void *)0) {
      if (*(signed char *)((char *)crew->phaser + 7) < *(signed char *)((char *)crew->phaser + 6)) {
        int recharge = (int)(g_game_clock - *(int *)((char *)crew->phaser + 0x20)) / 0x4434;
        if (*(int *)((char *)crew->phaser + 6) >> 0x18 < recharge + (*(int *)((char *)crew->phaser + 4) >> 0x18)) {
          *(signed char *)((char *)crew->phaser + 7) += (signed char)recharge;
        } else {
          *(signed char *)((char *)crew->phaser + 7) = *(signed char *)((char *)crew->phaser + 9) + 3;
        }
        if (g_vmstate->beamWorld == 6) {
          *(undefined1 *)((char *)crew->phaser + 7) = *(undefined1 *)((char *)crew->phaser + 6);
        }
        if (*(signed char *)((char *)crew->phaser + 6) < *(signed char *)((char *)crew->phaser + 7)) {
          *(undefined1 *)((char *)crew->phaser + 7) = *(undefined1 *)((char *)crew->phaser + 6);
        }
        diff_record_phaser(crew);
      }
      *(int *)((char *)crew->phaser + 0x20) = g_game_clock;
    }
  }
}

/** @brief Returns the truncated display name of the Nth item in the available equipment list.
 *  @note [asm] DOS VA 0x6a4cf, 69 bytes. */
undefined * transprm_6a4cf(undefined4 index)
{
  int obj;
  int *node;

  node = (int *)lists_nth(DAT_00210a90, index);
  obj = *node;
  return transprm_6a0f9((char *)(obj + 0x48));
}

/** @brief Returns the truncated display name of the Nth member in the available crew list.
 *  @note [asm] DOS VA 0x6a514, 69 bytes. */
undefined * transprm_6a514(undefined4 index)
{
  int obj;
  int *node;

  node = (int *)lists_nth(DAT_00210a80, index);
  obj = *node;
  return transprm_6a0f9((char *)(obj + 0x48));
}

undefined4 transprm_6a559(int param_1)

{
  int local_14;
  int *local_1c;
  undefined4 *local_20;
  undefined4 local_24;
  int local_28;
  int local_2c;
  int local_30;
  uint extraout_var;
  bool bVar2;
  int iVar1;
  
  speeches_663e5(0x7003);
  speeches_663e5(0x7001);
  iVar1 = g_vmstate->beamWorld;
  if ((iVar1 == -1) || (g_vmstate->beamWorld == 0)) {
    DAT_00210a40 = 0;
    local_24 = 1;
  }
  else {
    DAT_00210a40 = 1;
    awaycurs_idle_cursor_timer(1);
    if (param_1 != 2) {
      local_28 = 0;
      for (local_1c = (int *)(&g_mission_crew + (iVar1 + -1) * 0x18); *local_1c != -1;
          local_1c = local_1c + 1) {
        local_14 = 0;
        for (local_20 = (undefined4 *)(DAT_00210a80); local_20 != (undefined4 *)0x0;
            local_20 = (undefined4 *)local_20[2]) {
          if (*(int *)*local_20 == *local_1c) {
            transprm_picard_spt(local_14,local_28);
            if (*(int *)(&DAT_00160f88 + local_28 * 0x20) != 0) {
              sprite_24090(*(undefined4 *)(&DAT_00160f88 + local_28 * 0x20));
              local_28 = local_28 + 1;
            }
            break;
          }
          local_14 = local_14 + 1;
        }
      }
      local_28 = 0;
      local_1c = (int *)(&g_mission_crew + (iVar1 + -1) * 0x18);
LAB_0006a68c:
      if (*local_1c != -1) {
        if (*(int *)(&DAT_00160f88 + local_28 * 0x20) != 0) {
          transprm_66995(local_28,1);
          local_30 = transprm_6a910(*(undefined4 *)(&DAT_00160f88 + local_28 * 0x20));
          local_2c = 0;
          do {
            if (transprm_6a910(*(undefined4 *)(&DAT_00160f88 + local_28 * 0x20)) != local_30) {
              local_30 = transprm_6a910(*(undefined4 *)(&DAT_00160f88 + local_28 * 0x20));
              if (0x13 < local_2c) break;
              bVar2 = awayteam_3cc3c(*(undefined4 *)(&DAT_00160f88 + local_28 * 0x20));
              local_2c = local_2c + 1;
              if ((int)(bVar2) == 0) goto code_r0x0006a72e;
            }
            newwins_run_window_events(&DAT_0018aa44,0);
            transprm_6810a(0,0,0);
          } while( true );
        }
        goto LAB_0006a769;
      }
      for (local_1c = (int *)(&PTR_DAT_001611b0)[(iVar1 + -1) * 6]; *local_1c != -1;
          local_1c = local_1c + 1) {
        local_14 = 0;
        for (local_20 = (undefined4 *)(DAT_00210a90); local_20 != (undefined4 *)0x0;
            local_20 = (undefined4 *)local_20[2]) {
          if (*(int *)*local_20 == *local_1c) {
            speeches_662a2(local_14,0);
            break;
          }
          local_14 = local_14 + 1;
        }
      }
    }
    awaycurs_idle_cursor_timer(0);
    local_24 = 0xb;
  }
  return local_24;
code_r0x0006a72e:
  sprite_24492(*(undefined4 *)(&DAT_00160f88 + local_28 * 0x20),0x18);
LAB_0006a769:
  local_28 = local_28 + 1;
  local_1c = local_1c + 1;
  goto LAB_0006a68c;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x181688.
 *  @note DOS VA 0x6a7fe, 100 bytes. */
void transprm_6a7fe(void)

{
  Menu *local_18;
  int *local_14;
  
  for (local_18 = (Menu *)(DAT_00210aa8); local_18 != (Menu *)0x0;
      local_18 = *(Menu **)((int)&local_18->field5_0x6 + 2)) {
    awayteam_3986f(**(undefined4 **)local_18);
  }
  local_14 = object_find(0x7002);
  DAT_00210aa8 = (undefined4)((Menu *)lists_append(DAT_00210aa8,local_14));
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x6a910, 34 bytes. */
undefined4 transprm_6a910(int param_1)

{
  return *(undefined4 *)(param_1 + 0x90);
}
