/** @file transprm.cpp */


#include "colors.h"
#include "codes.h"
#include "platform.h"
#include "types.h"
#include "transp_pad.h"
#include "transp_sounds.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "panel.h"
#include "clip_rect.h"
#include "runtime.h"
#include "lists.h"
#include "adminmnu.h"
#include "astro.h"
#include "awaycurs.h"
#include "awayteam.h"
#include "cpputils.h"
#include "crt.h"
#include "diff.h"
#include "energize.h"
#include "loader.h"
#include "lowlevel.h"
#include "object.h"
#include "sounds.h"
#include "speeches.h"
#include "trace.h"
#include "transprm.h"
#include "util.h"
#include "string_casts.h"
#include "newwins.h"
#include "win_handler.h"
#include "sprite.h"
#include "resmgr.h"
#define DOUBLE_CLICK_TICKS 0x7d         /**< two clicks within this many clock units are a double click */

/* Rectangles of the screen: left, top, right, bottom. */
#define SELECTED_PREVIEW 0xcf, 0x126, 0x104, 0x159   /**< the picture of the person or item that is selected in the list */
enum {
  TRANSP_RESULT_BEAM_DOWN  = 0x0b,
  TRANSP_DOOR_OPEN         = 1,    /* speeches_transporter_mode: somebody is near the door */
  TRANSP_DOOR_CLOSED       = 3,
  TRANSP_WORLD_NO_PHASER   = 3,
  TRANSP_WORLD_AUTO_BEAM   = 6,
  TRANSP_PAD_COUNT         = 4,
  TRANSP_PANEL_CREW        = 0x10b,  /* the list that is active, by the left edge of its rows */
  TRANSP_PANEL_EQUIPMENT   = 0x32
};

extern char *g_text_picard_spt[];  /**< DOS 0x161324 */
extern int g_transp_list_mode;
extern int g_transporter_crew_sel;
extern MrgFile *g_transp_mrg;
extern ListNode *g_transporter_crew_list;
extern ListNode *g_transporter_crew_away;
extern "C" int g_screen_width;
extern "C" int g_screen_height;

/** Sound volume setting (read by sound_get_volume / shiploop_get_sound_volume). Lives in the INI/options data area. [asm] (DOS 0x102ac4) */
extern int g_sound_volume;  /**< DOS 0x102ac4 */

/** Main screen window record pumped by newwins_run_window_events (boot legal screen, energize effect, ...). [inf] (DOS 0x18aa44) */
extern NewwinsWindow g_main_window;  /**< DOS 0x18aa44 */

/** Sprite list/manager passed to sprite_update_all. [inf] (DOS 0x20fa10) */
#include "sprite_table.h"


/** Frame/state counter of the transporter room animation. [inf] (DOS 0x161314) */
extern int g_transporter_anim_state;  /**< DOS 0x161314 */

/** Sprite of the transporter room backdrop. [inf] (DOS 0x210a30) */
extern Sprite *g_transporter_sprite;  /**< DOS 0x210a30 */

/** Window/panel record of the transporter control screen. [inf] (DOS 0x210a4c) */
extern NewwinsWindow *g_transporter_panel;  /**< DOS 0x210a4c */

/** Destination-list button of the transporter screen. [inf] (DOS 0x210a84) */
extern int g_transporter_crew_scroll;  /**< DOS 0x210a84 */

/** Which of the source/destination lists is currently active. [inf] (DOS 0x16131c) */
extern int g_transporter_picked_row;  /**< DOS 0x16131c */

/** Head of the 'beam from' name list (TransporterListNode chain). [inf] (DOS 0x210a90) */
extern ListNode *g_transporter_src_list;  /**< DOS 0x210a90 */

/** Number of entries in the source list. [inf] (DOS 0x210a94) */
extern int g_transporter_src_count;  /**< DOS 0x210a94 */

/** Scroll offset of the source list. [inf] (DOS 0x210a98) */
extern int g_transporter_src_scroll;  /**< DOS 0x210a98 */

/** Selected row of the source list. [inf] (DOS 0x210a9c) */
extern int g_transporter_src_sel;  /**< DOS 0x210a9c */

/** Head of the 'beam to' name list. [inf] (DOS 0x210aa8) */
extern ListNode *g_transporter_dst_list;  /**< DOS 0x210aa8 */

/** Set when Crusher on a pad brought the medical kit. (DOS 0x210ab8) */
extern int g_transporter_medkit_taken;  /**< DOS 0x210ab8 */

/** Set when Crusher on a pad brought the medical tricorder. (DOS 0x210abc) */
extern int g_transporter_medtricorder_taken;  /**< DOS 0x210abc */

#include "bridge_sounds.h"
#include "object_codes.h"
#define DOOR_MENU_ITEMS 3
#define ENTER_STEPS 6                    /**< places on the way up to a pad, */
#define EXIT_STEPS 4                     /**< and on the way down */
#define CLICK_ONLY 1                     /**< g_transporter_click_pending: which list was clicked */
#define DRAG_STORE_ITEM 2
#define MARKER_STEP 3
#define SLIDERS 3                        /**< the energize control: three sliders go up together, */
#define SLIDER_BOTTOM 396
#define SLIDER_TOP 292
#define SLIDER_STEP 3
#define SLIDER_DELAY 3
#define GAP_BOTTOM 361                   /**< and jump over the gap in the middle of their track */
#define GAP_TOP 346
#define MARKER_COLUMN 0xeb               /**< the scan's marker that moves down starts here, */
#define MARKER_TOP 0x129
#define MARKER_ROW 0x19e                 /**< and the one that moves right starts here */
#define MARKER_LEFT 0x33
#define WALK_FRAMES 20                   /**< pictures of a walk to wait for before the next of the team follows */
#define DRAG_PAD_ITEM 3                  /**< g_transporter_click_pending: an item is dragged from the pads */
#define RECOVERED_HEALTH 3               /**< a stunned one who has rested gets up with this much above the limit */
enum TransporterPadPlace { PAD_FAR_LEFT, PAD_FAR_RIGHT, PAD_INNER_LEFT, PAD_INNER_RIGHT };   /* index of g_transp_pads */
#define LIST_ROW_HEIGHT 23
#define SLIDER_LEFT 0x1a6                /**< of the three energize sliders */
#define SLIDER_SPACING 0x2e

/* Places on the screen: left, top, right, bottom (or left, top). */
#define MAP_RIGHT_BUTTON 7, 0x47, 0x34, 0x86
#define MAP_LEFT_BUTTON 7, 0xc, 0x34, 0x4b
#define SCROLL_BUTTONS 0xd0, 5, 0x104, 0x39
#define SCROLL_AREA 0xcb, 7, 0xff, 0x38
#define SELECTION_UP_BUTTON 0xd2, 0x47, 0x101, 0x5e
#define SELECTION_DOWN_BUTTON 0xd2, 0x5f, 0x101, 0x76
#define ENERGIZE_BAR 0x1a2, 3, 0x21e, 0x77
#define PAD_ITEM_ROW 0x47, 0x88, 0x23a, 0xb7     /**< what is beamed down */
#define ITEMS_LEFT_BUTTON 0x129, 0x88, 0x140, 0xbc
#define ITEMS_RIGHT_BUTTON 0x141, 0x88, 0x15a, 0xbc
#define LISTS_AREA 0x32, 300, 0x1a1, 0x19e
#define DOOR_MENU 0, 0x6f
#define LIST_ROWS 5                     /**< rows of the crew list and of the inventory */
#define PAD_ITEMS 8                     /**< places for what is beamed down */

/** Pictures of the transporter room's archive. */
enum TransporterPicture {
  PIC_SELECTION_UP, PIC_SELECTION_UP_PRESSED, PIC_SELECTION_UP_DISABLED, PIC_SELECTION_DOWN,
  PIC_SELECTION_DOWN_PRESSED, PIC_SELECTION_DOWN_DISABLED, PIC_DESTINATIONS_UP,
  PIC_DESTINATIONS_UP_PRESSED, PIC_DESTINATIONS_UP_DISABLED, PIC_DESTINATIONS_DOWN,
  PIC_DESTINATIONS_DOWN_PRESSED, PIC_DESTINATIONS_DOWN_DISABLED, PIC_SLIDER, PIC_EMPTY_ITEM,
  PIC_PEOPLE, PIC_PEOPLE_SELECTED, PIC_MAP, PIC_MAP_SELECTED
};
#define SCAN_FRAME_UNITS 0x14          /**< clock units between two steps of the target scan, 15 a second */


/** Counter of active transporter operations (decremented as they finish). [inf] (DOS 0x210a8c) */
extern int g_transporter_crew_count;  /**< DOS 0x210a8c */


/** Non-zero when the transporter room is operational. [inf] (DOS 0x161320) */
extern int g_transporter_enabled;  /**< DOS 0x161320 */

/** The way onto a pad and off it again; transprm_walk_crew fills in the ends for the pad. */
extern SpriteWaypoint g_pad_enter_path[6];  /**< DOS 0x160fec */
extern SpriteWaypoint g_pad_exit_path[4];   /**< DOS 0x16104c */
extern PopupMenuRow g_transporter_door_menu[3];  /**< DOS 0x161348: where the room's door leads */

/** The lines between the rows of the two lists. [inf] (DOS 0x161280) */
extern int g_transporter_row_y[];  /**< DOS 0x161280 */


/** Non-zero while a beam is in progress. [inf] (DOS 0x210a3c) */
extern Sprite *g_transporter_preview_sprite;  /**< DOS 0x210a3c */

/** Transporter button A (flag +0x15 |= 0x10). [inf] (DOS 0x210a54) */
extern NewwinsButton *g_transporter_selection_up_button;  /**< DOS 0x210a54 */

/** Transporter button B. [inf] (DOS 0x210a58) */
extern NewwinsButton *g_transporter_selection_down_button;  /**< DOS 0x210a58 */

/** The lines between the items that the team takes along. [inf] (DOS 0x161298) */
extern int g_transporter_item_x[];  /**< DOS 0x161298: the edges of the items' boxes, left to right, on both sides of the arrows */
#define FIRST_RIGHT_BOX 5                   /**< of g_transporter_item_x: the boxes right of the arrows begin here */


/** Transporter button C. [inf] (DOS 0x210a5c) */
extern NewwinsButton *g_transporter_destinations_up_button;  /**< DOS 0x210a5c */

/** Transporter button D. [inf] (DOS 0x210a60) */
extern NewwinsButton *g_transporter_destinations_down_button;  /**< DOS 0x210a60 */

/** Game clock of the last click on pad area A (debounce 0x7d ticks). [inf] (DOS 0x210ac0) */
extern int g_transporter_equipment_click_time;  /**< DOS 0x210ac0 */

/** Set to 1 when a transporter click is waiting to be handled. [inf] (DOS 0x210ab0) */
extern char g_transporter_click_pending;  /**< DOS 0x210ab0 */

/** Mouse X of the pending click (word). [inf] (DOS 0x210ab2) */
extern short g_transporter_click_x;  /**< DOS 0x210ab2 */

/** Mouse Y of the pending click (word). [inf] (DOS 0x210ab4) */
extern short g_transporter_click_y;  /**< DOS 0x210ab4 */

/** Cleared when a click has been processed. [inf] (DOS 0x210a7c) */
extern int g_transporter_click_handled;  /**< DOS 0x210a7c */

/** Game clock of the last click on area B. [inf] (DOS 0x210ac4) */
extern int g_transporter_crew_click_time;  /**< DOS 0x210ac4 */

/** Per-crew voice id table used for the "fe09%04x.vac" file name. [inf] (DOS 0x16125c) */
extern int g_transporter_crew_voice_ids[];  /**< DOS 0x16125c */

/** Game clock of the last click on area C. [inf] (DOS 0x210ac8) */
extern int g_transporter_pad_click_time;  /**< DOS 0x210ac8 */



/** Game clock of the last click on area D. [inf] (DOS 0x210acc) */
extern int g_transporter_destination_click_time;  /**< DOS 0x210acc */

/** Pad area window (position at +0x1e/+0x20). [inf] (DOS 0x210a50) */
extern NewwinsWindow *g_transporter_pad_window;  /**< DOS 0x210a50 */

/** Where the button was pressed on the energize bar, -1 for nowhere. [asm] (DOS 0x2109dc) */
struct DragStart { short x, y; };
extern DragStart g_transporter_selected_id;  /**< DOS 0x2109dc */

/** Non-zero when an item is selected. [inf] (DOS 0x210a40) */
extern int g_transporter_selection_valid;  /**< DOS 0x210a40 */

/** Sound handle A tested by sprite_get_flags. [inf] (DOS 0x210a38) */
extern Sprite *g_transporter_blip_sprite;  /**< DOS 0x210a38 */

/** Sound handle B tested by sprite_get_flags. [inf] (DOS 0x210a24) */
extern Sprite *g_transporter_map_sprite;  /**< DOS 0x210a24 */

/** Deadline of the next animation step. [inf] (DOS 0x210ad0) */
extern int g_transporter_anim_deadline;  /**< DOS 0x210ad0 */

/** Source slot position. [inf] (DOS 0x210a64) */
extern int g_transporter_src_pos;  /**< DOS 0x210a64 */

/** Source slot target position. [inf] (DOS 0x210a68) */
extern int g_transporter_src_target;  /**< DOS 0x210a68 */

/** Source slot sprite. [inf] (DOS 0x210a34) */
extern Sprite *g_transporter_src_sprite;  /**< DOS 0x210a34 */

/** Where the two marks of the map stop, for each world. [asm] (DOS 0x1612c0) */
struct MapMarkPlace { short destination, source; };
extern MapMarkPlace g_transporter_slot_pos_table[];  /**< DOS 0x1612c0 */

/** Transporter animation flag A. [inf] (DOS 0x210a74) */
extern int g_transporter_src_marker_arrived;  /**< DOS 0x210a74 */

/** Transporter animation flag B. [inf] (DOS 0x210a78) */
extern int g_transporter_dst_marker_arrived;  /**< DOS 0x210a78 */

/** Destination slot position. [inf] (DOS 0x210a6c) */
extern int g_transporter_dst_pos;  /**< DOS 0x210a6c */

/** Destination slot target position. [inf] (DOS 0x210a70) */
extern int g_transporter_dst_target;  /**< DOS 0x210a70 */

/** Destination slot sprite. [inf] (DOS 0x210a28) */
extern Sprite *g_transporter_dst_sprite;  /**< DOS 0x210a28 */

/** A sound of the transporter room. */
/** The looping hum of the transporter. */


/** Label window A (position at +0x1e/+0x20). [inf] (DOS 0x210a44) */
extern NewwinsWindow *g_transporter_map_left_button;  /**< DOS 0x210a44 */

/** Label window B. [inf] (DOS 0x210a48) */
extern NewwinsWindow *g_transporter_map_right_button;  /**< DOS 0x210a48 */

/** Room door button record. [inf] (DOS 0x210a2c) */
extern Sprite *g_transporter_room_door;  /**< DOS 0x210a2c */

/** Transporter state flag tested by transprm_animate_sliders. [inf] (DOS 0x161310) */

/** Name buffer of the selected crew member. [inf] (DOS 0x2109e0) */
extern byte g_transporter_name_buf[];  /**< DOS 0x2109e0 */

extern int g_transporter_dst_scroll; /**< DOS 0x210aa0. First visible slot in the transporter destination list. */
extern int g_transporter_dst_count; /**< DOS 0x210aa4. Number of transporter destinations. */


/** @brief Assigns a crew member from the available list onto a transporter pad slot and spawns their sprite.
 *  @note [asm] DOS VA 0x6659e, 492 bytes. */
void transprm_pad_assign_crew(int list_index, int pad_slot)
{
  ListNode *list_node;
  Object *member;
  ListNode *copied_node;

  g_transporter_crew_count = g_transporter_crew_count - 1;
  list_node = lists_nth(g_transporter_crew_list, list_index);
  member = (Object *)list_node->data;
  copied_node = lists_copy_node(lists_find_node(g_transporter_crew_list, member));
  g_transporter_crew_away = lists_concat(g_transporter_crew_away, copied_node);
  g_transporter_crew_list = lists_remove(g_transporter_crew_list, member);
  if (g_transporter_crew_count <= g_transporter_crew_scroll + LIST_ROWS - 1) {
    g_transporter_crew_scroll = g_transporter_crew_count - LIST_ROWS;
  }
  if (g_transporter_crew_sel >= g_transporter_crew_count) {
    g_transporter_crew_sel = g_transporter_crew_count - 1;
  }
  g_transp_pads[pad_slot].crew_obj_id = member->id;
  if (g_vmstate->beamWorld != WORLD_UNITY_DEVICE) {
    g_transp_pads[pad_slot].sprite =
        new("..\\bridge\\transprm.cpp", 0x259) Sprite(g_text_picard_spt[member->id], 1);
    g_transp_pads[pad_slot].sprite->set_object(member);
    g_transp_pads[pad_slot].sprite->place_at(g_transp_pads[pad_slot].center_x,
                 g_transp_pads[pad_slot].center_y, 0);
    g_transp_pads[pad_slot].sprite->set_scale(g_transp_pads[pad_slot].scale);
    g_transp_pads[pad_slot].sprite->set_animation(ANIM_ON_PAD);
  }
  if (member->id == CREW_CRUSHER) {
    if (g_transporter_medkit_taken == 0) {
      speeches_item_take_by_id(OBJECT_MEDICAL_KIT);
    }
    if (g_transporter_medtricorder_taken == 0) {
      speeches_item_take_by_id(OBJECT_MEDICAL_TRICORDER);
    }
  }
  g_transporter_panel->flags |= WIN_UNCOVERED;
}

/** @brief Removes a crew member from a transporter pad slot, destroys their sprite, and returns them to the crew list.
 *  @note [asm] DOS VA 0x6678a, 363 bytes. */
void transprm_pad_clear(int pad_slot)
{
  ListNode *node;
  ListNode *copied_node;
  Object *member;
  int search_id;

  copied_node = 0;
  g_transporter_crew_count = g_transporter_crew_count + 1;
  search_id = (g_transp_pads[pad_slot].crew_obj_id == -1)
                  ? g_transp_pads[pad_slot].leaving_obj_id
                  : g_transp_pads[pad_slot].crew_obj_id;
  for (node = g_transporter_crew_away; node != 0; node = node->next) {
    member = (Object *)node->data;
    if (member->id == search_id) {
      copied_node = node;
      break;
    }
  }
  copied_node = lists_copy_node(node);
  g_transporter_crew_list = lists_concat(g_transporter_crew_list, copied_node);
  g_transporter_crew_away = lists_remove(g_transporter_crew_away, member);
  g_transp_pads[pad_slot].leaving_obj_id = -1;
  g_transp_pads[pad_slot].crew_obj_id = -1;
  delete g_transp_pads[pad_slot].sprite;
  g_transp_pads[pad_slot].sprite = 0;
  if (member->id == CREW_CRUSHER) {
    if (g_transporter_medkit_taken == 0) {
      speeches_item_return_by_id(OBJECT_MEDICAL_KIT);
    }
    if (g_transporter_medtricorder_taken == 0) {
      speeches_item_return_by_id(OBJECT_MEDICAL_TRICORDER);
    }
  }
  g_transporter_panel->flags |= WIN_UNCOVERED;
}

/** @brief Polls all four transporter pad slots to finalize walk-off removals or settle idle pad animations.
 *  @note [asm] DOS VA 0x668f5, 160 bytes. */
void transprm_pads_update(void)
{
  int pad_slot;

  for (pad_slot = 0; pad_slot < TRANSP_PAD_COUNT; ++pad_slot) {
    if (g_transp_pads[pad_slot].crew_obj_id == -1) {
      if (g_transp_pads[pad_slot].sprite != 0) {
        if (g_transp_pads[pad_slot].sprite->has_path() == 0) {
          transprm_pad_clear(pad_slot);
        }
      }
    } else {
      if (g_transp_pads[pad_slot].sprite->has_path() == 0) {
        g_transp_pads[pad_slot].sprite->set_animation(ANIM_ON_PAD);
      }
    }
  }
}

/** @brief Walks a crew sprite onto or off a transporter pad slot along a waypoint path.
 *  @note [asm] DOS VA 0x66995, 584 bytes. */
void transprm_walk_crew(int slot, char entering)
{
  Sprite *pad_sprite;

  pad_sprite = g_transp_pads[slot].sprite;
  if (entering != '\0') {
    g_pad_enter_path[5].x = g_transp_pads[slot].center_x;
    g_pad_enter_path[5].y = g_transp_pads[slot].center_y;
    switch (slot) {
    case PAD_FAR_LEFT:
      g_pad_enter_path[3].direction = 0;
      g_pad_enter_path[4].direction = WALK_TO_LEFT;
      g_pad_enter_path[5].direction = WALK_TO_LEFT;
      break;
    case PAD_FAR_RIGHT:
      g_pad_enter_path[3].direction = WALK_TO_RIGHT;
      g_pad_enter_path[4].direction = WALK_TO_RIGHT;
      g_pad_enter_path[5].direction = WALK_TO_RIGHT;
      break;
    case PAD_INNER_LEFT:
      g_pad_enter_path[3].direction = 0;
      g_pad_enter_path[4].direction = WALK_TO_LEFT;
      g_pad_enter_path[5].direction = WALK_TO_LEFT;
      break;
    case PAD_INNER_RIGHT:
      g_pad_enter_path[3].direction = WALK_TO_RIGHT;
      g_pad_enter_path[4].direction = WALK_TO_RIGHT;
      g_pad_enter_path[5].direction = WALK_TO_RIGHT;
      break;
    }
    g_pad_enter_path[5].scale = (short)(byte)g_transp_pads[slot].scale;
    g_pad_enter_path[4].x = (g_pad_enter_path[5].x - g_pad_enter_path[3].x) / 2 + g_pad_enter_path[3].x;
    g_pad_enter_path[4].y = (g_pad_enter_path[5].y - g_pad_enter_path[3].y) / 2 + g_pad_enter_path[3].y - 5;
    pad_sprite->place_at(g_pad_enter_path[0].x, g_pad_enter_path[0].y, 0);
    speeches_transporter_open();
    pad_sprite->show_sprite();
    pad_sprite->set_path(ENTER_STEPS, g_pad_enter_path, 0);
  } else {
    pad_sprite->show_sprite();
    pad_sprite->set_animation(0);
    g_pad_exit_path[0].x = g_transp_pads[slot].center_x;
    g_pad_exit_path[0].y = g_transp_pads[slot].center_y;
    g_pad_exit_path[0].scale = (byte)g_transp_pads[slot].scale;
    if (slot == PAD_FAR_RIGHT || slot == PAD_INNER_RIGHT) {
      g_pad_exit_path[1].direction = WALK_TO_LEFT;
    } else {
      g_pad_exit_path[1].direction = WALK_TO_RIGHT;
    }
    pad_sprite->place_at(g_pad_exit_path[0].x, g_pad_exit_path[0].y, 0);
    pad_sprite->set_path(EXIT_STEPS, g_pad_exit_path, 0);
  }
  pad_sprite->set_path_callback(0, (void (*)(Object *))transprm_pads_update);
}

/** @brief Redraws the transporter room equipment and crew roster panels, portrait preview, and scroll buttons.
 *  @note [asm] DOS VA 0x66bdd, 1080 bytes. */
int transprm_draw_panels(void)
{
  Sprite *preview_sprite;
  int row;
  ListNode *list_node;

  if (g_transporter_enabled != 0) {
    return EVENT_PASS_ON;
  }
  screen_save_text_state();
  cpputils_fill_rect(SELECTED_PREVIEW, COLOR_BLACK);
  screen_mark_dirty(SELECTED_PREVIEW);
  for (row = 0; row < LIST_ROWS; ++row) {
    cpputils_fill_rect(0x32, g_transporter_row_y[row], 199,
                       g_transporter_row_y[row + 1] - 2, COLOR_BLACK);
    if (row < g_transporter_src_count) {
      if (g_transporter_src_scroll + row == g_transporter_src_sel && g_transp_list_mode == TRANSP_PANEL_EQUIPMENT) {
        list_node = lists_nth(g_transporter_src_list, g_transporter_src_scroll + row);
        if (list_node != 0) {
          preview_sprite = (Sprite *)list_node->extra;
          if (preview_sprite != 0) {
            preview_sprite->place_at(0xeb, 0x159, 0);
            if (g_transporter_preview_sprite != 0) {
              g_transporter_preview_sprite->hide_sprite();
            }
            preview_sprite->show_sprite();
            g_transporter_preview_sprite = preview_sprite;
          }
        }
        screen_select_font(FONT_GREY);
      } else {
        screen_select_font(FONT_BLUE);
      }
      screen_draw_text(0x37, g_transporter_row_y[row] + 5,
                     (const char *)(transprm_equipment_name(g_transporter_src_scroll + row)));
    }
  }
  for (row = 0; row < LIST_ROWS; ++row) {
    cpputils_fill_rect(0x10b, g_transporter_row_y[row], 0x1a0,
                       g_transporter_row_y[row + 1] - 2, COLOR_BLACK);
    if (row < g_transporter_crew_count) {
      if (g_transporter_crew_scroll + row == g_transporter_crew_sel && g_transp_list_mode == TRANSP_PANEL_CREW) {
        list_node = lists_nth(g_transporter_crew_list, g_transporter_crew_scroll + row);
        if (list_node != 0) {
          Object *crew_record = (Object *)list_node->data;
          preview_sprite = (Sprite *)list_node->extra;
          if (preview_sprite != 0) {
            preview_sprite->place_at(0xe7, 0x159, 0);
            if (g_transporter_preview_sprite != 0) {
              g_transporter_preview_sprite->hide_sprite();
            }
            preview_sprite->show_sprite();
            g_transporter_preview_sprite = preview_sprite;
            awayteam_draw_health_bar(0xff, 0x126,
                           (crew_record->phaser->health * 100) /
                               crew_record->phaser->max_health,
                           (crew_record->phaser->stun_health * 100) /
                               crew_record->phaser->max_health);
          }
        }
        screen_select_font(FONT_GREY);
      } else {
        screen_select_font(FONT_BLUE);
      }
      screen_draw_text(0x110, g_transporter_row_y[row] + 5,
                     (const char *)(transprm_crew_name(g_transporter_crew_scroll + row)));
    }
  }
  if (g_transp_list_mode == TRANSP_PANEL_CREW) {
    if (g_transporter_crew_sel == 0) {
      g_transporter_selection_up_button->flags |= WIN_DISABLED;
      if (g_transporter_crew_count <= 1) {
        g_transporter_selection_down_button->flags |= WIN_DISABLED;
      } else {
        g_transporter_selection_down_button->flags &= ~WIN_DISABLED;
      }
    } else {
      g_transporter_selection_up_button->flags &= ~WIN_DISABLED;
      if (g_transporter_crew_count - 1 == g_transporter_crew_sel) {
        g_transporter_selection_down_button->flags |= WIN_DISABLED;
      } else {
        g_transporter_selection_down_button->flags &= ~WIN_DISABLED;
      }
    }
  } else if (g_transporter_src_sel == 0) {
    g_transporter_selection_up_button->flags |= WIN_DISABLED;
    if (g_transporter_src_count <= 1) {
      g_transporter_selection_down_button->flags |= WIN_DISABLED;
    } else {
      g_transporter_selection_down_button->flags &= ~WIN_DISABLED;
    }
  } else {
    g_transporter_selection_up_button->flags &= ~WIN_DISABLED;
    if (g_transporter_src_count - 1 == g_transporter_src_sel) {
      g_transporter_selection_down_button->flags |= WIN_DISABLED;
    } else {
      g_transporter_selection_down_button->flags &= ~WIN_DISABLED;
    }
  }
  g_transporter_selection_up_button->flags |= WIN_REDRAW;
  g_transporter_selection_down_button->flags |= WIN_REDRAW;
  screen_mark_dirty(LISTS_AREA);
  screen_update_frame();
  screen_restore_text_state();
  return EVENT_PASS_ON;
}

/** @brief Moves the selection up one item in the active transporter crew or equipment list.
 *  @note [asm] DOS VA 0x67015, 227 bytes. */
int transprm_selection_up(void)
{
  AudioSample *click_sound;

  click_sound = 0;
  if (g_transp_list_mode == TRANSP_PANEL_CREW) {
    if (g_transporter_crew_sel == g_transporter_crew_scroll) {
      if (g_transporter_crew_scroll > 0) {
        click_sound = g_bridge_sounds[SOUND_BUTTON];
        g_transporter_crew_sel = g_transporter_crew_sel - 1;
        g_transporter_crew_scroll = g_transporter_crew_scroll - 1;
      }
    } else {
      click_sound = g_bridge_sounds[SOUND_BUTTON];
      g_transporter_crew_sel = g_transporter_crew_sel - 1;
    }
  } else {
    if (g_transporter_src_count == 0) {
      g_transp_list_mode = TRANSP_PANEL_CREW;
      return EVENT_DONE;
    }
    if (g_transporter_src_sel == g_transporter_src_scroll) {
      if (g_transporter_src_scroll > 0) {
        click_sound = g_bridge_sounds[SOUND_BUTTON];
        g_transporter_src_sel = g_transporter_src_sel - 1;
        g_transporter_src_scroll = g_transporter_src_scroll - 1;
      }
    } else {
      click_sound = g_bridge_sounds[SOUND_BUTTON];
      g_transporter_src_sel = g_transporter_src_sel - 1;
    }
  }
  if (click_sound != 0) {
    sound_play(click_sound, sound_get_volume());
  }
  g_transporter_panel->flags |= WIN_UNCOVERED;
  return EVENT_DONE;
}

/** @brief Moves the selection down one item in the active transporter crew or equipment list.
 *  @note [asm] DOS VA 0x670f8, 277 bytes. */
int transprm_selection_down(void)
{
  AudioSample *click_sound;

  click_sound = 0;
  if (g_transp_list_mode == TRANSP_PANEL_CREW) {
    if (g_transporter_crew_scroll + LIST_ROWS - 1 == g_transporter_crew_sel) {
      if (g_transporter_crew_sel < g_transporter_crew_count - 1) {
        click_sound = g_bridge_sounds[SOUND_BUTTON];
        g_transporter_crew_sel = g_transporter_crew_sel + 1;
        g_transporter_crew_scroll = g_transporter_crew_scroll + 1;
      }
    } else if (g_transporter_crew_sel < g_transporter_crew_count - 1) {
      click_sound = g_bridge_sounds[SOUND_BUTTON];
      g_transporter_crew_sel = g_transporter_crew_sel + 1;
    }
  } else {
    if (g_transporter_src_count == 0) {
      g_transp_list_mode = TRANSP_PANEL_CREW;
      return EVENT_DONE;
    }
    if (g_transporter_src_scroll + LIST_ROWS - 1 == g_transporter_src_sel) {
      if (g_transporter_src_sel < g_transporter_src_count - 1) {
        click_sound = g_bridge_sounds[SOUND_BUTTON];
        g_transporter_src_sel = g_transporter_src_sel + 1;
        g_transporter_src_scroll = g_transporter_src_scroll + 1;
      }
    } else if (g_transporter_src_sel < g_transporter_src_count - 1) {
      click_sound = g_bridge_sounds[SOUND_BUTTON];
      g_transporter_src_sel = g_transporter_src_sel + 1;
    }
  }
  if (click_sound != 0) {
    sound_play(click_sound, sound_get_volume());
  }
  g_transporter_panel->flags |= WIN_UNCOVERED;
  return EVENT_DONE;
}

/** @brief Redraws the visible transporter destination slots and updates their scroll button states.
 *  @note [asm] DOS VA 0x6720d, 427 bytes. */
void transprm_redraw_destination_slots(void)
{
  Sprite *icon_sprite;
  ListNode *node;
  int slot_idx;
  int col;
  int skipped;

  node = g_transporter_dst_list;
  skipped = 0;
  if (g_transporter_dst_count != 0) {
    while (skipped < g_transporter_dst_scroll) {
      ((Sprite *)node->extra)->hide_sprite();
      node = node->next;
      skipped++;
    }
  }
  col = 0;
  for (slot_idx = 0; slot_idx < PAD_ITEMS; ++slot_idx, ++col) {
    if (slot_idx == PAD_ITEMS / 2) {
      col = PAD_ITEMS / 2 + 1;
    }
    screen_draw_image(g_transporter_item_x[col], 0x1a8, g_transp_mrg->entry(PIC_EMPTY_ITEM));
    screen_mark_dirty(g_transporter_item_x[col], 0x1a8,
                                g_transporter_item_x[col + 1], 0x1d8);
    if (node != 0) {
      icon_sprite = (Sprite *)node->extra;
      if (icon_sprite != 0) {
        icon_sprite->place_at(g_transporter_item_x[col] + 0x1a, 0x1d8, 0);
        icon_sprite->show_sprite();
      }
      node = node->next;
    }
  }
  while (node != 0) {
    icon_sprite = (Sprite *)node->extra;
    if (icon_sprite != 0) {
      icon_sprite->hide_sprite();
    }
    node = node->next;
  }
  if (g_transporter_dst_scroll == 0) {
    g_transporter_destinations_up_button->flags |= WIN_DISABLED;
  } else {
    g_transporter_destinations_up_button->flags &= ~WIN_DISABLED;
  }
  if (g_transporter_dst_scroll >= g_transporter_dst_count - PAD_ITEMS) {
    g_transporter_destinations_down_button->flags |= WIN_DISABLED;
  } else {
    g_transporter_destinations_down_button->flags &= ~WIN_DISABLED;
  }
  g_transporter_destinations_up_button->flags |= WIN_REDRAW;
  g_transporter_destinations_down_button->flags |= WIN_REDRAW;
}

/** @brief Scrolls the transporter destination list up one slot.
 *  @note DOS VA 0x673b8, 69 bytes. */
int transprm_scroll_destinations_up(void)

{
  
  if (0 < g_transporter_dst_scroll) {
    sound_play(g_bridge_sounds[SOUND_BUTTON],sound_get_volume());
    g_transporter_dst_scroll = g_transporter_dst_scroll + -1;
    transprm_redraw_destination_slots();
  }
  return EVENT_PASS_ON;
}

/** @brief Scrolls the transporter destination list down one slot when more slots remain.
 *  @note DOS VA 0x673fd, 76 bytes. */
int transprm_scroll_destinations_down(void)

{
  
  if (g_transporter_dst_scroll < g_transporter_dst_count + -PAD_ITEMS) {
    sound_play(g_bridge_sounds[SOUND_BUTTON],sound_get_volume());
    g_transporter_dst_scroll = g_transporter_dst_scroll + 1;
    transprm_redraw_destination_slots();
  }
  return EVENT_PASS_ON;
}

/** @brief Handles clicks and double-clicks on an equipment row in the transporter room.
 *  @note [asm] DOS VA 0x67449, 288 bytes. */
int transprm_equipment_clicked(NewwinsWindow *window, WinHandler *control, WinInput *event)
{
  WinInput *mouse_event;

  mouse_event = event;
  if (control->arg >= g_transporter_src_count) {
    return EVENT_PASS_ON;
  }
  sound_play(g_bridge_sounds[SOUND_CLICK], sound_get_volume());
  if (g_transp_list_mode != TRANSP_PANEL_EQUIPMENT) {
    g_transp_list_mode = TRANSP_PANEL_EQUIPMENT;
  }
  if ((g_game_clock - g_transporter_equipment_click_time) < DOUBLE_CLICK_TICKS) {
    if (g_transporter_src_count != 0) {
      speeches_item_take(g_transporter_src_scroll + control->arg, 0);
    }
    g_transporter_equipment_click_time = -1;
    return EVENT_DONE;
  }
  if (g_transporter_src_scroll + control->arg < g_transporter_src_count) {
    g_transporter_src_sel = g_transporter_src_scroll + control->arg;
  }
  g_transporter_click_pending = CLICK_ONLY;
  g_transporter_panel->flags |= WIN_UNCOVERED;
  g_transporter_picked_row = g_transporter_src_scroll + control->arg;
  g_transporter_click_x = mouse_event->x;
  g_transporter_click_y = mouse_event->y;
  g_transporter_click_handled = 0;
  g_transporter_equipment_click_time = g_game_clock;
  return EVENT_PASS_ON;
}

/** @brief Handles clicks and double-clicks on a crew row in the transporter room, assigning double-clicked crew to an open pad.
 *  @note [asm] DOS VA 0x67569, 470 bytes. */
int transprm_crew_clicked(NewwinsWindow *window, WinHandler *control, WinInput *event)
{
  WinInput *mouse_event;

  mouse_event = event;
  if (control->arg >= g_transporter_crew_count) {
    return EVENT_PASS_ON;
  }
  sound_play(g_bridge_sounds[SOUND_CLICK], sound_get_volume());
  if (g_transp_list_mode != TRANSP_PANEL_CREW) {
    g_transp_list_mode = TRANSP_PANEL_CREW;
  }
  if ((g_game_clock - g_transporter_crew_click_time) < DOUBLE_CLICK_TICKS) {
    if (g_transporter_crew_count != 0) {
      for (int pad_slot = 0; pad_slot < TRANSP_PAD_COUNT; ++pad_slot) {
        Object *member;
        int crew_id;

        if (g_transp_pads[pad_slot].crew_obj_id == -1 &&
            g_transp_pads[pad_slot].leaving_obj_id == -1) {
          ListNode *list_node;
          int crew_index;
          char voice_file[20];

          crew_index = g_transporter_crew_scroll + control->arg;
          list_node = lists_nth(g_transporter_crew_list, crew_index);
          member = (Object *)list_node->data;
          crew_id = member->id;
          sprintf(voice_file, "fe09%04x.vac", g_transporter_crew_voice_ids[crew_id]);
          voice_play(voice_file, 1);
          transprm_pad_assign_crew(crew_index, pad_slot);
          transprm_walk_crew(pad_slot, 1);
          break;
        }
      }
    }
    g_transporter_crew_click_time = -1;
    return EVENT_PASS_ON;
  }
  if (g_transporter_crew_scroll + control->arg < g_transporter_crew_count) {
    g_transporter_crew_sel = g_transporter_crew_scroll + control->arg;
  }
  g_transporter_click_pending = 0;
  g_transporter_panel->flags |= WIN_UNCOVERED;
  g_transporter_picked_row = g_transporter_crew_scroll + control->arg;
  g_transporter_click_x = mouse_event->x;
  g_transporter_click_y = mouse_event->y;
  g_transporter_click_handled = 0;
  g_transporter_crew_click_time = g_game_clock;
  return EVENT_PASS_ON;
}

/** active list panel (0x10b = crew, 0x32 = equipment). (DOS 0x161318) */
extern int g_transp_list_mode;  /**< DOS 0x161318: active list panel (0x10b = crew, 0x32 = equipment) */
/** Destination-list button of the transporter screen. [inf] (DOS 0x210a84) */

/** crew list scroll end index. (DOS 0x210a88) */
extern int g_transporter_crew_sel;  /**< DOS 0x210a88: crew list scroll end index */
/** Scroll offset of the source list. [inf] (DOS 0x210a98) */

/** Selected row of the source list. [inf] (DOS 0x210a9c) */


/** @brief Transporter list scroll callback: computes the visible span for the active panel
 *  (crew = 0x10b, equipment = 0x32) and forwards to transprm_crew_clicked or transprm_equipment_clicked.
 *  @return Callback result, or -2 if no recognized list panel is active.
 *  @note [asm] DOS VA 0x6773f, 128 bytes. */
int transprm_scroll_callback(NewwinsWindow *window, WinHandler *event_unused, WinInput *user_data)

{
  {
    WinHandler row;                    /* its arg is the clicked row */
    if (g_transp_list_mode == TRANSP_PANEL_CREW) {
      row.arg = g_transporter_crew_sel - g_transporter_crew_scroll;
      return transprm_crew_clicked(window, &row, user_data);
    }
    else if (g_transp_list_mode == TRANSP_PANEL_EQUIPMENT) {
      row.arg = g_transporter_src_sel - g_transporter_src_scroll;
      return transprm_equipment_clicked(window, &row, user_data);
    }
  }
  return EVENT_DONE;
}

/** @brief Handles clicks and double-clicks on a transporter pad slot, walking double-clicked crew off the pad.
 *  @note [asm] DOS VA 0x677bf, 257 bytes. */
int transprm_pad_clicked(NewwinsWindow *window, WinHandler *control, WinInput *event)
{
  WinInput *mouse_event;

  mouse_event = event;
  if (g_transp_pads[control->arg].crew_obj_id == -1) {
    return EVENT_PASS_ON;
  }
  if ((g_game_clock - g_transporter_pad_click_time) < DOUBLE_CLICK_TICKS) {
    if (g_transp_pads[control->arg].sprite->has_path() == 0) {
      transprm_walk_crew(control->arg, 0);
      g_transp_pads[control->arg].leaving_obj_id =
          g_transp_pads[control->arg].crew_obj_id;
      g_transp_pads[control->arg].crew_obj_id = -1;
    }
    g_transporter_pad_click_time = -1;
    return EVENT_PASS_ON;
  }
  g_transporter_click_pending = DRAG_STORE_ITEM;
  g_transporter_picked_row = control->arg;
  g_transporter_click_x = mouse_event->x;
  g_transporter_click_y = mouse_event->y;
  g_transporter_click_handled = 0;
  g_transporter_pad_click_time = g_game_clock;
  return EVENT_PASS_ON;
}

/** @brief Handles clicks and double-clicks on the transporter destination strip.
 *  @note [asm] DOS VA 0x678c0, 345 bytes. */
int transprm_destination_clicked(NewwinsWindow *window, WinHandler *control, WinInput *event)
{
  WinInput *mouse_event;
  int idx;
  int selected_slot;

  mouse_event = event;
  selected_slot = -1;
  for (idx = 0; idx < TRANSP_PAD_COUNT; ++idx) {
    if (mouse_event->x >= g_transporter_item_x[idx] &&
        mouse_event->x < g_transporter_item_x[idx + 1]) {
      selected_slot = idx;
    }
  }
  for (idx = 0; idx < TRANSP_PAD_COUNT; ++idx) {
    if (mouse_event->x >= g_transporter_item_x[idx + FIRST_RIGHT_BOX] &&
        mouse_event->x < g_transporter_item_x[idx + FIRST_RIGHT_BOX + 1]) {
      selected_slot = idx + PAD_ITEMS / 2;
    }
  }
  if (selected_slot == -1 || selected_slot >= g_transporter_dst_count) {
    return EVENT_PASS_ON;
  }
  sound_play(g_bridge_sounds[SOUND_CLICK], sound_get_volume());
  if ((g_game_clock - g_transporter_destination_click_time) < DOUBLE_CLICK_TICKS) {
    speeches_item_return(g_transporter_dst_scroll + selected_slot, 0);
    g_transporter_destination_click_time = -1;
    return EVENT_PASS_ON;
  }
  g_transporter_click_pending = DRAG_PAD_ITEM;
  g_transporter_picked_row = selected_slot;
  g_transporter_click_x = mouse_event->x;
  g_transporter_click_y = mouse_event->y;
  g_transporter_click_handled = 0;
  g_transporter_destination_click_time = g_game_clock;
  return EVENT_PASS_ON;
}

/** What the beam-down to a world needs (DOS 0x16119c, 0x18 bytes each): used to fill the pads and the hands automatically. */
struct MissionParty {
  int crew[5];             /**< +0x00 object ids, ended by -1 */
  int *equipment;          /**< +0x14 object ids, ended by -1 */
};
extern MissionParty g_mission_parties[];  /**< DOS 0x16119c: by world, from 1 */

/** @brief Mouse handler of the transporter room window: drops the dragged crew member or item on a pad or a list when the button
 *  is released, and starts a drag once the mouse has moved 15 pixels from the click.
 *  @note DOS VA 0x67a19, 1109 bytes. */
int transprm_window_mouse(NewwinsWindow *window,WinHandler *handler,WinInput *mouse)
{
  WinInput *event;
  int pad;
  int empty;
  int handled;

  event = mouse;
  handled = 0;
  if (g_transporter_picked_row == -1) {
    return EVENT_PASS_ON;
  }
  if (handler->event == WIN_RELEASE) {
    awaycurs_install_cursor(0,-1);
    for (pad = 0; pad < TRANSP_PAD_COUNT; ++pad) {
      if (event->x > g_transp_pads[pad].left && g_transp_pads[pad].left + 0x32 > event->x && event->y > g_transp_pads[pad].top && g_transp_pads[pad].top + 0x91 > event->y) {
        if (g_transporter_click_pending == '\0') {
          if (g_transp_pads[pad].crew_obj_id != -1 || g_transp_pads[pad].leaving_obj_id != -1) {
            for (empty = 0; empty < TRANSP_PAD_COUNT; ++empty) {
              if (g_transp_pads[empty].crew_obj_id == -1 && g_transp_pads[empty].leaving_obj_id == -1) {
                break;
              }
            }
            if (empty == TRANSP_PAD_COUNT) {
              break;
            }
            pad = empty;
          }
          transprm_pad_assign_crew(g_transporter_picked_row,pad);
        }
        handled = 1;
        break;
      }
    }
    if (!handled) {
      if (event->x > 0x32 && event->x < 0x1a1 && event->y > 300 && event->y < 0x19e) {
        handled = 1;
        if (g_transporter_click_pending == (char)DRAG_STORE_ITEM) {
          if (g_transp_pads[g_transporter_picked_row].crew_obj_id != -1) {
            transprm_pad_clear(g_transporter_picked_row);
          }
        }
        else if (g_transporter_click_pending == (char)DRAG_PAD_ITEM) {
          speeches_item_return(g_transporter_dst_scroll + g_transporter_picked_row,0);
        }
        handled = 1;
      }
      else if (g_transporter_pad_window->rect.left < event->x && g_transporter_pad_window->rect.right > event->x &&
               g_transporter_pad_window->rect.top < event->y && g_transporter_pad_window->rect.bottom > event->y) {
        if (g_transporter_click_pending == (char)CLICK_ONLY) {
          speeches_item_take(g_transporter_picked_row,0);
        }
        handled = 1;
      }
    }
    g_transporter_click_x = -1;
    g_transporter_click_y = -1;
    g_transporter_picked_row = -1;
  }
  else if (g_transporter_click_x != -1 && g_transporter_click_handled == 0 && g_transporter_enabled == 0) {
    ListNode *node;
    if (abs(g_transporter_click_x - event->x) > 0xf || abs(g_transporter_click_y - event->y) > 0xf) {
      int object_id;

      switch (g_transporter_click_pending) {
        case PICK_CREW:
          node = lists_nth(g_transporter_crew_list,g_transporter_picked_row);
          object_id = ((Object *)node->data)->id;
          break;
        case PICK_SOURCE_ITEM:
          node = lists_nth(g_transporter_src_list,g_transporter_picked_row);
          object_id = ((Object *)node->data)->id;
          break;
        case PICK_PAD:
          object_id = g_transp_pads[g_transporter_picked_row].crew_obj_id;
          break;
        case PICK_DESTINATION_ITEM:
          node = lists_nth(g_transporter_dst_list,g_transporter_picked_row);
          object_id = ((Object *)node->data)->id;
          break;
      }
      Sprite *sprite = new ("..\\bridge\\transprm.cpp",0x589) Sprite(newwins_icon_file(object_id),0);
      g_sprite_table.update_all(1);
      awaycurs_install_cursor(sprite,object_id);
      delete sprite;
      g_transporter_click_handled = 1;
    }
  }
  return EVENT_PASS_ON;
}

/** @brief Handles mouse press, drag, and hover events on the transporter energize console bar.
 *  @note [asm] DOS VA 0x67e6e, 456 bytes. */
int transprm_energize_bar_mouse(NewwinsWindow *window, WinHandler *control, WinInput *event)
{
  WinInput *mouse_event;
  int pad_slot;

  mouse_event = event;
  switch (control->event) {
  case WIN_ENTER:
    g_transporter_selected_id.x = -1;
    g_transporter_selected_id.y = -1;
    awaycurs_select_cursor(VERB_USE,1);
    return EVENT_PASS_ON;
  case WIN_LEAVE:
    g_transporter_selected_id.x = -1;
    g_transporter_selected_id.y = -1;
    awaycurs_select_cursor(-1, 0);
    return EVENT_PASS_ON;
  case WIN_DRAG:
    if (g_transporter_selected_id.y != -1 && g_transporter_selection_valid != 0) {
      if (g_transporter_enabled == 0 || (g_transporter_blip_sprite != 0 && (g_transporter_blip_sprite->get_flags() & SPRITE_SHOWN) != 0)) {
        if (abs(g_transporter_selected_id.y - mouse_event->y) > 0x14) {
          for (pad_slot = 0; pad_slot < TRANSP_PAD_COUNT; ++pad_slot) {
            if (g_transp_pads[pad_slot].crew_obj_id != -1) {
              if (g_transp_pads[pad_slot].sprite->has_path() != 0) {
                return EVENT_DONE;
              }
            }
          }
          for (pad_slot = 0; pad_slot < TRANSP_PAD_COUNT; ++pad_slot) {
            if (g_transp_pads[pad_slot].crew_obj_id != -1) {
              return TRANSP_RESULT_BEAM_DOWN;
            }
          }
        }
      }
    }
    return EVENT_PASS_ON;
  case WIN_PRESS:
    g_transporter_selected_id.x = mouse_event->x;
    g_transporter_selected_id.y = mouse_event->y;
    return EVENT_PASS_ON;
  }
  return EVENT_DONE;
}

/** @brief Click on the transporter console: pops up the menu with the ways out of the room.
 *  @return the chosen row, or -2 to stay.
 *  @note DOS VA 0x68036, 212 bytes. */
int transprm_exit_menu(void)
{
  int choice;
  PopupMenuWindow *menu;

  speeches_transporter_open();
  menu = new ("..\\bridge\\transprm.cpp",0x5e7) PopupMenuWindow(DOOR_MENU, g_transporter_door_menu, DOOR_MENU_ITEMS);
  choice = (short)newwins_run_window_events(menu, RUN_LOOP_RESTING);
  delete menu;
  if (choice == EVENT_CLOSE) {
    choice = -2;
  }
  speeches_transporter_close();
  if (choice != EVENT_DONE) {
    awaycurs_select_cursor(-1, 0);
  }
  return choice;
}

/** @brief Per-frame tick for the transporter map scanlines and ambient speech cues.
 *  @note [asm] DOS VA 0x6810a, 514 bytes. */
int transprm_map_tick(NewwinsWindow *tick_speech, WinHandler *unused_a, WinInput *unused_b)
{
  int scan_complete;

  scan_complete = 0;
  if (g_transporter_map_sprite != 0 && (g_transporter_map_sprite->get_flags() & SPRITE_SHOWN) != 0) {
    if (g_transporter_anim_deadline < g_game_clock) {
      if (g_transporter_src_pos < g_transporter_src_target) {
        g_transporter_src_sprite->place_at(MARKER_COLUMN, g_transporter_src_pos, 0);
        g_transporter_src_pos = g_transporter_src_pos + 2;
      } else if (g_transporter_slot_pos_table[0].source == g_transporter_src_target) {
        g_transporter_src_pos = MARKER_TOP;
      } else {
        if (g_transporter_src_marker_arrived == 0) {
          g_transporter_src_sprite->place_at(MARKER_COLUMN, g_transporter_src_target, 0);
          g_transporter_src_marker_arrived = 1;
          if (g_transporter_dst_marker_arrived != 0) {
            scan_complete = 1;
          }
        }
        if (g_transporter_dst_pos < g_transporter_dst_target) {
          g_transporter_dst_sprite->place_at(g_transporter_dst_pos, MARKER_ROW, 0);
          g_transporter_dst_pos = g_transporter_dst_pos + MARKER_STEP;
        } else if (g_transporter_dst_marker_arrived == 0) {
          g_transporter_dst_sprite->place_at(g_transporter_dst_target, MARKER_ROW, 0);
          g_transporter_dst_marker_arrived = 1;
          if (g_transporter_src_marker_arrived != 0) {
            scan_complete = 1;
          }
        }
      }
      g_transporter_anim_deadline = g_game_clock + SCAN_FRAME_UNITS;
    }
    if (scan_complete) {
      g_transporter_blip_sprite->place_at(g_transporter_dst_target, g_transporter_src_target + 0x12, 0);
      g_transporter_blip_sprite->show_sprite();
      g_transporter_blip_sprite->set_animation(1);
      sound_stop(g_transporter_loop_sound);
      voice_play("fe0900b3.vac", 1);
    }
  }
  if (tick_speech == 0) {
    return EVENT_PASS_ON;
  }
  switch (speeches_transporter_mode()) {
  case TRANSP_DOOR_OPEN:
    speeches_transporter_open();
    break;
  case TRANSP_DOOR_CLOSED:
    speeches_transporter_close();
    break;
  }
  return EVENT_PASS_ON;
}

/** @brief Event filter that swallows clicks while the destination planet map overlay is visible.
 *  @note [asm] DOS VA 0x6830c, 73 bytes. */
int transprm_map_swallow_click(void)
{
  return (g_transporter_map_sprite != 0 && (g_transporter_map_sprite->get_flags() & SPRITE_SHOWN) != 0) ? EVENT_DONE : (int)EVENT_PASS_ON;
}

/** @brief Switches the transporter console between the crew/equipment roster and the destination map view.
 *  @note [asm] DOS VA 0x68355, 1371 bytes. */
int transprm_toggle_map(NewwinsWindow *play_click, WinHandler *control, WinInput *unused_event)
{
  void *btn_left_art;
  void *btn_right_art;

  if (play_click != 0) {
    sound_play(g_bridge_sounds[SOUND_LEVEL], sound_get_volume());
  }
  sound_stop(g_transporter_loop_sound);
  g_transporter_enabled = control->arg;
  if (g_transporter_enabled == 0) {
    btn_left_art = g_transp_mrg->entry(PIC_PEOPLE_SELECTED);
    btn_right_art = g_transp_mrg->entry(PIC_MAP);
    if (g_transporter_map_sprite != 0) {
      g_transporter_src_sprite->hide_sprite();
      g_transporter_dst_sprite->hide_sprite();
      g_transporter_blip_sprite->hide_sprite();
      newwins_run_window_events(&g_main_window, RUN_ONCE);
      g_transporter_map_sprite->hide_sprite();
    }
    g_transporter_panel->flags |= WIN_UNCOVERED;
  } else {
    btn_left_art = g_transp_mrg->entry(PIC_PEOPLE);
    btn_right_art = g_transp_mrg->entry(PIC_MAP_SELECTED);
    int world_idx = g_vmstate->beamWorld;
    if (world_idx == -1) {
      world_idx = 0;
    }
    if (g_transporter_map_sprite == 0) {
      WinHandler handler;
      g_transporter_map_sprite = new("..\\bridge\\transprm.cpp", 0x664) Sprite("tmaps.spr", 1);
      g_transporter_map_sprite->flags |= WIN_OPAQUE;
      ADD_HANDLER(g_transporter_map_sprite, handler, WIN_PRESS, 0, transprm_map_swallow_click);
      ADD_HANDLER(g_transporter_map_sprite, handler, WIN_RELEASE, 0, transprm_map_swallow_click);
      ADD_HANDLER(g_transporter_map_sprite, handler, WIN_DRAG, 0, transprm_map_swallow_click);
      g_transporter_map_sprite->set_animation(world_idx);
      g_transporter_dst_sprite = new("..\\bridge\\transprm.cpp", 0x66d) Sprite("beamvert.spr", 1);
      g_transporter_dst_sprite->flags |= WIN_MASKED;
      g_transporter_src_sprite = new("..\\bridge\\transprm.cpp", 0x66f) Sprite("beamhori.spr", 1);
      g_transporter_src_sprite->flags |= WIN_MASKED;
      g_transporter_blip_sprite = new("..\\bridge\\transprm.cpp", 0x671) Sprite("tranblip.spr", 1);
      g_transporter_blip_sprite->flags |= WIN_OPAQUE;
      g_transporter_map_sprite->set_layer(LAYER_TRANSPORTER);
      g_transporter_blip_sprite->set_layer(LAYER_TRANSPORTER - 1);
      g_transporter_src_sprite->set_layer(LAYER_TRANSPORTER - 2);
      g_transporter_dst_sprite->set_layer(LAYER_TRANSPORTER - 2);
    }
    g_transporter_blip_sprite->hide_sprite();
    g_transporter_dst_sprite->hide_sprite();
    g_transporter_src_sprite->hide_sprite();
    g_transporter_src_sprite->place_at(MARKER_COLUMN, MARKER_TOP, 0);
    g_transporter_dst_sprite->place_at(MARKER_LEFT, MARKER_ROW, 0);
    g_transporter_map_sprite->set_animation(world_idx);
    g_transporter_map_sprite->show_sprite();
    newwins_run_window_events(&g_main_window, RUN_ONCE);
    g_transporter_dst_sprite->show_sprite();
    g_transporter_src_sprite->show_sprite();
    g_transporter_src_marker_arrived = 0;
    g_transporter_dst_marker_arrived = 0;
    g_transporter_src_pos = MARKER_TOP;
    g_transporter_dst_pos = MARKER_LEFT;
    g_transporter_src_target = g_transporter_slot_pos_table[world_idx].source;
    g_transporter_dst_target = g_transporter_slot_pos_table[world_idx].destination;
    if (g_transporter_loop_sound != 0) {
      sound_play(g_transporter_loop_sound, g_sound_volume / 3 /* a quiet hum */);
    }
    if (g_transporter_slot_pos_table[0].source == g_transporter_src_target) {
      voice_play("fe0900b0.vac", 0);
    }
  }
  screen_draw_image(g_transporter_map_left_button->rect.left, g_transporter_map_left_button->rect.top, btn_left_art);
  screen_draw_image(g_transporter_map_right_button->rect.left, g_transporter_map_right_button->rect.top, btn_right_art);
  screen_mark_dirty(g_transporter_map_left_button->rect.left, g_transporter_map_left_button->rect.top,
                              g_transporter_map_left_button->rect.right, g_transporter_map_left_button->rect.bottom);
  screen_mark_dirty(g_transporter_map_right_button->rect.left, g_transporter_map_right_button->rect.top,
                              g_transporter_map_right_button->rect.right, g_transporter_map_right_button->rect.bottom);
  return EVENT_DONE;
}


/** Build the transporter room's panes, hotspots, list buttons, and door sprites.
 *  @note DOS VA 0x688b0, 3115 bytes. */
void transprm_build_room_controls(NewwinsWindow *screen_window)
{
  WinHandler handler;
  NewwinsWindow *child;
  NewwinsWindow *pad_pane;
  NewwinsWindow *control_pane;
  int unused;
  int i;

  ADD_HANDLER(screen_window, handler, WIN_DRAG, 0, transprm_window_mouse);
  ADD_HANDLER(screen_window, handler, WIN_RELEASE, 0, transprm_window_mouse);
  ADD_HANDLER(screen_window, handler, WIN_POLL, 0, transprm_map_tick);
  /* Create the upper pane and the four transporter pad hotspots. */
  pad_pane = new ("..\\bridge\\transprm.cpp",0x6c0) NewwinsWindow(screen_window,0,0,g_screen_width - 1,0x11f,0);
  for (i = 0; i < TRANSP_PAD_COUNT; ++i) {
    child = new ("..\\bridge\\transprm.cpp",0x6c3) NewwinsWindow(pad_pane, g_transp_pads[i].left, g_transp_pads[i].top, g_transp_pads[i].left + 0x32, g_transp_pads[i].top + 0x91, 0);
    ADD_HANDLER(child, handler, WIN_PRESS, i, transprm_pad_clicked);
  }
  /* Create the lower pane with list selectors, rows, and scroll controls. */
  control_pane = new ("..\\bridge\\transprm.cpp",0x6ca) NewwinsWindow(screen_window,0,0x120,g_screen_width - 1,g_screen_height - 1,0);
  g_transporter_panel = new ("..\\bridge\\transprm.cpp",0x6d3) NewwinsWindow(control_pane,1,0x120,2,0x121,0);
  ADD_HANDLER(g_transporter_panel, handler, WIN_DRAW, 0, transprm_draw_panels);
  g_transporter_map_right_button = new ("..\\bridge\\transprm.cpp",0x6d6) NewwinsWindow(control_pane,MAP_RIGHT_BUTTON,0);
  ADD_HANDLER(g_transporter_map_right_button, handler, WIN_PRESS, 1, transprm_toggle_map);
  g_transporter_map_left_button = new ("..\\bridge\\transprm.cpp",0x6d9) NewwinsWindow(control_pane,MAP_LEFT_BUTTON,0);
  ADD_HANDLER(g_transporter_map_left_button, handler, WIN_PRESS, 0, transprm_toggle_map);
  for (i = 0; i < LIST_ROWS; ++i) {
    child = new ("..\\bridge\\transprm.cpp",0x6dd) NewwinsWindow(control_pane,0x3c,i * LIST_ROW_HEIGHT + 0xc,0xc4,i * LIST_ROW_HEIGHT + 0x22 ,0);
    ADD_HANDLER(child, handler, WIN_PRESS, i, transprm_equipment_clicked);
    child = new ("..\\bridge\\transprm.cpp",0x6df) NewwinsWindow(control_pane,0x107,i * LIST_ROW_HEIGHT + 0xc,399,i * LIST_ROW_HEIGHT + 0x22 ,0);
    ADD_HANDLER(child, handler, WIN_PRESS, i, transprm_crew_clicked);
  }
  child = new ("..\\bridge\\transprm.cpp",0x6e2) NewwinsWindow(control_pane,SCROLL_BUTTONS,0);
  ADD_HANDLER(child, handler, WIN_PRESS, 0, transprm_scroll_callback);
  child = new ("..\\bridge\\transprm.cpp",0x6e5) NewwinsWindow(control_pane,SCROLL_AREA,0);
  g_transporter_selection_up_button = new ("..\\bridge\\transprm.cpp",0x6e6) NewwinsButton(control_pane,SELECTION_UP_BUTTON,g_transp_mrg->entry(PIC_SELECTION_UP),g_transp_mrg->entry(PIC_SELECTION_UP_PRESSED),g_transp_mrg->entry(PIC_SELECTION_UP_DISABLED), (void *)transprm_selection_up);
  g_transporter_selection_down_button = new ("..\\bridge\\transprm.cpp",0x6ed) NewwinsButton(control_pane,SELECTION_DOWN_BUTTON,g_transp_mrg->entry(PIC_SELECTION_DOWN),g_transp_mrg->entry(PIC_SELECTION_DOWN_PRESSED),g_transp_mrg->entry(PIC_SELECTION_DOWN_DISABLED), (void *)transprm_selection_down);
  /* Install the coordinate controls and destination selector. */
  child = new ("..\\bridge\\transprm.cpp",0x6f5) NewwinsWindow(control_pane,ENERGIZE_BAR,0);
  ADD_HANDLER(child, handler, WIN_PRESS, 0, transprm_energize_bar_mouse);
  ADD_HANDLER(child, handler, WIN_ENTER, 0, transprm_energize_bar_mouse);
  ADD_HANDLER(child, handler, WIN_LEAVE, 0, transprm_energize_bar_mouse);
  ADD_HANDLER(child, handler, WIN_DRAG, 0, transprm_energize_bar_mouse);
  g_transporter_pad_window = new ("..\\bridge\\transprm.cpp",0x6fd) NewwinsWindow(control_pane,PAD_ITEM_ROW,0);
  ADD_HANDLER(g_transporter_pad_window, handler, WIN_PRESS, i, transprm_destination_clicked);
  g_transporter_destinations_up_button = new ("..\\bridge\\transprm.cpp",0x700) NewwinsButton(control_pane,ITEMS_LEFT_BUTTON,g_transp_mrg->entry(PIC_DESTINATIONS_UP),g_transp_mrg->entry(PIC_DESTINATIONS_UP_PRESSED),g_transp_mrg->entry(PIC_DESTINATIONS_UP_DISABLED), (void *)transprm_scroll_destinations_up);
  g_transporter_destinations_down_button = new ("..\\bridge\\transprm.cpp",0x707) NewwinsButton(control_pane,ITEMS_RIGHT_BUTTON,g_transp_mrg->entry(PIC_DESTINATIONS_DOWN),g_transp_mrg->entry(PIC_DESTINATIONS_DOWN_PRESSED),g_transp_mrg->entry(PIC_DESTINATIONS_DOWN_DISABLED), (void *)transprm_scroll_destinations_down);
  /* The door sprites participate in the window animation and event loop. */
  g_transporter_room_door = new ("..\\bridge\\transprm.cpp",0x70e) Sprite("tdoor.spr",0);
  g_transporter_room_door->set_layer(LAYER_DOOR);
  g_transporter_room_door->show_sprite();
  g_transporter_sprite = new ("..\\bridge\\transprm.cpp",0x712) Sprite("trnsdoor.spr",0);
  ADD_HANDLER(g_transporter_sprite, handler, WIN_PRESS, 0, transprm_exit_menu);
  ADD_HANDLER(g_transporter_sprite, handler, WIN_ENTER, g_transporter_sprite, speeches_toggle_team_cursor);
  ADD_HANDLER(g_transporter_sprite, handler, WIN_LEAVE, 0, speeches_toggle_team_cursor);
  g_transporter_sprite->show_sprite();
}

/** @brief Collects all occupied transporter pad sprites and runs the beam-out energize effect.
 *  @note [asm] DOS VA 0x694db, 129 bytes. Mac TrekGame.ppc: 0x180460. */
void transprm_beam_out(void)
{
  Sprite *pad_sprites[4];
  int sprite_count;
  int pad_slot;

  sprite_count = 0;
  newwins_run_window_events(&g_main_window, RUN_ONCE);
  for (pad_slot = 0; pad_slot < TRANSP_PAD_COUNT; ++pad_slot) {
    if (g_transp_pads[pad_slot].crew_obj_id != -1) {
      pad_sprites[sprite_count++] = g_transp_pads[pad_slot].sprite;
    }
  }
  energize_run_sprite_effect(pad_sprites, sprite_count, 1, 0, 0);
}

/** @brief Animates the three transporter console energy sliders upward while playing the energize sound.
 *  @note [asm] DOS VA 0x6955c, 279 bytes. */
void transprm_animate_sliders(void)
{
  int slider_idx;
  int slider_y;
  int next_tick;

  if (g_transporter_slider_sound != 0) {
    sound_play(g_transporter_slider_sound, g_sound_volume);
  }
  next_tick = g_game_clock + SLIDER_DELAY;
  slider_y = SLIDER_BOTTOM;
  while (slider_y > SLIDER_TOP) {
    if (next_tick < g_game_clock) {
      for (slider_idx = 0; slider_idx < SLIDERS; ++slider_idx) {
        screen_draw_image(slider_idx * SLIDER_SPACING + SLIDER_LEFT, slider_y, g_transp_mrg->entry(PIC_SLIDER));
      }
      screen_mark_dirty(SLIDER_LEFT, slider_y, 0x230, slider_y + SLIDER_STEP);
      slider_y -= SLIDER_STEP;
      if (slider_y < GAP_BOTTOM && slider_y > GAP_TOP) {
        slider_y = GAP_TOP;
      }
      newwins_run_window_events(&g_main_window, RUN_ONCE);
      screen_update_frame();
      next_tick = g_game_clock + SLIDER_DELAY;
    }
  }
  while (sound_is_playing(g_transporter_slider_sound)) {
    sounds_service();
  }
}

/** @brief Destroys and clears all preview sprites attached to a transporter list.
 *  @note [asm] DOS VA 0x69673, 104 bytes. */
void transprm_free_previews(ListNode *node)
{
  while (node != 0) {
    if (node->extra != 0) {
      delete (Sprite *)node->extra;
    }
    node->extra = 0;
    node = node->next;
  }
}


/** Transporter room sound-effect table entry (0x0c bytes each, DOS 0x1612e4). */

/** opened transp.mrg resource archive. (DOS 0x210a20) */
extern MrgFile *g_transp_mrg;  /**< DOS 0x210a20: opened transp.mrg resource archive */
/** crew remaining on ship. (DOS 0x210a80) */
extern ListNode *g_transporter_crew_list;  /**< DOS 0x210a80: crew remaining on ship */
/** crew selected for away team. (DOS 0x210aac) */
extern ListNode *g_transporter_crew_away;  /**< DOS 0x210aac: crew selected for away team */
/** Head of the 'beam from' name list (TransporterListNode chain). [inf] (DOS 0x210a90) */

/** Head of the 'beam to' name list. [inf] (DOS 0x210aa8) */

/** active list panel (0x10b = crew, 0x32 = equipment). (DOS 0x161318) */

/** Framebuffer width in pixels (used for the clip span in result_general/result_ship). [asm] (DOS 0x105340) */
extern "C" int g_screen_width;  /**< DOS 0x105340: framebuffer width */
/** Framebuffer height in pixels. [asm] (DOS 0x105344) */
extern "C" int g_screen_height;  /**< DOS 0x105344: framebuffer height */

/** @brief Transporter room main mode handler: allocates the full-screen window and opens transp.mrg,
 *  resets transporter pad/UI state, updates the tricorder's availability, runs the transporter UI
 *  loop (or auto-beam path for world 6), commits the chosen away team and equipment to g_vmstate on
 *  beam-down (result 0x0b) or restores ship lists on cancel, and tears down all allocated resources.
 *  @return Mode exit code (0x0b = beam down to away mission).
 *  @note [dec] DOS VA 0x696db, 2590 bytes. */
int transporter_room_loop(void)
{
  NewwinsWindow *screen_win;
  int result_code;
  int slot;

  /* 1. Allocate the full-screen transporter window and open transp.mrg. */
  screen_win = new ("..\\bridge\\transprm.cpp",0x768) NewwinsWindow(&g_main_window,0,0,g_screen_width - 1,g_screen_height - 1,0);
  g_transp_mrg = new ("..\\bridge\\transprm.cpp",0x76a) MrgFile("transp.mrg");
  blit_set_transparent_color(TRANSPARENT_COLOR);

  /* 2. Reset transporter pads, scroll positions, and UI selection state. */
  for (slot = 0; slot < TRANSP_PAD_COUNT; ++slot) {
    g_transp_pads[slot].crew_obj_id = -1;
    g_transp_pads[slot].leaving_obj_id = -1;
    g_transp_pads[slot].sprite = 0;
  }
  g_transporter_equipment_click_time = 0;
  g_transporter_crew_click_time = 0;
  g_transporter_anim_deadline = 0;
  g_transporter_pad_click_time = -1;
  g_transporter_destination_click_time = -1;
  g_transporter_src_scroll = 0;
  g_transporter_src_sel = 0;
  g_transporter_crew_scroll = 0;
  g_transporter_crew_sel = 0;
  g_transporter_dst_scroll = 0;
  g_transporter_dst_count = 0;
  g_transporter_preview_sprite = 0;
  g_transporter_anim_state = TRANSP_DOOR_CLOSED;
  g_transporter_medkit_taken = 0;
  g_transporter_medtricorder_taken = 0;
  g_transp_list_mode = TRANSP_PANEL_CREW;
  g_transporter_picked_row = -1;
  g_transporter_click_x = 0xffff;
  g_transporter_click_y = 0xffff;
  awaycurs_install_cursor(0,-1);

  /* 3. Ensure the phaser is absent on Morassia (world 3) and present in all other worlds. */
  Object *phaser = object_find(OBJECT_PHASER);
  if (phaser != 0) {
    phaser->flags.fields.low |= OBJ_ACTIVE;
  }
  if (g_vmstate->beamWorld == TRANSP_WORLD_NO_PHASER) {
    g_vmstate->lists[L_SHIP_INVENTORY] = lists_remove(g_vmstate->lists[L_SHIP_INVENTORY], phaser);
  }
  else if (lists_find_node(g_vmstate->lists[L_SHIP_INVENTORY], phaser) == 0) {
    g_vmstate->lists[L_SHIP_INVENTORY] = lists_append(g_vmstate->lists[L_SHIP_INVENTORY], phaser);
  }

  /* 4. Run either the world-6 auto-beam path or the full interactive transporter room UI. */
  if (g_vmstate->beamWorld == TRANSP_WORLD_AUTO_BEAM) {
    g_transporter_panel = 0;
    g_transporter_map_right_button = 0;
    g_transporter_map_left_button = 0;
    g_transporter_selection_down_button = 0;
    g_transporter_pad_window = 0;
    g_transporter_destinations_up_button = 0;
    g_transporter_room_door = 0;
    g_transporter_sprite = 0;
#if defined(FIX_1995_BUGS)                /* the flags of the missing controls are still set: MS-DOS lets the original write to address 0x24 */
    static intptr no_control[(sizeof(NewwinsButton) + sizeof(intptr) - 1) / sizeof(intptr)];
    g_transporter_panel = g_transporter_map_right_button = g_transporter_map_left_button = g_transporter_pad_window = (NewwinsWindow *)no_control;
    g_transporter_selection_up_button = g_transporter_selection_down_button = (NewwinsButton *)no_control;
    g_transporter_destinations_up_button = g_transporter_destinations_down_button = (NewwinsButton *)no_control;
#endif
    transprm_sprite_obj();
    away_ui_build();
    result_code = transprm_apply_mission_team(0);
  }
  else {
    cpputils_show_picture("transp.rm",PICTURE_PALETTE | PICTURE_128_COLOURS | PICTURE_RESET_PALETTE);
    screen_mark_dirty(0,0,g_screen_width - 1,g_screen_height - 1);
    sounds_load_ambient_track("bridgamb.rac",1,0,AMBIENT_VOLUME);
    for (slot = 0; (unsigned int)slot < TRANSP_SOUND_COUNT; ++slot) {
      g_transp_sounds[slot].handle = sound_load_sample(g_transp_sounds[slot].filename,0,g_transp_sounds[slot].flag);
    }
    transprm_build_room_controls(screen_win);
    transprm_sprite_obj();
    away_ui_build();
    WinHandler event;
    event.arg = 1;
    transprm_toggle_map(0, &event, 0);
    result_code = transprm_apply_mission_team(g_difficulty);
    if (g_difficulty != DIFFICULTY_EASY || result_code == 1) {
      result_code = newwins_run_window_events(screen_win, RUN_LOOP);
    }
    else if (g_difficulty == DIFFICULTY_EASY) {
      /* Let the Ensign briefing animation finish before beaming. */
      while (g_transporter_enabled == 1 && (g_transporter_blip_sprite != 0 && (g_transporter_blip_sprite->get_flags() & SPRITE_SHOWN) == 0)) {
        newwins_run_window_events(&g_main_window, RUN_ONCE);
        screen_update_frame();
        transprm_map_tick(0, 0, 0);
        sounds_service();
      }
    }
  }

  /* 5. Commit the away team on beam-down (0x0b), or merge lists back into ship inventory on cancel. */
  if (result_code == TRANSP_RESULT_BEAM_DOWN) {
    for (slot = 0; slot < TRANSP_PAD_COUNT; ++slot) {
      while (g_transp_pads[slot].sprite != 0 &&
             g_transp_pads[slot].sprite->has_path() != 0) {
        newwins_run_window_events(&g_main_window,RUN_ONCE);
        transprm_map_tick(0,0,0);
        screen_update_frame();
      }
    }
    if (g_vmstate->beamWorld != TRANSP_WORLD_AUTO_BEAM) {
      transprm_animate_sliders();
    }
    awaycurs_select_cursor(-1,0);
    awaycurs_idle_cursor_timer(1);
    g_vmstate->selectedId = object_first_crew(g_transporter_crew_away);
    g_vmstate->selected = object_find(g_vmstate->selectedId);

    /* On Lieutenant difficulty, missing a recommended crew member raises away difficulty. */
    if (g_difficulty == DIFFICULTY_NORMAL) {
      int *required_crew = g_mission_parties[g_vmstate->beamWorld - 1].crew;
      while (*required_crew != -1) {
        if (lists_find_node(g_transporter_crew_away, object_find(*required_crew)) == 0) {
          break;
        }
        required_crew++;
      }
      if (*required_crew == -1) {
        *&g_vmstate->hintLevel = 0;
      }
      else {
        *&g_vmstate->hintLevel = 2;
      }
    }
    else {
      *&g_vmstate->hintLevel = g_difficulty;
    }

    if (g_vmstate->beamWorld != TRANSP_WORLD_AUTO_BEAM) {
      transprm_beam_out();
    }
    transprm_take_equipment();
    transprm_free_previews(g_transporter_crew_list);
    transprm_free_previews(g_transporter_crew_away);
    transprm_free_previews(g_transporter_dst_list);
    transprm_free_previews(g_transporter_src_list);
    g_vmstate->crewAboard = g_transporter_crew_list;
    g_vmstate->awayTeam = g_transporter_crew_away;
    g_vmstate->lists[L_INVENTORY] = g_transporter_dst_list;
    g_vmstate->lists[L_SHIP_INVENTORY] = g_transporter_src_list;
    ListNode *away_equip_node = g_vmstate->lists[L_INVENTORY];
    while (away_equip_node != 0) {
      Object *carried_item = (Object *)away_equip_node->data;
      carried_item->flags.fields.low |= OBJ_CARRIED;
      away_equip_node = away_equip_node->next;
    }
  }
  else {
    transprm_free_previews(g_transporter_crew_list);
    transprm_free_previews(g_transporter_crew_away);
    transprm_free_previews(g_transporter_dst_list);
    transprm_free_previews(g_transporter_src_list);
    /* Preserve the DOS cancellation check before merging the inventories. */
    if (SCREEN_CODE(result_code) != 0xff00) {   /* always true, a slip of the original: the mask leaves no such value */
      g_vmstate->crewAboard = lists_concat(g_transporter_crew_list,g_transporter_crew_away);
      g_vmstate->lists[L_SHIP_INVENTORY] = lists_concat(g_transporter_src_list,g_transporter_dst_list);
    }
  }

  /* Clear the carried bit (0x40) on all equipment left on the ship. */
  for (ListNode *ship_equip_node = g_vmstate->lists[L_SHIP_INVENTORY]; ship_equip_node != 0;
      ship_equip_node = ship_equip_node->next) {
    Object *stowed_item = (Object *)ship_equip_node->data;
    stowed_item->flags.fields.low &= ~OBJ_CARRIED;
  }

  /* 6. Release transporter UI sprites, pad sprites, sound samples, transp.mrg, and window. */
  if (g_transporter_map_sprite != 0) {
    delete g_transporter_map_sprite;
    delete g_transporter_dst_sprite;
    delete g_transporter_src_sprite;
    delete g_transporter_blip_sprite;
    g_transporter_map_sprite = 0;
    g_transporter_dst_sprite = 0;
    g_transporter_src_sprite = 0;
    g_transporter_blip_sprite = 0;
  }
  g_transporter_crew_list = g_transporter_src_list = g_transporter_dst_list = g_transporter_crew_away = 0;

  for (slot = 0; slot < TRANSP_PAD_COUNT; ++slot) {
    if (g_transp_pads[slot].sprite != 0) {
      for (ListNode *party_node = g_vmstate->awayTeam; party_node != 0;
          party_node = party_node->next) {
        Object *party_member = (Object *)party_node->data;
        if (g_transp_pads[slot].crew_obj_id == party_member->id) {
          party_node->extra = (void *)(intptr)slot;
          break;
        }
      }
      delete g_transp_pads[slot].sprite;
      g_transp_pads[slot].sprite = 0;
    }
  }
  for (slot = 0; (unsigned int)slot < TRANSP_SOUND_COUNT; ++slot) {
    if (g_transp_sounds[slot].handle != 0) {
      sound_free_sample(g_transp_sounds[slot].handle);
    }
    g_transp_sounds[slot].handle = 0;
  }
  if (g_transporter_room_door != 0) {
    delete g_transporter_room_door;
  }
  if (g_transporter_sprite != 0) {
    delete g_transporter_sprite;
  }
  if (g_transp_mrg != 0) {
    delete g_transp_mrg;
    g_transp_mrg = 0;
  }
  delete screen_win;
  return (short)result_code;
}

/** @brief Copies a name and cuts it until it is narrower than 150 pixels.
 *  @note DOS VA 0x6a0f9, 106 bytes. */
byte * transprm_truncate_name(char *name)

{
  
  strcpy(g_transporter_name_buf,name);
  while( true ) {
    if ((int)text_pixel_width((const char *)g_transporter_name_buf,strlen(g_transporter_name_buf)) < 0x96) break;
    g_transporter_name_buf[strlen(g_transporter_name_buf) - 1] = 0;
  }
  return g_transporter_name_buf;
}

/** @brief Populates the transporter equipment and crew lists, creates their preview sprites, and updates phaser charge.
 *  @note [asm] DOS VA 0x6a163, 876 bytes. */
void transprm_sprite_obj(void)
{
  int i;
  ListNode *list_node;
  Object *crew;
  int *phaser_map;
  int hide_phaser;
  Object *communicator;

  g_transporter_src_list = g_vmstate->lists[L_SHIP_INVENTORY];
  g_transporter_src_count = 0;
  communicator = object_find(OBJECT_COMMUNICATOR);
  if (lists_find_node(g_transporter_src_list, communicator) != 0) {
    g_transporter_src_list = lists_remove(g_transporter_src_list, communicator);
  }
  hide_phaser = 1;
  phaser_map = (int *)loader_load_phaser_map(g_vmstate->beamWorld);
  if (phaser_map != 0) {
    for (i = 0; i < *phaser_map; ++i) {
      if (phaser_map[i + 1] >> 0x10 != 0) {
        hide_phaser = 0;
        break;
      }
    }
    mem_free(phaser_map, "..\\bridge\\transprm.cpp", 0x889);
  }
  if (hide_phaser) {
    Object *phaser = object_find(OBJECT_PHASER);
    if (lists_find_node(g_transporter_src_list, phaser) != 0) {
      g_transporter_src_list = lists_remove(g_transporter_src_list, phaser);
    }
  }
  for (list_node = g_transporter_src_list; list_node != 0;
       list_node = list_node->next) {
    crew = (Object *)list_node->data;
    crew->screen = -1;
    crew->flags.packed |= OBJ_CARRIED;
    g_transporter_src_count = g_transporter_src_count + 1;
    list_node->extra =
        new("..\\bridge\\transprm.cpp", 0x89a) Sprite(newwins_icon_file(crew->id), 0);
    ((Sprite *)list_node->extra)->hide_sprite();
    mono_print("SPRITE FOR OBJ: %x\n", ((Object *)list_node->data)->id);
  }
  g_transporter_crew_count = 0;
  g_transporter_crew_list = g_vmstate->crewAboard;
  for (list_node = g_transporter_crew_list; list_node != 0;
       list_node = list_node->next) {
    crew = (Object *)list_node->data;
    g_transporter_crew_count = g_transporter_crew_count + 1;
    list_node->extra =
        new("..\\bridge\\transprm.cpp", 0x8a9) Sprite(newwins_icon_file(crew->id), 0);
    ((Sprite *)list_node->extra)->hide_sprite();
    crew->region = -1;
    if (crew->phaser != 0) {
      if (crew->phaser->health < crew->phaser->max_health) {
        int recharge = (int)(g_game_clock - crew->phaser->last_recovery_time) / SECONDS(60);
        if (recharge + crew->phaser->health > crew->phaser->stun_health) {
          crew->phaser->health += recharge;
        }
        else {
          crew->phaser->health = crew->phaser->stun_health + RECOVERED_HEALTH;
        }
        if (g_vmstate->beamWorld == WORLD_UNITY_DEVICE) {
          crew->phaser->health = crew->phaser->max_health;
        }
        if (crew->phaser->health > crew->phaser->max_health) {
          crew->phaser->health = crew->phaser->max_health;
        }
        crew->diff_record_phaser();
      }
      crew->phaser->last_recovery_time = g_game_clock;
    }
  }
}

/** @brief Returns the truncated display name of the Nth item in the available equipment list.
 *  @note [asm] DOS VA 0x6a4cf, 69 bytes. */
byte * transprm_equipment_name(int index)
{
  Object *object;
  ListNode *node;

  node = lists_nth(g_transporter_src_list, index);
  object = (Object *)node->data;
  return transprm_truncate_name(object->name);
}

/** @brief Returns the truncated display name of the Nth member in the available crew list.
 *  @note [asm] DOS VA 0x6a514, 69 bytes. */
byte * transprm_crew_name(int index)
{
  Object *object;
  ListNode *node;

  node = lists_nth(g_transporter_crew_list, index);
  object = (Object *)node->data;
  return transprm_truncate_name(object->name);
}

/** @brief Puts the crew and the equipment that the current mission calls for on the pads and in the away team's hands.
 *  @param difficulty 2: only plays the scene, the player chooses.
 *  @return 1 when there is no mission to beam down to, else 0xb.
 *  @note DOS VA 0x6a559, 677 bytes. */
int transprm_apply_mission_team(int difficulty)
{
  ListNode *node;
  int *id;
  int world;
  int index;

  speeches_item_take_by_id(OBJECT_PHASER);
  speeches_item_take_by_id(OBJECT_TRICORDER);
  world = g_vmstate->beamWorld;
  if (world == -1 || g_vmstate->beamWorld == 0) {
    g_transporter_selection_valid = 0;
    return 1;
  }
  g_transporter_selection_valid = 1;
  awaycurs_idle_cursor_timer(1);
  if (difficulty != 2) {
    int slot = 0;
    id = g_mission_parties[world - 1].crew;
    while (*id != -1) {
      index = 0;
      for (node = g_transporter_crew_list; node != 0; node = node->next) {
        if (((Object *)node->data)->id == *id) {
          transprm_pad_assign_crew(index,slot);
          if (g_transp_pads[slot].sprite != 0) {
            g_transp_pads[slot].sprite->hide_sprite();
            slot++;
          }
          break;
        }
        index++;
      }
      id++;
    }
    slot = 0;
    id = g_mission_parties[world - 1].crew;
    while (*id != -1) {
      if (g_transp_pads[slot].sprite != 0) {
        transprm_walk_crew(slot,1);
        int frame = g_transp_pads[slot].sprite->get_frame();
        int tries = 0;
        while (1) {
          if (g_transp_pads[slot].sprite->get_frame() != frame) {
            frame = g_transp_pads[slot].sprite->get_frame();
            if (tries++ >= WALK_FRAMES) {
              break;
            }
            if (g_transp_pads[slot].sprite->has_path() == 0) {
              g_transp_pads[slot].sprite->set_animation(ANIM_ON_PAD);
              break;
            }
          }
          newwins_run_window_events(&g_main_window,RUN_ONCE);
          transprm_map_tick(0,0,0);
        }
      }
      slot++;
      id++;
    }
    id = g_mission_parties[world - 1].equipment;
    while (*id != -1) {
      index = 0;
      for (node = g_transporter_src_list; node != 0; node = node->next) {
        if (((Object *)node->data)->id == *id) {
          speeches_item_take(index,0);
          break;
        }
        index++;
      }
      id++;
    }
  }
  awaycurs_idle_cursor_timer(0);
  return TRANSP_RESULT_BEAM_DOWN;
}

/** @brief Adds the chosen equipment to the away team's inventory, then puts the communicator (object 0x7002) on the list. [inf]
 *  @note Mac TrekGame.ppc: 0x181688.
 *  @note DOS VA 0x6a7fe, 100 bytes. */
void transprm_take_equipment(void)

{
  ListNode *node;
  Object *communicator;
  
  for (node = g_transporter_dst_list; node != 0x0;
      node = node->next) {
    awayteam_inventory_add(((Object *)node->data)->id);
  }
  communicator = object_find(OBJECT_COMMUNICATOR);
  g_transporter_dst_list = lists_append(g_transporter_dst_list,communicator);
  return;
}

/** @brief Returns the sprite's current animation frame (+0x90).
 *  @note DOS VA 0x6a910, 34 bytes.
 *  @note Looks out of place in this file: probably an inline function of a header, of which the compiler left one copy in the first module that used it. [inf] */
int Sprite::get_frame()

{
  return this->frame;
}

/* ---- the globals that this module owns ---- */
/** What a landing party takes along: object ids, ended by -1. */
static int mission_equipment_0[] = {-1};
/** What a landing party takes along: object ids, ended by -1. */
static int mission_equipment_1[] = {28676, 327956, 327958, 131340, 131346, 131370, 132100, 132101, 133659, 133658, 135690, -1};
/** What a landing party takes along: object ids, ended by -1. */
static int mission_equipment_2[] = {28672, 28676, 197900, 197652, 197656, 197657, 197655, 196864, 198167, 198162, 198168, 198414, 198415, 198417, 198425, 198662, 198663, 198664, 198665, 197670, 197671, 197672, -1};
/** What a landing party takes along: object ids, ended by -1. */
static int mission_equipment_3[] = {28672, 28676, 263937, 263940, 263941, 263944, 263945, 263946, -1};
/** What a landing party takes along: object ids, ended by -1. */
static int mission_equipment_4[] = {331014, 331015, 331016, 331017, 331018, 331019, 331020, 331021, 328971, 329229, 329230, 329231, 328778, 328779, 328780, 328781, 329999, 327956, 327958, -1};
/** What a landing party takes along: object ids, ended by -1. */
static int mission_equipment_5[] = {327956, 327958, -1};
TransporterPad g_transp_pads[4] = {{225, 85, 250, 231, 240, -1, -1}, {378, 85, 404, 231, 240, -1, -1}, {276, 87, 300, 229, 236, -1, -1},
    {327, 87, 348, 229, 236, -1, -1}};
SpriteWaypoint g_pad_enter_path[6] = {{38, 289, 0, 0, 0, 256}, {290, 277, 3, 0, 0, 256}, {326, 248, 3, 0, 0, 256}, {326, 243, 0, 0, 0,
    256}, {0, 0, 0, 0, 0, 244}, {0, 0, 0, 0, 0, 244}};
SpriteWaypoint g_pad_exit_path[4] = {{0}, {326, 248, 9, 0, 0, 244}, {290, 277, 9, 0, 0, 256}, {38, 289, 9, 0, 0, 256}};
MissionParty g_mission_parties[8] = {{{-1}, (int *)mission_equipment_0}, {{0, 2, 6, 7, -1}, (int *)mission_equipment_1}, {{2, 4, 3, 5,
    -1}, (int *)mission_equipment_2}, {{1, 4, 5, 6, -1}, (int *)mission_equipment_3}, {{1, 2, 3, 6, -1}, (int *)mission_equipment_4},
    {{0, 2, 4, 8, -1}, (int *)mission_equipment_0}, {{0, 2, 6, 3, -1}, (int *)mission_equipment_5}, {{0, 2, 4, 3, -1},
    (int *)mission_equipment_4}};
int g_transporter_crew_voice_ids[9] = {180, 181, 182, 183, 184, 185, 186, 188, 187};
int g_transporter_row_y[6] = {300, 323, 346, 369, 392, 415};
int g_transporter_item_x[10] = {71, 125, 179, 233, 286, 357, 411, 465, 519, 572};
MapMarkPlace g_transporter_slot_pos_table[9] = {{418, 415}, {418, 415}, {213, 339}, {272, 343}, {104, 356}, {302, 373}, {213, 339},
    {177, 326}, {302, 373}};
TranspSoundEntry g_transp_sounds[TRANSP_SOUND_COUNT] = {{"scann.mac", 1}, {"dooropen.rac", 0}, {"doorclos.mac", 0}, {"trnscnfm.rac", 0}};
int g_transporter_anim_state = 3;
int g_transp_list_mode = 267;
int g_transporter_picked_row = -1;
int g_transporter_enabled = 1;
char *g_text_picard_spt[9] = {"Picard.spt", "Riker.spt", "Data.spt", "Troi.spt", "Worf.spt", "Crusher.spt", "Laforge.spt",
    "fedmale.spt", "fedfmale.spt"};
PopupMenuRow g_transporter_door_menu[3] = {{"Bridge"}, {"Engineering", 9}, {"Holodeck", 10}};
DragStart g_transporter_selected_id;
byte g_transporter_name_buf[64];
MrgFile *g_transp_mrg;
Sprite *g_transporter_map_sprite;
Sprite *g_transporter_dst_sprite;
Sprite *g_transporter_room_door;
Sprite *g_transporter_sprite;
Sprite *g_transporter_src_sprite;
Sprite *g_transporter_blip_sprite;
Sprite *g_transporter_preview_sprite;
int g_transporter_selection_valid;
NewwinsWindow *g_transporter_map_left_button;
NewwinsWindow *g_transporter_map_right_button;
NewwinsWindow *g_transporter_panel;
NewwinsWindow *g_transporter_pad_window;
NewwinsButton *g_transporter_selection_up_button;
NewwinsButton *g_transporter_selection_down_button;
NewwinsButton *g_transporter_destinations_up_button;
NewwinsButton *g_transporter_destinations_down_button;
int g_transporter_src_pos;
int g_transporter_src_target;
int g_transporter_dst_pos;
int g_transporter_dst_target;
int g_transporter_src_marker_arrived;
int g_transporter_dst_marker_arrived;
int g_transporter_click_handled;
ListNode *g_transporter_crew_list;
int g_transporter_crew_scroll;
int g_transporter_crew_sel;
int g_transporter_crew_count;
ListNode *g_transporter_src_list;
int g_transporter_src_count;
int g_transporter_src_scroll;
int g_transporter_src_sel;
int g_transporter_dst_scroll;
int g_transporter_dst_count;
ListNode *g_transporter_dst_list;
ListNode *g_transporter_crew_away;
char g_transporter_click_pending;
short g_transporter_click_x;
short g_transporter_click_y;
int g_transporter_medkit_taken;
int g_transporter_medtricorder_taken;
int g_transporter_equipment_click_time;
int g_transporter_crew_click_time;
int g_transporter_pad_click_time;
int g_transporter_destination_click_time;
int g_transporter_anim_deadline;
