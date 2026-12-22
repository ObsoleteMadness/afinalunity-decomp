/** @file awayteam.cpp */

#define NOPROTO_dbgmenu_combat_enterprise_kill
#define NOPROTO_dbgmenu_combat_exit_result
#define NOPROTO_dbgmenu_combat_enter_result
#define NOPROTO_dbgmenu_break_out
#define NOPROTO_combat_clear_view
#define NOPROTO_awayteam_current_person
#define NOPROTO_awayteam_next_person
#define NOPROTO_awayteam_redraw_inventory
#define NOPROTO_awayteam_inventory_scroll_down
#define NOPROTO_awayteam_toggle_polys_on
#define NOPROTO_awayteam_toggle_objs_on
#define NOPROTO_awayteam_toggle_bitmaps_on
#define NOPROTO_awayteam_start_arrival_track
#define NOPROTO_awayteam_start_room_ambience
#define NOPROTO_awayteam_walk_speed
#define NOPROTO_dbgmenu_combat_toggle_debug
#define NOPROTO_awayteam_update_crew
#define NOPROTO_awayteam_inventory_hover
#define NOPROTO_awayteam_screen_hover
#define NOPROTO_awayteam_screen_drag
#define NOPROTO_awayteam_handle_action_event
#define NOPROTO_awayteam_draw_phaser_slider
#define NOPROTO_awayteam_phaser_slide
#define NOPROTO_awayteam_open_admin_menu
#define NOPROTO_awayteam_contact_ship
#define NOPROTO_awayteam_draw_verbs
#define NOPROTO_awayteam_draw_status_line
#define NOPROTO_awayteam_verb_click
#define NOPROTO_awayteam_phaser_hover
#define NOPROTO_awayteam_key
#define NOPROTO_awayteam_inventory_click
#define NOPROTO_awayteam_inventory_scroll_up
#define NOPROTO_awayteam_draw_inventory_slot
#define NOPROTO_awayteam_world_tick
#define NOPROTO_away_ui_build
#define NOPROTO_awayteam_load_room_ambience
#define NOPROTO_awayteam_ambience_tick
#define NOPROTO_awayteam_screen_tick
#define NOPROTO_dbgmenu_objects_display_object
#define NOPROTO_awayteam_draw_regions
#define NOPROTO_awayteam_draw_object_boxes
#define NOPROTO_awayteam_draw_object_origins

#define NOPROTO_awaycurs_3fa61
#define NOPROTO_awayteam_draw_health_bar
#define NOPROTO_awayteam_object_at
#define NOPROTO_awayteam_pick_object
#define NOPROTO_awayteam_sprite_has_path
#define NOPROTO_awayteam_describe_use
#define NOPROTO_awayteam_current_person_set
#define NOPROTO_newwins_icon_file
#define NOPROTO_newwins_sprite_show
#define NOPROTO_newwins_get_layer
#define NOPROTO_newwins_add_item
#define NOPROTO_newwins_run_window_events
#define NOPROTO_object_perform_action
#define NOPROTO_resmgr_entry_ptr
#define NOPROTO_sound_load_sample
#define NOPROTO_awayteam_enable_walk
#define NOPROTO_awayteam_inventory_add
#define NOPROTO_awayteam_unlock_cursor
#define NOPROTO_awayteam_inventory_remove
#define NOPROTO_trigger_tick
#define NOPROTO_util_alloc_zeroed
#define NOPROTO_util_free
#define NOPROTO_away_mission_loop
#define NOPROTO_awayteam_draw_animated_image
#define NOPROTO_gauge_draw_icons
#define NOPROTO_gauge_draw_ten
#define NOPROTO_gauge_draw_segments
#define NOPROTO_gauge_draw
#define NOPROTO_awayteam_walk_to
#define NOPROTO_awayteam_label_region
#define NOPROTO_awayteam_draw_path
#define NOPROTO_awayteam_create_hud_windows
#define NOPROTO_awayteam_say_fail_line
#define NOPROTO_awaycurs_idle_cursor_timer
#define NOPROTO_awayteam_draw_image_item
#define NOPROTO_awayteam_draw_lamp
#define NOPROTO_awayteam_draw_image_pair
#define NOPROTO_panel_button_draw
#define NOPROTO_panel_button_draw_text
#define NOPROTO_panel_slider_reset
#define NOPROTO_awayteam_draw_frame
#define NOPROTO_label_draw
#define NOPROTO_label_draw_highlighted
#define NOPROTO_gauge_draw_wide
#define NOPROTO_color_box_draw
#define NOPROTO_awayteam_draw_panel_text
#define NOPROTO_awayteam_show_panel_text
#define NOPROTO_awayteam_select_person
#define NOPROTO_awayteam_set_combadge_state
#define NOPROTO_awayteam_pump
#define NOPROTO_awayteam_draw_debug_label
#define NOPROTO_awayteam_sprite_stop_walk
#define NOPROTO_awayteam_sprite_pause_walk
#define NOPROTO_panel_draw
#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
/* classes.h (the decompiler's class list) has an older Object and WorldObj; this module uses the ones of object.h. */
#define Object DraftObject
#define WorldObj DraftWorldObj
#define PhaserData DraftPhaserData
#define ListNode DraftListNode
#include "classes.h"
#undef Object
#undef WorldObj
#undef PhaserData
#undef ListNode
#include "object.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
#include <stdlib.h>
#include "lists.h"
#include "away.h"
#include "choice_window.h"

/** Framebuffer width in pixels (used for the clip span in result_general/result_ship). [asm] Was Ghidra DAT_00105340 (DOS 0x105340). */
#define g_screen_width (DAT_00105340)

/** Framebuffer height in pixels. [asm] Was Ghidra DAT_00105344 (DOS 0x105344). */
#define g_screen_height (DAT_00105344)

/** Main screen window record pumped by newwins_run_window_events (boot legal screen, energize effect, ...). [inf] Was Ghidra DAT_0018aa44 (DOS 0x18aa44). */
#define g_main_window (DAT_0018aa44)

/** Set to 1 while a talk line is being shown, cleared afterwards. [inf] Was Ghidra DAT_001683c0 (DOS 0x1683c0). */
#define g_talk_active (DAT_001683c0)

/** Master flag: non-zero when the sound driver is up and cues may be scheduled (g_unit_audio_enabled in globals.txt). [asm] Was Ghidra DAT_00189558 (DOS 0x189558). */
#define g_audio_enabled (DAT_00189558)

/** Ambient/background audio enabled flag checked in units_control_audio. [inf] Was Ghidra DAT_00189559 (DOS 0x189559). */
#define g_ambient_audio_enabled (DAT_00189559)

/** Value copied into the sub-record at +0xc. [inf] Was Ghidra DAT_0021092c (DOS 0x21092c). */
#define g_space_env_c (DAT_0021092c)

/** Title screen flag set to 1. [inf] Was Ghidra DAT_0020fd85 (DOS 0x20fd85). */
#define g_ambience_arrival_playing (DAT_0020fd85)

/** Title screen flag cleared to 0. [inf] Was Ghidra DAT_0020fd86 (DOS 0x20fd86). */
#define g_ambience_room_loaded (DAT_0020fd86)

/** Title screen flag set to 1. [inf] Was Ghidra DAT_0020fd87 (DOS 0x20fd87). */
#define g_ambience_arrival_started (DAT_0020fd87)

/** Debug toggle: polygons shown. [inf] Was Ghidra DAT_0020fcc4 (DOS 0x20fcc4). */
#define g_away_polys_on (DAT_0020fcc4)

/** Label buffer "Toggle Polys   ON/OFF". [inf] Was Ghidra DAT_0020fcdc (DOS 0x20fcdc). */
#define g_away_polys_label (DAT_0020fcdc)

/** Debug toggle: objects shown. [inf] Was Ghidra DAT_0020fcc8 (DOS 0x20fcc8). */
#define g_away_objs_on (DAT_0020fcc8)

/** Label buffer "Toggle Objs    ON/OFF". [inf] Was Ghidra DAT_0020fcd4 (DOS 0x20fcd4). */
#define g_away_objs_label (DAT_0020fcd4)

/** Debug toggle: bitmaps shown. [inf] Was Ghidra DAT_0020fccc (DOS 0x20fccc). */
#define g_away_bitmaps_on (DAT_0020fccc)

/** Label buffer "Toggle Bitmaps ON/OFF". [inf] Was Ghidra DAT_0020fcd8 (DOS 0x20fcd8). */
#define g_away_bitmaps_label (DAT_0020fcd8)

/** Table (stride 0xc) upper bound of a range. [inf] Was Ghidra DAT_001597ec (DOS 0x1597ec). */
#define g_away_range_hi (DAT_001597ec)

/** Table (stride 0xc) lower bound of a range. [inf] Was Ghidra DAT_001597e8 (DOS 0x1597e8). */
#define g_away_range_lo (DAT_001597e8)

/** Table (stride 0xc) format string of the range readout. [inf] Was Ghidra DAT_001597e4 (DOS 0x1597e4). */
#define g_away_range_fmt (DAT_001597e4)

/** Click lock flag in awayteam_handle_action_event. [inf] Was Ghidra DAT_0020fca8 (DOS 0x20fca8). */
#define g_away_click_lock (DAT_0020fca8)

/** Away-mission flag tested in away_ui_build. [inf] Was Ghidra DAT_0020fcd0 (DOS 0x20fcd0). */
#define g_away_flag_d0 (DAT_0020fcd0)

/** Linked list of away-mission objects walked by away_mission_loop. [inf] Was Ghidra DAT_002115c8 (DOS 0x2115c8). */
#define g_away_object_list (DAT_002115c8)

extern char g_health_row_empty[12];          /**< DOS 0x15975c one row pair of the health bar (10 bytes) above the health */
extern char g_health_row_ok[12];             /**< DOS 0x159768 between the stun level and the health */
extern char g_health_row_stunned[12];        /**< DOS 0x159774 below the stun level */
char *newwins_icon_file(int id);
int newwins_get_layer(void *sprite);
int awaycurs_3fa61(char mode, int x, int y, dword *region, int unknown);
void *resmgr_entry_ptr(MrgFile *archive, short index);
void *sound_load_sample(char *name, char unknown, char unknown2);
int newwins_run_window_events(void *window, int count);
void newwins_sprite_show(void *sprite);
int newwins_add_item(void *window, WinHandler *handler);
unsigned object_perform_action(Object *target, char action, int actor, int tool, int x, int y);
void awayteam_draw_health_bar(int x, int y, int health, int stunned);
void awayteam_current_person_set(int next);
Object *awayteam_object_at(WinInput *click, ListNode *list);
Object *awayteam_pick_object(WinInput *click);
void awayteam_describe_use(Object *tool, Object *target);
void trigger_tick(char unknown);
extern char *g_away_contact_answers[];       /**< DOS 0x159780 */
/** Puts the tool in hand back into the inventory row. */
#define DESELECT_ITEM() \
  if (g_away_selected_item != 0) { \
    newwins_sprite_show(g_away_selected_item->sprite); \
    awaycurs_install_cursor(0, -1); \
    g_away_selected_item = 0; \
  }
void awayteam_enable_walk(char enabled);
int awayteam_draw_phaser_slider(NewwinsWindow *window);
int awayteam_phaser_slide(NewwinsWindow *window, WinHandler *handler, void *input);
int awayteam_open_admin_menu(NewwinsWindow *window, WinHandler *handler, WinInput *input);
int awayteam_contact_ship(void);
int awayteam_draw_verbs(NewwinsWindow *window, WinHandler *handler, WinInput *input);
int awayteam_verb_click(NewwinsWindow *window, WinHandler *handler, WinInput *input);
int awayteam_phaser_hover(NewwinsWindow *window, WinHandler *handler, void *input);
int awayteam_key(NewwinsWindow *window, WinHandler *handler, void *input);
int awayteam_inventory_click(NewwinsWindow *window, WinHandler *handler, void *input);
int awayteam_inventory_scroll_up(void);
int awayteam_draw_inventory_slot(NewwinsWindow *window, WinHandler *handler);
void awayteam_inventory_add(int id);
void awayteam_unlock_cursor(int id);
void awayteam_inventory_remove(int id);
int awayteam_screen_tick(NewwinsWindow *window, WinHandler *handler, void *input);
int awayteam_sprite_has_path(void *sprite);
void awayteam_create_hud_windows(NewwinsWindow *screen);
void awayteam_draw_animated_image(AnimatedImage *image);
void gauge_draw_icons(Gauge *gauge);
void gauge_draw_ten(Gauge *gauge);
void gauge_draw_segments(Gauge *gauge);
void gauge_draw(Gauge *gauge);
void dbgmenu_combat_toggle_debug(void);
void awayteam_say_fail_line(undefined4 result, undefined4 action);
int awayteam_handle_action_event(NewwinsWindow *window, WinHandler *handler, void *input);
int awayteam_world_tick(NewwinsWindow *window, WinHandler *handler, void *input);
void away_ui_build(void);
int away_mission_loop(int beam_in);
int awayteam_walk_to(Object *walker, ScreenPoint *destination, void *done);
void dbgmenu_objects_display_object(void);
void awayteam_label_region(ScreenRegion *region);
void awayteam_draw_path(int count, PathPoint *path);
void awayteam_draw_regions(void);
void awayteam_draw_object_boxes(void);
void awayteam_draw_object_origins(void);
extern signed char g_ctype_table[];          /**< DOS 0x102880 the C library's character classes; 0xe0: a letter or digit */
void awaycurs_idle_cursor_timer(char enable);
void awayteam_draw_image_item(ImageItem *item);
void awayteam_draw_lamp(LampItem *lamp);
void awayteam_draw_image_pair(ImagePair *pair);
void panel_button_draw(PanelButton *button);
void panel_button_draw_text(PanelButton *button);
void panel_slider_reset(PanelSlider *slider);
void awayteam_draw_frame(ShortRect *rect);
void label_draw(LabelItem *label);
void label_draw_highlighted(LabelItem *label);
void gauge_draw_wide(Gauge *gauge);
void color_box_draw(ColorBox *box);
void combat_clear_view(void);
void awayteam_draw_panel_text(int x, int y, char *text);
void awayteam_show_panel_text(char *text);
void awayteam_select_person(int id);
int awayteam_current_person(void);
int awayteam_next_person(void);
int awayteam_draw_status_line(NewwinsWindow *window);
void awayteam_redraw_inventory(void);
int awayteam_inventory_scroll_down(void);
void awayteam_set_combadge_state(int hidden, int can_call_ship);
void awayteam_start_room_ambience(void);
void awayteam_ambience_tick(void);
void awayteam_pump(unsigned what);
void awayteam_draw_debug_label(char *text, int x, int y);
void awayteam_sprite_stop_walk(Sprite *sprite);
void awayteam_sprite_pause_walk(Sprite *sprite);
int awayteam_walk_speed(void);
void panel_draw(Panel *panel);
int crt_rand(...);
int runtime_b0b03(...);
void dbgmenu_combat_enterprise_kill(void);
void dbgmenu_combat_exit_result(void);
void dbgmenu_combat_enter_result(void);
void dbgmenu_break_out(void);
void awayteam_toggle_polys_on(void);
void awayteam_toggle_objs_on(void);
void awayteam_toggle_bitmaps_on(void);
void awayteam_start_arrival_track(void);

int runtime_b2860(...);
int runtime_b55b8(...);
int runtime_b5935(...);
int runtime_b595a(...);
int runtime_b700e(...);
int runtime_b70af(...);
void awayteam_update_crew(void);
int awayteam_inventory_hover(NewwinsWindow *window, WinHandler *handler, WinInput *input);
int awayteam_screen_hover(NewwinsWindow *window, WinHandler *handler, void *input);
int awayteam_screen_drag(NewwinsWindow *window, WinHandler *handler, void *input);
void awayteam_load_room_ambience(void);

void dbgmenu_combat_enterprise_kill(void)

{
  undefined1 local_64 [60];
  undefined1 local_28 [4];
  undefined4 local_24;
  undefined4 local_20;
  undefined4 local_1c;
  undefined4 local_18;
  undefined4 local_14;
  
  if (g_Combat_211380 == (Combat *)0x0) {
    mono_message("ERROR: Space combat not initialized yet.");
  }
  else if (*(int *)&g_Combat_211380->field_0xc == 0) {
    mono_message("ERROR: No selected enterprise.");
  }
  else if (*(int *)(*(int *)&g_Combat_211380->field_0xc + 0x24) != 0) {
    mono_message("ERROR: enterprise is already dead.");
  }
  else {
    if (*(int *)(*(int *)&g_Combat_211380->field_0xc + 0xcc) == 0) {
      mono_message("ERROR: enterprise has no object pointer.");
    }
    else if (*(int *)(*(int *)(*(int *)&g_Combat_211380->field_0xc + 0xcc) + 0x44) == 0) {
      mono_message("ERROR: Seems that Steve Tsai has not updated PHASER.MAP!");
      runtime_b0b03(local_64,"NOTE: Object id %d\n", **(undefined4 **)(*(int *)&g_Combat_211380->field_0x4 + 0xcc));
      mono_message(local_64);
    }
    else {
      local_28[0] = 6;
      local_24 = *(undefined4 *)(*(int *)&g_Combat_211380->field_0xc + 0xcc);
      local_20 = 0xffffffff;
      local_1c = 0;
      local_18 = 0xffffffff;
      local_14 = 0xffffffff;
      ai_76fb9(local_28);
    }
  }
  return;
}

void dbgmenu_combat_exit_result(void)

{
  if (g_Combat_211380 == (Combat *)0x0) {
    mono_message("ERROR: Space combat not initialized yet.");
  }
  else if (*(int *)&g_Combat_211380->field_0x34 == 0) {
    mono_message("ERROR: No exit object.");
  }
  else {
    ai_7696e(*(undefined4 *)&g_Combat_211380->field_0x34);
  }
  return;
}

void dbgmenu_combat_enter_result(void)

{
  if (g_Combat_211380 == (Combat *)0x0) {
    mono_message("ERROR: Space combat not initialized yet.");
  }
  else if (*(int *)&g_Combat_211380->field_0x30 == 0) {
    mono_message("ERROR: No enter object.");
  }
  else {
    ai_7696e(*(undefined4 *)&g_Combat_211380->field_0x30);
  }
  return;
}

void dbgmenu_break_out(void)

{
  mono_print("breakout()\n");
  return;
}

/** @brief (inferred [inf]) contains the string "Undefined type for item[%d] (type: %d?)\\n"
 *  @note DOS VA 0x31144, 502 bytes. */
void panel_draw(Panel *panel)
{
  unsigned i;

  for (i = 0; i < panel->count; i++) {
    if (panel->items[i].visible) {
      switch (panel->items[i].type) {
      case PANEL_BUTTON:
        panel_button_draw((PanelButton *)panel->items[i].widget);
        break;
      case PANEL_LABEL:
        label_draw((LabelItem *)panel->items[i].widget);
        break;
      case PANEL_FRAME:
        awayteam_draw_frame((ShortRect *)panel->items[i].widget);
        break;
      case PANEL_GAUGE:
        gauge_draw((Gauge *)panel->items[i].widget);
        break;
      case PANEL_LAMP:
        awayteam_draw_lamp((LampItem *)panel->items[i].widget);
        break;
      case PANEL_IMAGE:
        awayteam_draw_image_item((ImageItem *)panel->items[i].widget);
        break;
      case PANEL_SLIDER:
        panel_slider_reset((PanelSlider *)panel->items[i].widget);
        break;
      case PANEL_ANIMATION:
        awayteam_draw_animated_image((AnimatedImage *)panel->items[i].widget);
        break;
      case PANEL_IMAGE_PAIR:
        awayteam_draw_image_pair((ImagePair *)panel->items[i].widget);
        break;
      case PANEL_COLOR_BOX:
        color_box_draw((ColorBox *)panel->items[i].widget);
        break;
      case PANEL_TEXT_BUTTON:
        panel_button_draw_text((PanelButton *)panel->items[i].widget);
        break;
      case PANEL_SMALL_LABEL:
        label_draw_highlighted((LabelItem *)panel->items[i].widget);
        break;
      default:
        mono_print("Undefined type for item[%d] (type: %d?)\n", i, panel->items[i].type);
        i = panel->count;
      }
    }
  }
}

/** @brief Draws a panel image, if it has one.
 *  @note DOS VA 0x3136a, 82 bytes. */
void awayteam_draw_image_item(ImageItem *item)
{
  if (item->image != 0) {
    screen_draw_transparent(item->x, item->y, item->image);
    awayteam_update_span_bounds(item->x, item->y, item->right, item->bottom);
  }
}

/** @brief Draws a two-state indicator: one image lit, another unlit.
 *  @note DOS VA 0x313bc, 131 bytes. */
void awayteam_draw_lamp(LampItem *lamp)
{
  if (lamp->lit_image != 0 && lamp->unlit_image != 0) {
    if (lamp->lit) {
      screen_draw_transparent(lamp->x, lamp->y, lamp->lit_image);
    }
    else {
      screen_draw_transparent(lamp->x, lamp->y, lamp->unlit_image);
    }
    awayteam_update_span_bounds(lamp->x, lamp->y, lamp->right, lamp->bottom);
  }
}

/** @brief Draws two images side by side at fixed places (134,314) and (254,314).
 *  @note DOS VA 0x3143f, 141 bytes. */
void awayteam_draw_image_pair(ImagePair *pair)
{
  if (pair->left_image != 0 && pair->right_image != 0) {
    screen_draw_transparent(0x86, 0x13a, pair->left_image);
    awayteam_update_span_bounds(0x86, 0x13a, 0xf5, 0x1a2);
    screen_draw_transparent(0xfe, 0x13a, pair->right_image);
    awayteam_update_span_bounds(0xfe, 0x13a, 0x16d, 0x1a2);
  }
}

/** @brief Draws a panel button, up or pressed.
 *  @note Mac TrekGame.ppc: 0x185e80.
 *  @note DOS VA 0x315c7, 130 bytes. */
void panel_button_draw(PanelButton *button)
{
  if (button->pressed) {
    if (button->pressed_image == 0) {
      return;
    }
    screen_draw_transparent(button->x, button->y, button->pressed_image);
  }
  else {
    if (button->image == 0) {
      return;
    }
    screen_draw_transparent(button->x, button->y, button->image);
  }
  awayteam_update_span_bounds(button->x, button->y, button->right, button->bottom);
}

/** @brief Draws a panel button with its text; the text moves right when there is an icon.
 *  @note DOS VA 0x31649, 262 bytes. */
void panel_button_draw_text(PanelButton *button)
{
  cpputils_fill_rect(button->x + 1, button->y + 1, button->right, button->bottom, 0);
  if (button->pressed) {
    if (button->pressed_image == 0) {
      return;
    }
    screen_draw_transparent(button->x, button->y, button->pressed_image);
  }
  else {
    if (button->image == 0) {
      return;
    }
    screen_draw_transparent(button->x, button->y, button->image);
  }
  if (button->text != 0) {
    awayteam_select_font(2);
    if (button->has_icon != 0) {
      screen_draw_text_alias(button->text_x + 0xf, button->text_y, button->text);
    }
    else {
      screen_draw_text_alias(button->text_x, button->text_y, button->text);
    }
  }
  awayteam_update_span_bounds(button->x, button->y, button->right, button->bottom);
}

/** @brief Draws a slider with its knob at rest and marks it as not dragged.
 *  @note DOS VA 0x3174f, 117 bytes. */
void panel_slider_reset(PanelSlider *slider)
{
  screen_draw_transparent(slider->x, slider->y, slider->image);
  screen_draw_transparent(slider->knob_x, slider->knob_y, slider->knob_image);
  slider->dragging = 0;
  slider->offset = 0;
  awayteam_update_span_bounds(slider->x, slider->y, slider->right, slider->bottom);
}

/** @brief Draws a grey frame along a rectangle.
 *  @note DOS VA 0x317c4, 225 bytes. */
void awayteam_draw_frame(ShortRect *rect)
{
  screen_draw_vline(rect->left, rect->top, rect->bottom, 0x84);
  screen_draw_vline(rect->right, rect->top, rect->bottom, 0x84);
  screen_draw_hline(rect->top, rect->left, rect->right, 0x84);
  screen_draw_hline(rect->bottom, rect->left, rect->right, 0x84);
  awayteam_update_span_bounds(rect->left - 1, rect->top - 1, rect->right + 1, rect->bottom + 1);
}

/** @brief Draws a label in the panel font.
 *  @note DOS VA 0x318a5, 120 bytes. */
void label_draw(LabelItem *label)
{
  awayteam_save_draw_state();
  awayteam_select_font(2);
  if (label->text != 0) {
    screen_draw_text_alias(label->x + 1, label->y + 2, label->text);
  }
  awayteam_update_span_bounds(label->x + 1, label->y + 2, label->right + 1, label->bottom + 2);
  awayteam_restore_draw_state();
}

/** @brief Draws a label in the small font, highlighted.
 *  @note DOS VA 0x3191d, 135 bytes. */
void label_draw_highlighted(LabelItem *label)
{
  awayteam_save_draw_state();
  awayteam_select_font(0);
  awayteam_set_text_colors(0xad, 0);
  if (label->text != 0) {
    screen_draw_text_alias(label->x + 1, label->y + 2, label->text);
  }
  awayteam_update_span_bounds(label->x + 1, label->y + 2, label->right + 1, label->bottom + 2);
  awayteam_restore_draw_state();
}

/** @brief Fills a colour box; the selected one is drawn as a smaller black square.
 *  @note Mac TrekGame.ppc: 0x186950.
 *  @note DOS VA 0x32073, 163 bytes. */
void color_box_draw(ColorBox *box)
{
  if (box->selected) {
    cpputils_fill_rect(box->x + 6, box->y + 6, box->right - 6, box->bottom - 6, 0);
  }
  else {
    cpputils_fill_rect(box->x + 2, box->y + 2, box->right - 2, box->bottom - 2, box->color);
  }
  awayteam_update_span_bounds(box->x, box->y, box->right, box->bottom);
}

/** @brief Blanks the tactical view and the strip to its left.
 *  @note DOS VA 0x3287c, 121 bytes. */
void combat_clear_view(void)
{
  cpputils_fill_rect(0xfe, 0x1b, 0x27b, 0x165, 0);
  cpputils_fill_rect(0xf5, 0x14, 0xf8, 0xc4, 0);
  awayteam_update_span_bounds(0xf5, 0x14, 0xf8, 0xc4);
  awayteam_update_span_bounds(0xfe, 0x1b, 0x27b, 0x165);
}

/** @brief Draws a text in the panel font and marks 100 by 20 pixels as changed.
 *  @note DOS VA 0x328f5, 87 bytes. */
void awayteam_draw_panel_text(int x, int y, char *text)
{
  awayteam_save_draw_state();
  awayteam_select_font(2);
  screen_draw_text_alias(x, y, text);
  awayteam_restore_draw_state();
  awayteam_update_span_bounds(x, y, x + 100, y + 0x14);
}

/** @brief Shows a text in the lower left panel at once.
 *  @note DOS VA 0x3294c, 99 bytes. */
void awayteam_show_panel_text(char *text)
{
  if (text != 0) {
    cpputils_fill_rect(0x3e, 0x186, 0xf0, 0x1dc, 0);
    awayteam_draw_panel_text(0x3e, 400, text);
    awayteam_update_span_bounds(0x3e, 0x186, 0xf0, 0x1dc);
    sprite_2769f();
  }
}

int awayteam_36f51(...);
/** @brief Makes a crew member the current one.
 *  @note DOS VA 0x388ab, 35 bytes. */
void awayteam_select_person(int id)
{
  g_away_person = id;
  awayteam_current_person_set(0);
}

/** @brief The object id of the current crew member.
 *  @note DOS VA 0x388ce, 30 bytes. */
int awayteam_current_person(void)
{
  return g_away_person;
}

/** @brief Click on the portrait: steps to the next crew member.
 *  @note DOS VA 0x388ec, 39 bytes. */
int awayteam_next_person(void)
{
  awayteam_current_person_set(1);
  return -2;
}

/** @brief Draws the status line: the description of what the mouse is over.
 *  @note DOS VA 0x38eea, 145 bytes. */
int awayteam_draw_status_line(NewwinsWindow *window)
{
  cpputils_fill_rect(window->rect.left, window->rect.top, window->rect.right, window->rect.bottom, 0x80);
  if (g_away_status_text != 0) {
    awayteam_save_draw_state();
    awayteam_select_font(2);
    screen_draw_text(window->rect.left, window->rect.top, g_away_status_text);
    awayteam_restore_draw_state();
  }
  return -1;
}

/** @brief Marks the six inventory slots for redrawing.
 *  @note DOS VA 0x3924c, 64 bytes. */
void awayteam_redraw_inventory(void)
{
  unsigned i;

  if (g_away_item_windows[0] != 0) {
    for (i = 0; i < 6; i = i + 1) {
      g_away_item_windows[i]->flags |= WIN_REDRAW;
    }
  }
}

/** @brief Shows the tools one slot later.
 *  @note DOS VA 0x39613, 76 bytes. */
int awayteam_inventory_scroll_down(void)
{
  if (g_away_first_item + 6U < g_away_items_used) {
    sound_play(g_space_env_c, adminmnu_get_dat_102ac4());
    g_away_first_item = g_away_first_item + 1;
    awayteam_redraw_inventory();
  }
  return -2;
}

/** @brief (inferred [inf]) contains the string "Toggle Polys   ON"
 *  @note DOS VA 0x3aedb, 134 bytes. */
void awayteam_toggle_polys_on(void)

{
  
  if (g_away_polys_on != 0) {
    g_away_polys_on = 0;
    strcpy(g_away_polys_label,"Toggle Polys   OFF");
    *(size_t *)(g_away_polys_label + 0x14) = strlen(g_away_polys_label);
  }
  else {
    g_away_polys_on = 1;
    strcpy(g_away_polys_label,"Toggle Polys   ON");
    *(size_t *)(g_away_polys_label + 0x14) = strlen(g_away_polys_label);
  }
  return;
}

/** @brief (inferred [inf]) contains the string "Toggle Objs    ON"
 *  @note DOS VA 0x3af61, 134 bytes. */
void awayteam_toggle_objs_on(void)

{
  
  if (g_away_objs_on != 0) {
    g_away_objs_on = 0;
    strcpy(g_away_objs_label,"Toggle Objs    OFF");
    *(size_t *)(g_away_objs_label + 0x14) = strlen(g_away_objs_label);
  }
  else {
    g_away_objs_on = 1;
    strcpy(g_away_objs_label,"Toggle Objs    ON");
    *(size_t *)(g_away_objs_label + 0x14) = strlen(g_away_objs_label);
  }
  return;
}

/** @brief (inferred [inf]) contains the string "Toggle Bitmaps ON"
 *  @note DOS VA 0x3afe7, 134 bytes. */
void awayteam_toggle_bitmaps_on(void)

{
  
  if (g_away_bitmaps_on != 0) {
    g_away_bitmaps_on = 0;
    strcpy(g_away_bitmaps_label,"Toggle Bitmaps OFF");
    *(size_t *)(g_away_bitmaps_label + 0x14) = strlen(g_away_bitmaps_label);
  }
  else {
    g_away_bitmaps_on = 1;
    strcpy(g_away_bitmaps_label,"Toggle Bitmaps ON");
    *(size_t *)(g_away_bitmaps_label + 0x14) = strlen(g_away_bitmaps_label);
  }
  return;
}

/** @brief Hides or shows the event window and sets whether the commbadge reaches the ship.
 *  @param hidden         1 stops awayteam_world_tick (window flag 0x800) [inf], -1 leaves it
 *  @param can_call_ship  -1 leaves it
 *  @note DOS VA 0x3b38c, 72 bytes. */
void awayteam_set_combadge_state(int hidden, int can_call_ship)
{
  if (g_away_screen_window != 0) {
    if (hidden != -1) {
      if (hidden != 0) {
        g_away_screen_window->flags |= 0x800;
      }
      else {
        g_away_screen_window->flags &= ~0x800;
      }
    }
    if (can_call_ship != -1) {
      g_away_can_call_ship = can_call_ship;
    }
  }
}

void awayteam_start_arrival_track(void)

{
  undefined1 local_ac [144];
  int local_1c;
  int local_18;
  int local_14;
  
  local_1c = g_vmstate->world + -1;
  if ((local_1c < 0) || (6 < local_1c)) {
    sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
  }
  local_14 = (*(int *)(&g_away_range_hi + local_1c * 0xc) - *(int *)(&g_away_range_lo + local_1c * 0xc)) + 1;
  local_18 = (int)crt_rand() % local_14;
  runtime_b0b03(local_ac,*(undefined4 *)(&g_away_range_fmt + local_1c * 0xc), *(int *)(&g_away_range_lo + local_1c * 0xc) + local_18);
  sounds_load_ambient_track((char *)(local_ac),0,0,0x3fff);
  g_ambience_arrival_started = 1;
  return;
}

/** @brief Ends the arrival track and starts the room's own ambience.
 *  @note DOS VA 0x3bbf3, 38 bytes. */
void awayteam_start_room_ambience(void)
{
  if (g_ambience_arrival_playing) {
    g_ambience_arrival_playing = 0;
  }
  awayteam_load_room_ambience();
}

/** @brief Keeps things running during a long operation.
 *  @param what  1: the sounds, 2: the window events
 *  @note DOS VA 0x3bc19, 81 bytes. */
void awayteam_pump(unsigned what)
{
  if (what & 1) {
    sounds_service();
    if (!sounds_ambient_playing() && g_ambient_audio_enabled) {
      awayteam_start_room_ambience();
    }
  }
  if (what & 2) {
    newwins_run_window_events(&g_main_window, 0);
  }
}

/** @brief Debug overlay: writes a text on the picture.
 *  @note DOS VA 0x3c59c, 61 bytes. */
void awayteam_draw_debug_label(char *text, int x, int y)
{
  awayteam_set_text_colors(0x14, 0);
  awayteam_select_font(1);
  screen_draw_text((short)x, (short)y, text);
}

/** @brief Takes a sprite off its path. [inf]
 *  @note DOS VA 0x3cc74, 24 bytes. */
void awayteam_sprite_stop_walk(Sprite *sprite)
{
  *((byte *)sprite + 0x38) &= 0xdb;
}

/** @brief Holds a sprite on its path. [inf]
 *  @note DOS VA 0x3cc8c, 24 bytes. */
void awayteam_sprite_pause_walk(Sprite *sprite)
{
  *((byte *)sprite + 0x38) |= 4;
}

/** @brief The speed argument for a walk: always 1.
 *  @note DOS VA 0x3cca4, 29 bytes. */
int awayteam_walk_speed(void)
{
  return 1;
}

/** @brief Debug menu Combat > Toggle debug: asks for a ship and flips the debug flag of its control block.
 *  @note DOS VA 0x3105d, 187 bytes. */
void dbgmenu_combat_toggle_debug(void)
{
  char text[8];
  int ship;

  if (g_Combat_211380 == 0) {
    mono_message("ERROR: Space combat not initialized yet.");
  }
  else {
    int *flag;

    if (mono_prompt("Which ship id?", 0, text, 4) != 0) {
      ship = runtime_b55b8(text);
      if ((int)ship < 0 || ship > ((CombatShips *)g_Combat_211380)->count) {
        mono_message("ERROR: Illegal ship type");
      }
      else {
        flag = &((CombatShips *)g_Combat_211380)->ships[ship]->control->debug;
        *flag = !*flag;
      }
    }
  }
}

/** @brief Draws one of an image's three frames.
 *  @note DOS VA 0x314cc, 251 bytes. */
void awayteam_draw_animated_image(AnimatedImage *image)
{
  if (image->frames[0] != 0 && image->frames[1] != 0 && image->frames[2] != 0) {
    switch (image->frame) {
    case 0:
      screen_draw_transparent(image->x, image->y, image->frames[0]);
      break;
    case 1:
      screen_draw_transparent(image->x, image->y, image->frames[1]);
      break;
    case 2:
      screen_draw_transparent(image->x, image->y, image->frames[2]);
      break;
    default:
      image->frame = 0;
      screen_draw_transparent(image->x, image->y, image->frames[0]);
      break;
    }
    awayteam_update_span_bounds(image->x, image->y, image->right, image->bottom);
  }
}

/** @brief Draws a gauge of ten icons (GAUGE_ICONS): the image once a point, a border, and a frame around the marker.
 *  @note DOS VA 0x319a4, 730 bytes. */
void gauge_draw_icons(Gauge *gauge)
{
  unsigned i;

  if (gauge->value > 10) {
    gauge->value = 10;
  }
  if (gauge->value < 0) {
    gauge->value = 0;
  }
  for (i = 0; i < gauge->value; i++) {
    screen_draw_transparent(gauge->x + i * 10, gauge->y, gauge->image);
    screen_draw_vline(gauge->x + 1 + i * 10, gauge->y, gauge->y + 0x12, 0);
    screen_draw_vline(gauge->x + 11 + i * 10, gauge->y, gauge->y + 0x12, 0);
  }
  screen_draw_hline(gauge->y - 1, gauge->x, gauge->x + 0x67, 0);
  screen_draw_hline(gauge->y - 2, gauge->x, gauge->x + 0x67, 0);
  screen_draw_hline(gauge->y, gauge->x, gauge->x + 0x67, 0);
  screen_draw_hline(gauge->y + 0x12, gauge->x, gauge->x + 0x67, 0);
  screen_draw_hline(gauge->y + 0x11, gauge->x, gauge->x + 0x67, 0);
  if (gauge->value < 10) {
    for (i = gauge->value; i < 10; i++) {
      cpputils_fill_rect(gauge->x + i * 10, gauge->y, gauge->x + 9 + i * 10, gauge->y + 15, 0);
      cpputils_fill_rect(gauge->x + 1 + i * 10, gauge->y, gauge->x + 8 + i * 10, gauge->y + 14, 0x84);
    }
  }
  if (gauge->marker != 0) {
    screen_draw_vline(gauge->x + gauge->marker * 10, gauge->y, gauge->y + 0x11, 0xad);
    screen_draw_vline(gauge->x - 9 + gauge->marker * 10, gauge->y, gauge->y + 0x11, 0xad);
    screen_draw_hline(gauge->y, gauge->x - 9 + gauge->marker * 10, gauge->x + gauge->marker * 10, 0xad);
    screen_draw_hline(gauge->y + 0x11, gauge->x - 9 + gauge->marker * 10, gauge->x + gauge->marker * 10, 0xad);
  }
}

/** @brief Draws a gauge of ten wide boxes (GAUGE_WIDE): those past the marker are greyed, those up to the value framed.
 *  @note DOS VA 0x31c7e, 444 bytes. */
void gauge_draw_wide(Gauge *gauge)
{
  unsigned i;

  if (gauge->marker > 10) {
    gauge->marker = 10;
  }
  if (gauge->marker < 0) {
    gauge->marker = 0;
  }
  if (gauge->value > 10) {
    gauge->value = 10;
  }
  if (gauge->value < 0) {
    gauge->value = 0;
  }
  if (gauge->image != 0) {
    screen_draw_transparent(gauge->x, gauge->y, gauge->image);
  }
  for (i = gauge->marker; i < 10; i++) {
    cpputils_fill_rect(gauge->x + 2 + i * 12, gauge->y + 2, gauge->x + 10 + i * 12, gauge->y + 0x14, 0x82);
  }
  if (gauge->value != 0) {
    for (i = 0; i < gauge->value; i++) {
      screen_draw_vline(gauge->x + i * 12, gauge->y + 1, gauge->y + 0x16, 0xaf);
      screen_draw_vline(gauge->x + (i + 1) * 12, gauge->y + 1, gauge->y + 0x16, 0xaf);
      screen_draw_hline(gauge->y + 1, gauge->x + i * 12, gauge->x + (i + 1) * 12, 0xaf);
      screen_draw_hline(gauge->y + 0x16, gauge->x + i * 12, gauge->x + (i + 1) * 12, 0xaf);
    }
  }
}

/** @brief Draws a gauge of ten boxes (GAUGE_TEN) over its image: the boxes past the value are greyed, the marker's box framed.
 *  @note DOS VA 0x31e3a, 569 bytes. */
void gauge_draw_ten(Gauge *gauge)
{
  unsigned i;

  if (gauge->marker > 10) {
    gauge->marker = 10;
  }
  if (gauge->marker < 0) {
    gauge->marker = 0;
  }
  if (gauge->value > 10) {
    gauge->value = 10;
  }
  if (gauge->value < 0) {
    gauge->value = 0;
  }
  if (gauge->image != 0) {
    screen_draw_transparent(gauge->x, gauge->y, gauge->image);
  }
  for (i = gauge->value; i < 10; i++) {
    cpputils_fill_rect(gauge->x + 1 + i * 10, gauge->y + 1, gauge->x + 9 + i * 10, gauge->y + 0x11, 0x84);
    cpputils_fill_rect(gauge->x + 2 + i * 10, gauge->y + 2, gauge->x + 8 + i * 10, gauge->y + 0x10, 0x87);
    cpputils_fill_rect(gauge->x + 3 + i * 10, gauge->y + 3, gauge->x + 7 + i * 10, gauge->y + 0xf, 0x85);
  }
  if (gauge->marker != gauge->value && gauge->marker > 0) {
    i = gauge->marker - 1;
    screen_draw_vline(gauge->x + i * 10, gauge->y + 1, gauge->y + 0x11, 0xad);
    screen_draw_vline(gauge->x + (i + 1) * 10, gauge->y + 1, gauge->y + 0x11, 0xad);
    screen_draw_hline(gauge->y + 1, gauge->x + i * 10, gauge->x + (i + 1) * 10, 0xad);
    screen_draw_hline(gauge->y + 0x12, gauge->x + i * 10, gauge->x + (i + 1) * 10, 0xad);
  }
}

/** @brief Draws a per cent gauge of twenty segments (GAUGE_SEGMENTS): the value behind, the marker's segments in front.
 *  @note DOS VA 0x32116, 374 bytes. */
void gauge_draw_segments(Gauge *gauge)
{
  unsigned i;
  int count;

  cpputils_fill_rect(gauge->x, gauge->y, gauge->x + 0x79, gauge->y + 0x13, 0);
  if (gauge->value != 0) {
    count = gauge->value / 5;
    for (i = 0; i < count; i++) {
      cpputils_fill_rect(gauge->x + i * 6, gauge->y, gauge->x + 6 + i * 6, gauge->y + 0x11, 0xaf);
    }
  }
  count = gauge->marker / 5;
  for (i = 0; i < count; i++) {
    cpputils_fill_rect(gauge->x + 1 + i * 6, gauge->y + 1, gauge->x + 5 + i * 6, gauge->y + 0x10, 0xad);
  }
  if (count < 20) {
    for (i = count; i < 20; i++) {
      cpputils_fill_rect(gauge->x + 1 + i * 6, gauge->y + 1, gauge->x + 5 + i * 6, gauge->y + 0x10, 0x84);
    }
  }
}

/** @brief Draws a gauge in the style its flags ask for.  The plain one is a 120 pixel per cent bar with a pointer at the marker,
 *         and under it, with GAUGE_TARGET, a second bar for its target.
 *  @note DOS VA 0x3228c, 1520 bytes. */
void gauge_draw(Gauge *gauge)
{
  unsigned i;
  unsigned end;
  int full;
  int rest;
  float length;
  GaugeTarget *target;

  if (gauge->value > 100) {
    gauge->value = 100;
  }
  if (gauge->value < 0) {
    gauge->value = 0;
  }
  if (gauge->marker > 100) {
    gauge->marker = 100;
  }
  if (gauge->marker < 0) {
    gauge->marker = 0;
  }
  if (gauge->flags & GAUGE_SEGMENTS) {
    gauge_draw_segments(gauge);
    awayteam_update_span_bounds(gauge->x, gauge->y, gauge->x + 0x77, gauge->y + 0x13);
  }
  else if (gauge->flags & GAUGE_WIDE) {
    gauge_draw_wide(gauge);
    awayteam_update_span_bounds(gauge->x, gauge->y, gauge->x + 0x7d, gauge->y + 0x19);
  }
  else if (gauge->flags & GAUGE_TEN) {
    gauge_draw_ten(gauge);
    awayteam_update_span_bounds(gauge->x, gauge->y, gauge->x + 0x65, gauge->y + 0x13);
  }
  else {
    screen_draw_vline(gauge->x - 4, gauge->y, gauge->y + 15, 0xad);
    screen_draw_vline(gauge->x - 3, gauge->y, gauge->y + 15, 0xad);
    if (gauge->flags & GAUGE_ICONS) {
      gauge_draw_icons(gauge);
      awayteam_update_span_bounds(gauge->x, gauge->y, gauge->x + 0x6c, gauge->y + 0x13);
    }
    else {
      screen_draw_transparent(gauge->x, gauge->y, gauge->image);
      full = gauge->value / 5;
      rest = gauge->value % 5;
      if (full < 20) {
        for (i = full + 1; i < 20; i++) {
          cpputils_fill_rect(gauge->x + i * 6, gauge->y, gauge->x + 4 + i * 6, gauge->y + 15, 0x84);
        }
        if (rest >= 0) {
          for (i = rest; i < 5; i++) {
            screen_draw_vline(gauge->x + full * 6 + i, gauge->y, gauge->y + 15, 0x84);
          }
        }
      }
      if (gauge->value == 0) {
        screen_draw_vline(gauge->x - 2, gauge->y, gauge->y + 15, 0);
        screen_draw_vline(gauge->x - 1, gauge->y, gauge->y + 15, 0);
      }
      if (gauge->marker != 0) {
        length = gauge->marker / 100.0;
        length = length * 118.0;
        end = (int)length + gauge->x;
        if (end > gauge->x) {
          for (i = 0; i < 7; i++) {
            screen_draw_hline(gauge->y + i, gauge->x - 2, end, 0xad);
          }
          if (gauge->x + 4 <= end) {
            screen_draw_hline(gauge->y + 6, gauge->x - 2, end - 5, 0xa9);
          }
          if (gauge->x + 3 < end) {
            screen_draw_hline(gauge->y + 6, end - 4, end, 0xad);
          }
          if (gauge->x + 2 < end) {
            screen_draw_hline(gauge->y + 7, end - 3, end, 0xad);
          }
          if (gauge->x + 1 < end) {
            screen_draw_hline(gauge->y + 8, end - 2, end, 0xad);
          }
          if (end > gauge->x) {
            screen_draw_hline(gauge->y + 9, end - 1, end, 0xad);
          }
        }
        screen_draw_vline(end, gauge->y, gauge->y + 10, 0xae);
      }
      if (gauge->flags & GAUGE_TARGET) if (gauge->target != 0) {
        target = gauge->target;
        cpputils_fill_rect(gauge->x, gauge->y + 0x13, gauge->x + 4, gauge->y + 0x17, 0xd);
        end = target->value / 5;
        if (end < 1) {
          end = 1;
        }
        for (i = 1; i <= end; i++) {
          cpputils_fill_rect(gauge->x + i * 6, gauge->y + 0x13, gauge->x + 4 + i * 6, gauge->y + 0x17, 0x23);
        }
        for (i = end; i < 20; i++) {
          cpputils_fill_rect(gauge->x + i * 6, gauge->y + 0x13, gauge->x + 4 + i * 6, gauge->y + 0x17, 0x10);
        }
        awayteam_update_span_bounds(gauge->x, gauge->y + 0x13, gauge->x + 0x77, gauge->y + 0x1a);
      }
      awayteam_update_span_bounds(gauge->x, gauge->y, gauge->x + 0x77, gauge->y + 0x11);
    }
  }
}

/** @brief Draws the health bar beside the portrait: 5 by 50 pixels, two rows for every 4 per cent.
 *  @param x,y      top left corner
 *  @param health   per cent; rows above it are empty
 *  @param stunned  per cent below which the person is out; those rows have their own colour
 *  @note DOS VA 0x36e54, 253 bytes. */
void awayteam_draw_health_bar(int x, int y, int health, int stunned)
{
  struct Bar {
    short width, height;
    byte pixels[256];
  };
  Bar bar;
  Bar *image;
  byte *out;
  int percent;
  int row;

  image = &bar;
  image->width = 5;
  image->height = 50;
  out = image->pixels;
  for (row = 0; row < 50; row += 2) {
    percent = 100 - row * 100 / 50;
    if (percent > health) {
      memcpy(out, g_health_row_empty, 10);
      out += 10;
    }
    else if (percent > stunned) {
      memcpy(out, g_health_row_ok, 10);
      out += 10;
    }
    else {
      memcpy(out, g_health_row_stunned, 10);
      out += 10;
    }
  }
  screen_draw_image(x, y, &bar);
  awayteam_update_span_bounds(x, y, x + 4, y + 49);
}

/** @brief Makes the next crew member the current one (or keeps the current one) and draws the portrait.
 *  @param next  0: only draw; otherwise step to the next member of the team who is here and conscious
 *  @note DOS VA 0x36f51, 676 bytes. */
void awayteam_current_person_set(int next)
{
  ListNode *start;
  Object *person;
  ListNode *node;

  if (!(g_vmstate->awayTeam != 0 || g_vmstate->stunnedCrew != 0)) {
    return;
  }
  person = (Object *)object_find(g_away_person);
  if (person == 0) {
    mono_print("%s\n", "current person not set!");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\objects\\awayteam.cpp", 0x135);
    sttng_fatal_error(0, "current person not set!", config_error_exit_code());
  }
  node = (ListNode *)lists_find_node(g_vmstate->awayTeam, person);
  if (node == 0) {
    if (next == 0) {
      if (g_vmstate->awayTeam != 0) {
        next = 1;
        node = (ListNode *)g_vmstate->awayTeam;
      }
    }
    else {
      node = (ListNode *)g_vmstate->awayTeam;
    }
    if (node == 0) {
      return;
    }
  }
  if (next != 0) {
    start = node;
    do {
      node = node->next;
      if (node == 0) {
        node = (ListNode *)g_vmstate->awayTeam;
      }
      person = (Object *)node->data;
    } while (!((person->flags.packed & 0x20) && (person->phaser->field_07 > person->phaser->field_09 || node == start)));
    g_vmstate->selectedId = person->id;
    g_vmstate->selected = person;
    g_away_person = person->id;
  }
  if (g_away_person_sprite != 0) {
    delete g_away_person_sprite;
  }
  g_away_person_sprite = new ("..\\objects\\awayteam.cpp", 0x165) Sprite(newwins_icon_file(g_away_person), 0);
  sprite_set_animation(g_away_person_sprite, 1);
  sprite_place(g_away_person_sprite, 0x4b, 0x1dc, 0);
  int health = person->phaser->field_07;
  if (health < 0) {
    health = 0;
  }
  if (g_away_images == 0 || person == 0) {
    return;
  }
  awayteam_draw_health_bar(g_away_person_window->rect.left + 100, g_away_person_window->rect.top + 0x1a,
                 health * 100 / person->phaser->field_06, person->phaser->field_09 * 100 / person->phaser->field_06);
}

/** @brief Says the stock line for an action that did nothing ("I can't do that").
 *  @param result  what object_perform_action returned
 *  @param action  the action tried
 *  @note DOS VA 0x371f5, 110 bytes. */
void awayteam_say_fail_line(undefined4 result, undefined4 action)
{
  int unused;
  void *line;

  g_talk_active = 0;
  line = lib3d_stock_fail_line(action, g_away_person, result);
  if (line != 0) {
    talk_string(g_vmstate->world, g_vmstate->teamLead, g_away_person, line, -1, -1, -1);
  }
  g_talk_active = 1;
}

/** @brief The away screen's per-frame work on the crew: raises the action squares someone walked onto, moves on from a crew
 *         member who left or fell, and lets the wounded and the stunned recover one point every 0x110d clock units.
 *  @note DOS VA 0x37263, 932 bytes. */
void awayteam_update_crew(void)
{
  Object *square;
  Object *walker;
  ListNode *entry;
  ListNode *node;
  int index;
  Object *person;
  int heal_time;

  for (index = 0; (node = (ListNode *)lists_nth(g_vmstate->awayTeam, index)) != 0; ++index) {
    walker = (Object *)node->data;
    if (walker->region == -1) {
      awaycurs_3fa61((char)2, walker->x, walker->y, &walker->region, 0);
      if (walker->region != -1) {
        for (entry = (ListNode *)g_vmstate->lists[L_ACTION_SQUARES]; entry != 0; entry = entry->next) {
          square = (Object *)entry->data;
          if (walker->region == square->region && awayteam_sprite_has_path(walker->sprite)) {
            if (walker->sprite != 0) {
              awayteam_sprite_pause_walk((Sprite *)walker->sprite);
            }
            g_vmstate->selectedId = walker->id;
            g_vmstate->selected = walker;
            object_perform_action(square, 0, walker->id, -1, -1, -1);
            if (g_vmstate->flag0) {
              break;
            }
            if (walker->sprite != 0) {
              awayteam_sprite_stop_walk((Sprite *)walker->sprite);
            }
          }
        }
      }
    }
  }
  if (!(g_vmstate->selected->flags.packed & 0x20) || g_vmstate->selected->screen != g_vmstate->screen) {
    awayteam_current_person_set(1);
  }
  if (g_vmstate->selected == 0 || !(g_vmstate->selected->phaser->field_07 > g_vmstate->selected->phaser->field_09)) {
    awayteam_current_person_set(1);
  }
  heal_time = g_game_clock - 0x110d;
  entry = (ListNode *)g_vmstate->awayTeam;
  while (entry != 0) {
    person = (Object *)entry->data;
    if (person->phaser->field_07 <= person->phaser->field_09) {
      if (person->phaser->field_07 >= 0) {
        person->state = 2;
        if ((int)person->phaser->deadline_1c < heal_time) {
          person->phaser->field_07++;
          person->phaser->deadline_20 = person->phaser->deadline_1c = g_game_clock;
          if (person->phaser->field_07 > person->phaser->field_09) {
            person->phaser->field_0a = 0;
          }
        }
      }
      else {
        person->state = 3;
      }
    }
    else if (person->phaser->field_07 < person->phaser->field_06) {
      person->state = 1;
    }
    else {
      person->state = 0;
    }
    entry = entry->next;
  }
  entry = (ListNode *)g_vmstate->stunnedCrew;
  if (entry != 0) {
    while (entry != 0) {
      person = (Object *)entry->data;
      if (person->phaser != 0 && person->phaser->field_07 <= person->phaser->field_09) {
        if ((int)person->phaser->deadline_1c < heal_time && person->phaser->field_07 > 0) {
          person->phaser->field_07++;
          person->phaser->deadline_20 = person->phaser->deadline_1c = g_game_clock;
          if (person->phaser->field_07 > person->phaser->field_09 && person->screen == g_vmstate->screen) {
            entry = entry->next;
            result_move_object(person, 1);
            person->state = 1;
            continue;
          }
          diff_record_phaser(person);
        }
      }
      entry = entry->next;
    }
  }
}

/** @brief The topmost object of a list under the mouse, on this screen.
 *  @param click  the mouse position
 *  @param list   an object list of the world state
 *  @return the object, or 0
 *  @note DOS VA 0x37607, 369 bytes. */
Object *awayteam_object_at(WinInput *click, ListNode *list)
{
  Object *best;
  Object *object;
  Sprite *sprite;
  ListNode *node;
  int left;
  int top;
  int right;
  int bottom;

  best = 0;
  object = 0;
  for (node = list; node != 0; node = node->next) {
    object = (Object *)node->data;
    if (object->screen == g_vmstate->screen) {
      sprite = (Sprite *)object->sprite;
      if (!(sprite->flags & 0x200)) {
        if (object->universeX != -1 && object->universeY != -1) {
          left = object->universeX;
          top = object->universeY;
          right = object->width + left - 1;
          bottom = object->height + top - 1;
        }
        else {
          left = sprite->left;
          top = sprite->top;
          right = sprite->right;
          bottom = sprite->bottom;
        }
        if (click->x <= right && click->x >= left && click->y <= bottom && click->y >= top) {
          if (best == 0 || newwins_get_layer(sprite) < newwins_get_layer(best->sprite)) {
            if (object->id != g_away_person || g_away_selected_item != 0) {
              best = object;
            }
          }
        }
      }
    }
  }
  return best;
}

/** @brief The object under the mouse: the crew, the stunned and the screen's objects are searched; of two hits one a quarter
 *         the size of the other wins, otherwise the one in front.
 *  @note DOS VA 0x37778, 332 bytes. */
Object *awayteam_pick_object(WinInput *click)
{
  void *lists[4];
  Object *best;
  int best_area;
  int area;
  Object *object;
  int i;

  best = 0;
  lists[0] = g_vmstate->lists[L_LIST_90];
  if (g_away_verb == VERB_USE && g_away_selected_item == 0) {
    lists[1] = 0;
    lists[2] = 0;
  }
  else {
    lists[1] = g_vmstate->awayTeam;
    lists[2] = g_vmstate->stunnedCrew;
  }
  lists[3] = g_vmstate->lists[L_STUNNED];
  for (i = 0; i < 4; ++i) {
    if (lists[i] != 0) {
      object = awayteam_object_at(click, (ListNode *)lists[i]);
      if (object != 0) {
        area = object->width * object->height;
        if (best != 0) {
          if (best_area / 4 > area) {
            best = object;
            best_area = area;
          }
          else if (newwins_get_layer(object->sprite) < newwins_get_layer(best->sprite)) {
            best = object;
            best_area = area;
          }
        }
        else {
          best = object;
          best_area = area;
        }
      }
    }
  }
  return best;
}

/** @brief Puts "Use tricorder on door" into the status buffer.  An object can bring its own words: its talk field then ends in
 *         `-verb-preposition-`.
 *  @param tool    what is used
 *  @param target  what it is used on, or 0
 *  @note DOS VA 0x378c4, 326 bytes. */
void awayteam_describe_use(Object *tool, Object *target)
{
  char verb_text[52];
  char preposition_text[52];
  char *verb;
  char *end;
  char *out;
  char *preposition;
  char *start;

  verb = "Use";
  preposition = "on";
  if (tool->talk[98] == '-') {
    end = &tool->talk[97];
    while (*end != '-') {
      end--;
    }
    start = end - 1;
    while (*start != '-') {
      start--;
    }
    if (tool->talk > end || tool->talk > start) {
      mono_print("Bad verb/prep string");
    }
    end++;
    out = preposition_text;
    while (*end != '-') {
      *out++ = *end++;
    }
    *out = 0;
    start++;
    out = verb_text;
    while (*start != '-') {
      *out++ = *start++;
    }
    *out = 0;
    verb = verb_text;
    preposition = preposition_text;
  }
  if (target && *preposition) {
    runtime_b0b03(g_away_status_buffer, "%s %s %s %s", verb, tool->name, preposition, target->name);
  }
  else {
    runtime_b0b03(g_away_status_buffer, "%s %s", verb, tool->name);
  }
}

extern char * PTR_s_Look_at_001597d4;
#define DAT_0020fdac (*(int **)&DAT_0020fdac)
/** @brief Mouse over an inventory slot: describes the tool in the status line.
 *  @note DOS VA 0x37a0a, 346 bytes. */
int awayteam_inventory_hover(NewwinsWindow *window, WinHandler *handler, WinInput *input)
{
  Object *object;
  Object *held;
  int slot;

  slot = g_away_first_item + handler->arg;
  if (slot < g_away_items_used && &g_away_items[slot] != g_away_selected_item) {
    object = (Object *)object_find(g_away_items[slot].id);
    switch (g_away_verb) {
    case VERB_USE:
      if (g_away_selected_item != 0) {
        if (g_away_selected_item->id > LAST_CREW_ID) {
          held = (Object *)object_find(g_away_selected_item->id);
          awaycurs_select_cursor(g_away_verb, 1);
          awayteam_describe_use(held, object);
          g_away_status_text = g_away_status_buffer;
          g_away_status_window->flags |= WIN_REDRAW;
        }
        break;
      }
    case VERB_LOOK:
      awaycurs_select_cursor(g_away_verb, 1);
      runtime_b0b03(g_away_status_buffer, "%s %s", g_away_verb_names[g_away_verb], object->name);
      g_away_status_text = g_away_status_buffer;
      g_away_status_window->flags |= WIN_REDRAW;
      break;
    }
  }
  else {
    awaycurs_select_cursor(g_away_verb, 0);
  }
  return -1;
}
#undef DAT_0020fdac

extern char * PTR_s_Look_at_001597d4;
#define DAT_0020fdac (*(int **)&DAT_0020fdac)
/** @brief Mouse over the picture: chooses the cursor and describes the object under it in the status line.
 *  @note DOS VA 0x37b64, 613 bytes. */
int awayteam_screen_hover(NewwinsWindow *window, WinHandler *handler, void *input)
{
  Object *object;
  WinInput *mouse = (WinInput *)input;

  if (mouse->y > 399) {
    return -1;
  }
  object = awayteam_pick_object(mouse);
  if (object == 0 || object->walkType == 2 || object->walkType == 3) {
    g_away_status_buffer[0] = 0;
    g_away_status_text = 0;
    g_away_status_window->flags |= WIN_REDRAW;
    g_away_hover_id = -1;
    if (g_away_verb == VERB_WALK) {
      awaycurs_select_cursor(g_away_verb, awaycurs_3fa61((char)0, mouse->x, mouse->y, 0, 0));
    }
    else {
      awaycurs_select_cursor(g_away_verb, 0);
    }
  }
  else {
    signed char exit_cursor;

    if (g_away_hover_id != object->id) {
      g_away_hover_id = object->id;
      if (g_away_selected_item != 0) {
        Object *held = (Object *)object_find(g_away_selected_item->id);
        awayteam_describe_use(held, object);
      }
      else if (g_away_dragging && g_vmstate->teamLead != 0 && g_vmstate->teamLead != object) {
        if (strlen(object->name)) {
          awayteam_describe_use(g_vmstate->teamLead, object);
        }
      }
      else if (strlen(object->name)) {
        if (g_away_verb != VERB_USE) {
          runtime_b0b03(g_away_status_buffer, "%s %s", g_away_verb_names[g_away_verb], object->name);
        }
        else if (object->id > LAST_CREW_ID) {
          awayteam_describe_use(object, 0);
        }
      }
      g_away_status_text = g_away_status_buffer;
      g_away_status_window->flags |= WIN_REDRAW;
    }
    exit_cursor = 0;
    if (object->f_32 > 0) {
      exit_cursor |= g_away_verb == VERB_WALK && (*(long *)&object->f_32 & 1);   /* a 32-bit read [asm] 0x37d64 */
    }
    if (exit_cursor) {
      awaycurs_select_cursor(object->f_31 + 8, 0);
    }
    else {
      awaycurs_select_cursor(g_away_verb, 1);
    }
  }
  return -1;
}
#undef DAT_0020fdac

/** @brief Mouse moved over the picture while a button is down: more than 15 pixels from the press the object under it is
 *         picked up as the cursor, to be used on another.
 *  @note DOS VA 0x37dc9, 458 bytes. */
int awayteam_screen_drag(NewwinsWindow *window, WinHandler *handler, void *input)
{
  WinInput *mouse = (WinInput *)input;

  if (g_vmstate->selected == 0 || !(g_vmstate->selected->phaser->field_07 > g_vmstate->selected->phaser->field_09)) {
    return -1;
  }
  if (g_away_drag_x != -1 && !g_away_dragging) {
    if (abs(g_away_drag_x - mouse->x) > 15 || abs(g_away_drag_y - mouse->y) > 15) {
      Object *object = g_vmstate->teamLead;
      if (object != 0 && object->id > LAST_CREW_ID) {
        int id = object->id;
        char *icon_name = newwins_icon_file(id);
        if (strcmp(icon_name, "deficon.spr") != 0) {
          Sprite *icon = new ("..\\objects\\awayteam.cpp", 0x37b) Sprite(newwins_icon_file(id), 0);
          sprite_step(icon);
          awaycurs_install_cursor(icon, id);
          g_away_dragging = 1;
          delete icon;
        }
      }
    }
  }
  else if (g_away_drag_x != -1) {
    awayteam_screen_hover(window, handler, input);
  }
  return -2;
}

#define DAT_0020fdac (*(int **)&DAT_0020fdac)
/** Screen coordinates delivered by the DOS input callback. */
struct AwayActionPoint {
  char input_header[12];
  int x;
  int y;
};

/** Selection, tool IDs, and action status for one away-team click. */
struct AwayActionFrame {
  int menu_tool_id;
  int switch_target_id;
  unsigned char tool_mode;
  unsigned char reserved_mode[3];
  AwayActionPoint *hit_event;
  int hit_tool_id;
  Object *hit_object;
  undefined4 result;
  const AwayActionPoint *click;
  unsigned int action_result;
  Object *picked;
  int target_id;
};

extern short away_action_start_x; /* DOS 0x20fd9c */
extern short away_action_start_y; /* DOS 0x20fd9e */

extern unsigned char awayteam_action_mode; /* DOS 0x20fda8 */

/** @brief The left button in the picture, or a tool picked in the inventory: performs the current verb on what is there.
 *         USE waits for the release, so that one object can be dragged onto another.
 *  @param handler  0 when called for an inventory tool; input is then its Object
 *  @param input    the mouse (WinInput)
 *  @note DOS VA 0x37f93, 2325 bytes. */
int awayteam_handle_action_event(NewwinsWindow *window, WinHandler *handler, void *input)
{
  WinInput *mouse = (WinInput *)input;
  unsigned result;
  Object *picked;
  int target_id = -1;

  if (g_vmstate->selected == 0 || !(g_vmstate->selected->phaser->field_07 > g_vmstate->selected->phaser->field_09)) {
    return -1;
  }
  if (handler != 0 && handler->event == WIN_RELEASE) {
    if (g_away_verb == VERB_USE && g_away_click_lock == 0) {
      if (g_away_drag_x == -1) {
        if (mouse->y > 399) {
          return -1;
        }
        if (g_vmstate->teamLead == 0) {
          return -2;
        }
        g_away_use_started = 0;
      }
      else {
        awaycurs_install_cursor(0, -1);
      }
      if (g_away_item_windows[0]->rect.left < mouse->x && g_away_item_windows[5]->rect.right > mouse->x &&
          g_away_item_windows[0]->rect.top < mouse->y && g_away_item_windows[5]->rect.bottom > mouse->y) {
        g_vmstate->selectedId = g_away_person;
        g_vmstate->selected = (Object *)object_find(g_away_person);
        result = object_perform_action(g_vmstate->teamLead, 1, g_away_person, target_id, mouse->x, mouse->y);
        if (result != 0) {
          awayteam_say_fail_line(result, 1);
        }
      }
      else {
        Object *hit = awayteam_pick_object(mouse);
        if (hit != 0) {
          if (hit == g_vmstate->teamLead) {
            target_id = g_away_selected_item != 0 ? g_away_selected_item->id : -1;
            object_queue_op(g_vmstate->selected, 2);
            g_vmstate->selectedId = g_away_person;
            g_vmstate->selected = (Object *)object_find(g_away_person);
            result = object_perform_action(g_vmstate->teamLead, 0, g_away_person, target_id, mouse->x, mouse->y);
            if (g_away_selected_item != 0) {
              result |= 2;
            }
            else {
              result &= ~2;
            }
            awayteam_say_fail_line(result, 0);
          }
          else {
            target_id = hit->id;
            if (g_vmstate->teamLead != 0) {
              object_queue_op(g_vmstate->selected, 2);
              g_vmstate->selectedId = g_away_person;
              g_vmstate->selected = (Object *)object_find(g_away_person);
              result = object_perform_action(g_vmstate->teamLead, 0, g_away_person, target_id, mouse->x, mouse->y);
              if (g_away_selected_item != 0) {
                if (g_away_selected_item->id == TOOL_TRICORDER && !(result & 0x8000)) {
                  result |= 0x100000;
                  if (g_away_tricorder_sound == 0) {
                    g_away_tricorder_sound = sound_load_sample("tricordr.rac", 0, 0);
                  }
                  if (!sound_is_playing(g_away_tricorder_sound)) {
                    sound_play(g_away_tricorder_sound, adminmnu_get_dat_102ac4());
                  }
                }
                else {
                  result |= 2;
                }
              }
              else {
                result &= ~2;
              }
              awayteam_say_fail_line(result, 0);
            }
          }
        }
      }
      g_away_use_started = 0;
      g_away_drag_x = -1;
      g_away_drag_y = -1;
      g_away_dragging = 0;
    }
    g_away_click_lock = 0;
    return -2;
  }
  if (handler == 0) {
    picked = (Object *)input;
  }
  else {
    WinInput *press = (WinInput *)input;
    if (press->y > 399) {
      return -1;
    }
    picked = awayteam_pick_object(press);
  }
  g_away_click_lock = 1;
  if (picked != 0) {
    g_away_use_started = 0;
    g_vmstate->teamLead = picked;
    int tool_id = picked->id;
    switch (g_away_verb) {
    case VERB_WALK:
      if (!g_vmstate->startup.argument_20) {
        object_queue_op(g_vmstate->selected, 2);
        g_vmstate->selectedId = g_away_person;
        g_vmstate->selected = (Object *)object_find(g_away_person);
        if (picked->walkType == 2 && picked->width > 1) {
          result = object_perform_action(0, 4, g_away_person, -1, mouse->x, mouse->y);
        }
        else {
          result = object_perform_action(picked, 4, g_away_person, tool_id, mouse->x, mouse->y);
        }
        if (result != 0) {
          awayteam_say_fail_line(result, 4);
        }
      }
      else if (picked->walkType == 2) {
        object_queue_op(g_vmstate->selected, 2);
        g_vmstate->selectedId = g_away_person;
        g_vmstate->selected = (Object *)object_find(g_away_person);
        result = object_perform_action(picked, 0, g_away_person, tool_id, mouse->x, mouse->y);
        if (result != 0) {
          awayteam_say_fail_line(result, 0);
        }
      }
      break;
    case VERB_LOOK:
      object_queue_op(g_vmstate->selected, 2);
      if (g_vmstate->startup.argument_20 && g_vmstate->teamLead->walkType == 2) {
        g_vmstate->selectedId = g_away_person;
        g_vmstate->selected = (Object *)object_find(g_away_person);
        object_perform_action(g_vmstate->teamLead, 0, g_away_person, -1, mouse->x, mouse->y);
      }
      else {
        g_vmstate->selectedId = g_away_person;
        g_vmstate->selected = (Object *)object_find(g_away_person);
        result = object_perform_action(g_vmstate->teamLead, 2, g_away_person, -1, mouse->x, mouse->y);
        if (result != 0) {
          awayteam_say_fail_line(result, 2);
        }
      }
      break;
    case VERB_USE:
      if (g_away_selected_item == 0) {
        g_away_drag_x = mouse->x;
        g_away_drag_y = mouse->y;
        g_away_dragging = 0;
        g_away_use_started = 1;
        g_away_click_lock = 0;
      }
      else {
        object_queue_op(g_vmstate->selected, 2);
        g_vmstate->selectedId = g_away_person;
        g_vmstate->selected = (Object *)object_find(g_away_person);
        result = object_perform_action(picked, 0, g_away_person, g_away_selected_item->id, mouse->x, mouse->y);
        if (g_away_selected_item != 0) {
          if (g_away_selected_item->id == TOOL_TRICORDER && !(result & 0x8000)) {
            result |= 0x100000;
            if (g_away_tricorder_sound == 0) {
              g_away_tricorder_sound = sound_load_sample("tricordr.rac", 0, 0);
            }
            if (!sound_is_playing(g_away_tricorder_sound)) {
              sound_play(g_away_tricorder_sound, adminmnu_get_dat_102ac4());
            }
          }
          else {
            result |= 2;
          }
        }
        else {
          result &= ~2;
        }
        awayteam_say_fail_line(result, 0);
      }
      break;
    case VERB_TALK:
      tool_id = g_away_selected_item != 0 ? g_away_selected_item->id : -1;
      object_queue_op(g_vmstate->selected, 2);
      g_vmstate->selectedId = g_away_person;
      g_vmstate->selected = (Object *)object_find(g_away_person);
      result = object_perform_action(g_vmstate->teamLead, 5, g_away_person, tool_id, mouse->x, mouse->y);
      if (result != 0) {
        awayteam_say_fail_line(result, 5);
      }
      break;
    }
  }
  else {
    if (g_away_verb == VERB_WALK) {
      if (!g_vmstate->startup.argument_20) if (g_vmstate->selected->flags.packed & 0x20) {
        object_queue_op(g_vmstate->selected, 2);
        g_vmstate->selectedId = g_away_person;
        g_vmstate->selected = (Object *)object_find(g_away_person);
        result = object_perform_action(picked, 4, g_away_person, -1, mouse->x, mouse->y);
        if (result != 0) {
          awayteam_say_fail_line(result, 4);
        }
      }
    }
  }
  return -2;
}
#undef DAT_0020fdac

extern undefined4 _DAT_0020fcf0;
extern undefined4 _DAT_0020fcf4;
/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x38913, 121 bytes. */
/** @brief Enables or disables the WALK button; without it the verb falls back to LOOK.
 *  @note DOS VA 0x38913, 121 bytes. */
void awayteam_enable_walk(char enabled)
{
  if (enabled) {
    g_away_verb_buttons[VERB_WALK].image = resmgr_entry_ptr(g_away_images, 0xf);
    g_away_verb_buttons[VERB_WALK].window->flags &= ~WIN_DISABLED;
  }
  else {
    if (g_away_verb == VERB_WALK) {
      g_away_verb = VERB_LOOK;
    }
    g_away_verb_buttons[VERB_WALK].image = g_away_verb_buttons[VERB_WALK].selected_image = resmgr_entry_ptr(g_away_images, 0x15);
    g_away_verb_buttons[VERB_WALK].window->flags |= WIN_DISABLED | WIN_REDRAW;
  }
}

/** @brief Draws the phaser slider: three frames in turn.
 *  @note DOS VA 0x3898c, 116 bytes. */
int awayteam_draw_phaser_slider(NewwinsWindow *window)
{
  g_away_phaser_frame = (g_away_phaser_frame + 1) % 3;
  screen_draw_image_clipped(window->rect.left + 8, window->rect.top + 10, resmgr_entry_ptr(g_away_images, g_away_phaser_frame + 3));
  return -1;
}

/** @brief Mouse on the phaser panel: moves the slider and sets the phaser (0 off, 1 low, 2 medium, 3 high).
 *  @param input  the mouse, or 0 to put the slider back at the current row
 *  @note DOS VA 0x38a00, 340 bytes. */
int awayteam_phaser_slide(NewwinsWindow *window, WinHandler *handler, void *input)
{
  WinInput *mouse = (WinInput *)input;

  if (g_away_phaser_slider == 0) {
    return -1;
  }
  if (input != 0) {
    g_away_phaser_row = (mouse->x - 414) / 14;
  }
  if (g_away_phaser_row > 15) {
    g_away_phaser_row = 15;
  }
  g_away_phaser_slider->inner.left = g_away_phaser_row * 14 + 2;
  g_away_phaser_slider->inner.top = 2;
  g_away_phaser_slider->inner.right = (g_away_phaser_row + 1) * 14 + 3;
  g_away_phaser_slider->inner.bottom = 21;
  g_away_phaser_slider->rect = g_away_phaser_slider->inner;
  g_away_phaser_slider->flags |= 0x1c;
  if (input != 0) {
    if (g_away_phaser_row < 4) {
      g_vmstate->field_18 = 0;
    }
    else if (g_away_phaser_row < 8) {
      g_vmstate->field_18 = 1;
      g_away_status_text = "Phaser on low setting";
    }
    else if (g_away_phaser_row < 12) {
      g_vmstate->field_18 = 2;
      g_away_status_text = "Phaser on medium setting";
    }
    else {
      g_vmstate->field_18 = 3;
      g_away_status_text = "Phaser on high setting";
    }
    g_away_status_window->flags |= WIN_REDRAW;
  }
  return -1;
}

/** @brief Opens the admin (options) menu, first putting the tool in hand back.
 *  @return what the menu says the event loop should do, -2 to go on
 *  @note DOS VA 0x38b54, 164 bytes. */
int awayteam_open_admin_menu(NewwinsWindow *window, WinHandler *handler, WinInput *input)
{
  int choice;

  DESELECT_ITEM();
  choice = adminmnu_run(1);
  if (choice != 0xff) {
    if (choice & 0xff00) {
      return choice;
    }
    return -2;
  }
  if (!g_audio_enabled) {
    if (g_ambience_room_loaded) {
      g_ambience_room_loaded = 0;
    }
    if (g_ambience_arrival_playing) {
      g_ambience_arrival_playing = 0;
    }
  }
  return choice;
}

/** @brief The commbadge button: asks, then uses the commbadge.
 *  @return 0 when the ship was called, -2 when not, -1 when there is no contact on this screen
 *  @note DOS VA 0x38bf8, 358 bytes. */
int awayteam_contact_ship(void)
{
  int answer;

  if (!g_away_can_call_ship) {
    return -1;
  }
  if (g_away_combadge_sound == 0) {
    g_away_combadge_sound = sound_load_sample("combadge.rac", 0, 0);
  }
  sound_play(g_away_combadge_sound, adminmnu_get_dat_102ac4());
  {
  QuestionWindow *question = new ("..\\objects\\awayteam.cpp", 0x553)
      QuestionWindow(0x140, 200, "Do you wish to contact the ship?", g_away_contact_answers, TOOL_COMMBADGE, 0);
  answer = newwins_run_window_events(question, 1);
  delete question;
  }
  if (answer == 0) {
    Object *badge = (Object *)object_find(TOOL_COMMBADGE);
    g_vmstate->selectedId = g_away_person;
    g_vmstate->selected = (Object *)object_find(g_away_person);
    object_perform_action(badge, 0, g_away_person, -1, -1, -1);
    return 0;
  }
  return -2;
}

/** @brief Draws the four verb buttons, the current one lit.
 *  @note DOS VA 0x38d5e, 218 bytes. */
int awayteam_draw_verbs(NewwinsWindow *window, WinHandler *handler, WinInput *input)
{
  int verb;

  for (verb = 0; verb < 4; ++verb) {
    screen_draw_image(g_away_verb_buttons[verb].window->rect.left, g_away_verb_buttons[verb].window->rect.top,
                   g_away_verb == verb ? g_away_verb_buttons[verb].selected_image : g_away_verb_buttons[verb].image);

    awayteam_update_span_bounds(g_away_verb_buttons[verb].window->rect.left, g_away_verb_buttons[verb].window->rect.top,
                                g_away_verb_buttons[verb].window->rect.right, g_away_verb_buttons[verb].window->rect.bottom);
  }
  return -1;
}

/** @brief Click on a verb button: handler->arg is the verb.  On a screen without walking WALK means USE.
 *  @note DOS VA 0x38e38, 178 bytes. */
int awayteam_verb_click(NewwinsWindow *window, WinHandler *handler, WinInput *input)
{
  if (input != 0) {
    g_away_verb = (AwayVerb)handler->arg;
  }
  if (g_away_verb == VERB_WALK && g_vmstate->startup.argument_20) {
    g_away_verb = VERB_USE;
  }
  awayteam_draw_verbs(0, 0, 0);
  if (g_away_verb != VERB_USE) {
    DESELECT_ITEM();
  }
  while (awaycurs_cursor_stack(0) > 0) {
  }
  awaycurs_select_cursor(g_away_verb, 0);
  return -2;
}

/** @brief Mouse enters (handler->arg 0) or leaves (1) the phaser panel: switches the cursor.
 *  @note DOS VA 0x38f7b, 66 bytes. */
int awayteam_phaser_hover(NewwinsWindow *window, WinHandler *handler, void *input)
{
  void *unused = input;

  if (handler->arg == 0) {
    awaycurs_cursor_stack(1);
  }
  else {
    awaycurs_cursor_stack(0);
  }
  return -1;
}

/** @brief Keys and the right mouse button.  L, W, T and U choose the verb, the right button steps through them, Space goes to
 *         the next crew member, Esc opens the menu, Backspace repeats the last voices.
 *  @note DOS VA 0x38fbd, 654 bytes. */
int awayteam_key(NewwinsWindow *window, WinHandler *handler, void *input)
{
  unsigned key;
  int result = -2;

  if (g_away_screen_window->flags & 0x800) {
    return result;
  }
  if (handler->event == WIN_KEY) {
    WinInput *press = (WinInput *)input;
    key = press->key;
    if ((g_ctype_table[(unsigned char)(key + 1)] & 0xe0)) {
      key = toupper(key);
    }
  }
  else if (handler->event == WIN_RIGHT_PRESS) {
    switch (g_away_verb) {
    case VERB_LOOK:
      key = 'U';
      break;
    case VERB_USE:
      if (!g_vmstate->startup.argument_20) {
        key = 'W';
      }
      else {
        key = 'T';
      }
      break;
    case VERB_WALK:
      key = 'T';
      break;
    case VERB_TALK:
      key = 'L';
      break;
    }
  }
  switch (key) {
  case 'L':
    g_away_verb = VERB_LOOK;
    break;
  case 'T':
    g_away_verb = VERB_TALK;
    break;
  case 'W':
    if (!g_vmstate->startup.argument_20) {
      g_away_verb = VERB_WALK;
    }
    break;
  case 'U':
    g_away_verb = VERB_USE;
    DESELECT_ITEM();
    break;
  case ' ':
    awayteam_current_person_set(1);
    return result;
  case 0x1b:
    result = awayteam_open_admin_menu(0, 0, 0);
    return result;
  case 8:
    converse_replay_last_voices();
    return result;
  default:
    break;
  }
  awayteam_draw_verbs(0, 0, 0);
  if (g_away_verb != VERB_USE) {
    DESELECT_ITEM();
  }
  while (awaycurs_cursor_stack(0) != 0) {
  }
  awaycurs_select_cursor(g_away_verb, 0);
  WinInput nowhere;
  nowhere.x = 0;
  nowhere.y = 0;
  awayteam_screen_hover(window, handler, &nowhere);
  return result;
}

#define DAT_0020fdac (*(int **)&DAT_0020fdac)
/** @brief Click on an inventory slot (handler->arg): event 3 takes the tool in hand or puts it back (LOOK describes it, and
 *         opens the tricorder); event 4, a release, uses it on the current crew member.
 *  @note DOS VA 0x3928c, 834 bytes. */
int awayteam_inventory_click(NewwinsWindow *window, WinHandler *handler, void *input)
{
  WinInput *mouse = (WinInput *)input;

  g_away_drag_x = -1;
  g_away_drag_y = -1;
  g_away_use_started = 0;
  g_away_dragging = 0;
  if (g_vmstate->selected == 0 || !(g_vmstate->selected->phaser->field_07 > g_vmstate->selected->phaser->field_09)) {
    return -1;
  }
  switch (handler->event) {
  case 3:
    if (handler->arg < g_away_items_used) {
      Sprite *icon = g_away_items[g_away_first_item + handler->arg].sprite;
      if (sttng_142c8(icon) & 1) {
        if (g_away_selected_item == 0 && g_away_verb == VERB_LOOK && g_away_items[g_away_first_item + handler->arg].id == TOOL_TRICORDER) {
          tricord_4158d(g_vmstate->world, 0x8000);
        }
        else if ((g_away_selected_item != 0 && g_away_verb == VERB_USE) || g_away_verb == VERB_LOOK) {
          awayteam_handle_action_event(0, 0, object_find(g_away_items[g_away_first_item + handler->arg].id));
        }
        else {
          for (int i = g_away_first_item; i < g_away_items_used && g_away_first_item + 5 > i; ++i) {
            if (!(sttng_142c8(g_away_items[i].sprite) & 1)) {
              newwins_sprite_show(g_away_items[i].sprite);
            }
          }
          sprite_hide(icon);
          newwins_run_window_events(&g_main_window, 7);
          g_away_selected_item = &g_away_items[g_away_first_item + handler->arg];
          awaycurs_install_cursor(g_away_selected_item->sprite, g_away_selected_item->id);
          g_away_verb = VERB_USE;
          awayteam_draw_verbs(0, 0, 0);
          g_vmstate->teamLead = (Object *)object_find(g_away_selected_item->id);
        }
      }
      else {
        newwins_sprite_show(icon);
        awaycurs_install_cursor(0, -1);
        g_away_selected_item = 0;
      }
      g_away_item_windows[handler->arg]->flags |= WIN_REDRAW;
    }
    break;
  case 4:
    if (handler->arg < g_away_items_used) {
      Sprite *icon = g_away_items[g_away_first_item + handler->arg].sprite;
      if (!(sttng_142c8(icon) & 1)) {
        Object *target = (Object *)object_find(g_away_items[g_away_first_item + handler->arg].id);
        g_vmstate->selectedId = g_away_person;
        g_vmstate->selected = (Object *)object_find(g_away_person);
        object_perform_action(target, 0, g_away_person, -1, mouse->x, mouse->y);
      }
    }
    break;
  }
  return -2;
}
#undef DAT_0020fdac

/** @brief Shows the tools one slot earlier.
 *  @note DOS VA 0x395ce, 69 bytes. */
int awayteam_inventory_scroll_up(void)
{
  if (g_away_first_item > 0) {
    sound_play(g_space_env_c, adminmnu_get_dat_102ac4());
    g_away_first_item--;
    awayteam_redraw_inventory();
  }
  return -2;
}

/** @brief Draws one inventory slot (handler->arg) with its tool and enables the scroll buttons.
 *  @note DOS VA 0x3965f, 528 bytes. */
int awayteam_draw_inventory_slot(NewwinsWindow *window, WinHandler *handler)
{
  int i;
  Sprite *icon;

  for (i = 0; i < g_away_items_used; ++i) {
    icon = g_away_items[i].sprite;
    if (i < g_away_first_item || g_away_first_item + 6 <= i) {
      sprite_hide(icon);
    }
    else if (i - g_away_first_item == handler->arg) {
      screen_draw_image(window->rect.left, window->rect.top, resmgr_entry_ptr(g_away_images, 0xc));
      if (icon != 0) {
        sprite_place(icon, (window->rect.right - window->rect.left) / 2 + window->rect.left, window->rect.bottom + 1, 0);
        if (&g_away_items[i] != g_away_selected_item) {
          newwins_sprite_show(icon);
        }
        adminmnu_set_layer(icon, newwins_get_layer(window) - 1);
      }
    }
  }
  if (g_away_first_item == 0) {
    if (!(g_away_scroll_up->flags & WIN_DISABLED)) {
      awaycurs_cursor_stack(0);
    }
    g_away_scroll_up->flags |= WIN_DISABLED | WIN_REDRAW;
  }
  else {
    g_away_scroll_up->flags &= ~WIN_DISABLED;
    g_away_scroll_up->flags |= WIN_REDRAW;
  }
  if (g_away_first_item + 7 <= g_away_items_used) {
    g_away_scroll_down->flags &= ~WIN_DISABLED;
    g_away_scroll_down->flags |= WIN_REDRAW;
  }
  else {
    if (!(g_away_scroll_down->flags & WIN_DISABLED)) {
      awaycurs_cursor_stack(0);
    }
    g_away_scroll_down->flags |= WIN_DISABLED | WIN_REDRAW;
  }
  if (i == g_away_items_used || g_away_first_item + 5 == i) {
    screen_draw_image(window->rect.left, window->rect.top, resmgr_entry_ptr(g_away_images, 0xc));
  }
  return -1;
}

/** @brief Adds a tool to the inventory row; the phaser also gets its setting slider.
 *  @param id  object id
 *  @note DOS VA 0x3986f, 834 bytes. */
void awayteam_inventory_add(int id)
{
  AwayItem *items;
  WinHandler handler;
  Sprite *icon;

  if (g_away_items_used >= g_away_items_size) {
    items = (AwayItem *)util_alloc_zeroed_b((g_away_items_used + 10) * sizeof(AwayItem), "..\\objects\\awayteam.cpp", 0x6b9);
    if (g_away_items_used != 0) {
      memcpy(items, g_away_items, g_away_items_used * sizeof(AwayItem));
    }
    g_away_items_size += 10;
    if (g_away_selected_item != 0) {
      g_away_selected_item = items + (g_away_selected_item - g_away_items);
    }
    if (g_away_items != 0) {
      util_free(g_away_items);
    }
  }
  else {
    items = g_away_items;
  }
  if (id == TOOL_PHASER) {
    if (!(g_away_phaser_panel == 0 || g_away_phaser_slider != 0)) {
      delete g_away_phaser_panel;
      g_away_phaser_panel = new ("..\\objects\\awayteam.cpp", 0x6cc) NewwinsWindow(g_away_hud_window, 0x19a, 0x191, 0x27f, 0x1a4, 0);
      handler.event = WIN_ENTER;
      handler.arg = 0;
      handler.callback = (void *)awayteam_phaser_hover;
      newwins_add_item(g_away_phaser_panel, &handler);
      handler.event = WIN_LEAVE;
      handler.arg = 1;
      handler.callback = (void *)awayteam_phaser_hover;
      newwins_add_item(g_away_phaser_panel, &handler);
      handler.event = WIN_PRESS;
      handler.arg = 0;
      handler.callback = (void *)awayteam_phaser_slide;
      newwins_add_item(g_away_phaser_panel, &handler);
      handler.event = WIN_DRAG;
      handler.arg = 0;
      handler.callback = (void *)awayteam_phaser_slide;
      newwins_add_item(g_away_phaser_panel, &handler);
      g_away_phaser_slider = new ("..\\objects\\awayteam.cpp", 0x6d5) NewwinsWindow(g_away_phaser_panel, 2, 2, 0x12, 0x15, 1);
      g_away_phaser_slider->flags |= 0x10;
      handler.event = WIN_DRAW;
      handler.arg = 0;
      handler.callback = (void *)awayteam_draw_phaser_slider;
      newwins_add_item(g_away_phaser_slider, &handler);
    }
  }
  items[g_away_items_used].id = id;
  items[g_away_items_used].unknown_04 = 0;
  icon = new ("..\\objects\\awayteam.cpp", 0x6dd) Sprite(newwins_icon_file(id), 0);
  items[g_away_items_used].sprite = icon;
  sprite_hide(icon);
  g_away_items_used++;
  g_away_first_item = g_away_items_used - 6;
  if (g_away_first_item < 0) {
    g_away_first_item = 0;
  }
  g_away_items = items;
  awayteam_redraw_inventory();
}

/** @brief Gives the cursor back when the object that held it goes.
 *  @note DOS VA 0x39bb1, 56 bytes. */
void awayteam_unlock_cursor(int id)
{
  if (g_away_locked_cursor == id) {
    g_away_locked_cursor = -1;
    awaycurs_select_cursor(g_away_verb, 0);
  }
}

#define DAT_0020fd74 (*(int **)&DAT_0020fd74)
#ifndef HAVE_NEW_newwins_1ae45_38
#define HAVE_NEW_newwins_1ae45_38 1
struct NEW_newwins_1ae45_38 { char pad[56]; NEW_newwins_1ae45_38(...); };
#endif
/** @brief Takes a tool out of the inventory row (the last one fills its place); without the phaser its slider goes too.
 *  @param id  object id
 *  @note DOS VA 0x39be9, 545 bytes. */
void awayteam_inventory_remove(int id)
{
  int i;

  for (i = 0; i < g_away_items_used; ++i) {
    if (g_away_items[i].id == id) {
      delete g_away_items[i].sprite;
      g_away_items[i] = g_away_items[g_away_items_used - 1];
      g_away_items_used--;
      if (&g_away_items[i] == g_away_selected_item) {
        g_away_selected_item = 0;
      }
      else if (&g_away_items[g_away_items_used] == g_away_selected_item) {
        g_away_selected_item = &g_away_items[i];
      }
      if (id == TOOL_PHASER) {
        delete g_away_phaser_panel;
        g_away_phaser_panel = new ("..\\objects\\awayteam.cpp", 0x70f) NewwinsWindow(g_away_hud_window, 0x19a, 0x191, 0x27f, 0x1a4, 0);
        g_away_phaser_slider = 0;
        newwins_run_window_events(g_away_phaser_panel, 3);
        screen_draw_image(g_away_phaser_panel->inner.left + 1, g_away_phaser_panel->inner.top, resmgr_entry_ptr(g_away_images, 0x16));
      }
      break;
    }
  }
  if (g_away_first_item + 6 > g_away_items_used) {
    g_away_first_item = g_away_items_used - 6;
    if (g_away_first_item < 0) {
      g_away_first_item = 0;
    }
  }
  awayteam_redraw_inventory();
  awayteam_unlock_cursor(id);
}
#undef DAT_0020fd74

#define DAT_0020fd30 (*(int **)&DAT_0020fd30)
#define DAT_0020fd74 (*(int **)&DAT_0020fd74)
/** The away-team panel builder's window allocations, event record, and construction results. */
struct AwayPanelBuild {
  int *status_line;
  int *inventory_scroll;
  int *inventory_scroll_candidate;
  int *inventory_scroll_storage;
  int *lower_right_panel;
  int *right_control;
  int *left_control;
  int *lower_left_hotspot;
  WinHandler handler;
  int reserved_after_handler;
  unsigned index;
  int *background_candidate;
  int *current_window;
  int *left_button_candidate;
  int *left_button_storage;
  int *small_panel_candidate;
  int *background_storage;
  int *first_cursor_button_candidate;
  int *first_cursor_button_storage;
  int *third_cursor_button_candidate;
  int *third_cursor_button_storage;
  int *fourth_cursor_button_candidate;
  int *fourth_cursor_button_storage;
  int *small_panel_storage;
  int *second_cursor_button_storage;
  int *object_panel_candidate;
  int *object_panel_storage;
  int *first_crew_candidate;
  int *first_crew_storage;
  int *second_crew_candidate;
  int *second_crew_storage;
  int *third_crew_candidate;
  int *third_crew_storage;
  int *fourth_crew_candidate;
  int *fourth_crew_storage;
  int *fifth_crew_candidate;
  int *fifth_crew_storage;
  int *sixth_crew_candidate;
  int *sixth_crew_storage;
  int *lower_left_hotspot_candidate;
  int *lower_left_hotspot_storage;
  int *left_control_candidate;
  int *left_control_storage;
  int *right_control_candidate;
  int *right_control_storage;
  int *lower_right_panel_candidate;
  int *lower_right_panel_storage;
  int *status_line_candidate;
  int *status_line_storage;
  int *second_cursor_button_candidate;
  int *background;
  int *left_button;
  int *small_panel;
  int *first_cursor_button;
  int *third_cursor_button;
  int *fourth_cursor_button;
  int *second_cursor_button;
  int *object_panel;
  int *first_crew;
  int *second_crew;
  int *third_crew;
  int *fourth_crew;
  int *fifth_crew;
  int *sixth_crew;
};

/** The screen rectangle kept by each away-team window. */
struct AwayWindowBounds {
  short left;
  short top;
  short right;
  short bottom;
};

/** @brief Builds the away screen's HUD: the portrait, the admin button, the verbs, the commbadge, six inventory slots with their scroll
 *         buttons, the phaser slider and the status line, with their event handlers.
 *  @param screen  the full-screen window they belong to
 *  @note DOS VA 0x39e0a, 4305 bytes. */
void awayteam_create_hud_windows(NewwinsWindow *screen)
{
  int unused;
  NewwinsWindow *window;
  WinHandler handler;
  int i;

  handler.event = WIN_MOVE;
  handler.arg = 0;
  handler.callback = (void *)awayteam_screen_hover;
  newwins_add_item(screen, &handler);
  handler.event = WIN_RELEASE;
  handler.arg = 0;
  handler.callback = (void *)awayteam_handle_action_event;
  newwins_add_item(screen, &handler);
  handler.event = WIN_PRESS;
  handler.arg = 0;
  handler.callback = (void *)awayteam_handle_action_event;
  newwins_add_item(screen, &handler);
  handler.event = WIN_RIGHT_PRESS;
  handler.arg = 0xff;
  handler.callback = (void *)awayteam_key;
  newwins_add_item(screen, &handler);
  handler.event = WIN_KEY;
  handler.arg = 0;
  handler.callback = (void *)awayteam_key;
  newwins_add_item(screen, &handler);
  handler.event = WIN_DRAG;
  handler.arg = 0;
  handler.callback = (void *)awayteam_screen_drag;
  newwins_add_item(screen, &handler);
  g_away_person_window = new ("..\\objects\\awayteam.cpp", 0x734) NewwinsWindow(screen, 0, 400, 639, 479, 0);
  screen_draw_image(g_away_person_window->inner.left, g_away_person_window->inner.top, resmgr_entry_ptr(g_away_images, 0));
  window = (NewwinsWindow *)new ("..\\objects\\awayteam.cpp", 0x738) NewwinsButton(screen, 0, 0x1a5, 0x2d, 0x1df,
      (long)resmgr_entry_ptr(g_away_images, 1), (long)resmgr_entry_ptr(g_away_images, 2), (long)resmgr_entry_ptr(g_away_images, 1), (void *)awayteam_open_admin_menu);
  g_away_small_window = new ("..\\objects\\awayteam.cpp", 0x73f) NewwinsWindow(screen, 0x32, 0x1aa, 0x62, 0x1dd, 0);
  g_away_small_window->rect = g_away_small_window->inner;
  handler.event = WIN_PRESS;
  handler.arg = 0;
  handler.callback = (void *)awayteam_next_person;
  newwins_add_item(g_away_small_window, &handler);
  g_away_verb_buttons[VERB_LOOK].window = new ("..\\objects\\awayteam.cpp", 0x745) NewwinsWindow(screen, 0x6c, 0x1a8, 0x93, 0x1c2, 0);
  g_away_verb_buttons[VERB_LOOK].image = resmgr_entry_ptr(g_away_images, 0xd);
  g_away_verb_buttons[VERB_LOOK].selected_image = resmgr_entry_ptr(g_away_images, 0xe);
  handler.event = WIN_PRESS;
  handler.arg = VERB_LOOK;
  handler.callback = (void *)awayteam_verb_click;
  newwins_add_item(g_away_verb_buttons[VERB_LOOK].window, &handler);
  handler.event = WIN_DRAW;
  handler.arg = VERB_LOOK;
  handler.callback = (void *)awayteam_draw_verbs;
  newwins_add_item(g_away_verb_buttons[VERB_LOOK].window, &handler);
  g_away_verb_buttons[VERB_TALK].window = new ("..\\objects\\awayteam.cpp", 0x74c) NewwinsWindow(screen, 0x6c, 0x1c3, 0x93, 0x1dc, 0);
  g_away_verb_buttons[VERB_TALK].image = resmgr_entry_ptr(g_away_images, 0x11);
  g_away_verb_buttons[VERB_TALK].selected_image = resmgr_entry_ptr(g_away_images, 0x12);
  handler.event = WIN_PRESS;
  handler.arg = VERB_TALK;
  handler.callback = (void *)awayteam_verb_click;
  newwins_add_item(g_away_verb_buttons[VERB_TALK].window, &handler);
  handler.event = WIN_DRAW;
  handler.arg = VERB_TALK;
  handler.callback = (void *)awayteam_draw_verbs;
  newwins_add_item(g_away_verb_buttons[VERB_TALK].window, &handler);
  g_away_verb_buttons[VERB_USE].window = new ("..\\objects\\awayteam.cpp", 0x753) NewwinsWindow(screen, 0x94, 0x1a8, 0xbc, 0x1c2, 0);
  g_away_verb_buttons[VERB_USE].image = resmgr_entry_ptr(g_away_images, 0x13);
  g_away_verb_buttons[VERB_USE].selected_image = resmgr_entry_ptr(g_away_images, 0x14);
  handler.event = WIN_PRESS;
  handler.arg = VERB_USE;
  handler.callback = (void *)awayteam_verb_click;
  newwins_add_item(g_away_verb_buttons[VERB_USE].window, &handler);
  handler.event = WIN_DRAW;
  handler.arg = VERB_USE;
  handler.callback = (void *)awayteam_draw_verbs;
  newwins_add_item(g_away_verb_buttons[VERB_USE].window, &handler);
  g_away_verb_buttons[VERB_WALK].window = new ("..\\objects\\awayteam.cpp", 0x75a) NewwinsWindow(screen, 0x94, 0x1c3, 0xbc, 0x1dc, 0);
  g_away_verb_buttons[VERB_WALK].image = resmgr_entry_ptr(g_away_images, 0xf);
  g_away_verb_buttons[VERB_WALK].selected_image = resmgr_entry_ptr(g_away_images, 0x10);
  handler.event = WIN_PRESS;
  handler.arg = VERB_WALK;
  handler.callback = (void *)awayteam_verb_click;
  newwins_add_item(g_away_verb_buttons[VERB_WALK].window, &handler);
  handler.event = WIN_DRAW;
  handler.arg = VERB_WALK;
  handler.callback = (void *)awayteam_draw_verbs;
  newwins_add_item(g_away_verb_buttons[VERB_WALK].window, &handler);
  window = new ("..\\objects\\awayteam.cpp", 0x762) NewwinsWindow(screen, 0xbf, 0x1ab, 0xe7, 0x1da, 0);
  handler.event = WIN_PRESS;
  handler.arg = 0;
  handler.callback = (void *)awayteam_contact_ship;
  newwins_add_item(window, &handler);
  i = 0;
  g_away_item_windows[i++] = new ("..\\objects\\awayteam.cpp", 0x767) NewwinsWindow(screen, 0xf2, 0x1ab, 0x125, 0x1da, 0);
  g_away_item_windows[i++] = new ("..\\objects\\awayteam.cpp", 0x768) NewwinsWindow(screen, 0x128, 0x1ab, 0x15b, 0x1da, 0);
  g_away_item_windows[i++] = new ("..\\objects\\awayteam.cpp", 0x769) NewwinsWindow(screen, 0x15e, 0x1ab, 0x191, 0x1da, 0);
  g_away_item_windows[i++] = new ("..\\objects\\awayteam.cpp", 0x76a) NewwinsWindow(screen, 0x1da, 0x1ab, 0x20d, 0x1da, 0);
  g_away_item_windows[i++] = new ("..\\objects\\awayteam.cpp", 0x76b) NewwinsWindow(screen, 0x210, 0x1ab, 0x243, 0x1da, 0);
  g_away_item_windows[i++] = new ("..\\objects\\awayteam.cpp", 0x76c) NewwinsWindow(screen, 0x246, 0x1ab, 0x279, 0x1da, 0);
  for (i = 0; i < sizeof(g_away_item_windows) / sizeof(g_away_item_windows[0]); ++i) {
    handler.event = WIN_PRESS;
    handler.arg = i;
    handler.callback = (void *)awayteam_inventory_click;
    newwins_add_item(g_away_item_windows[i], &handler);
    handler.event = WIN_RELEASE;
    handler.arg = i;
    handler.callback = (void *)awayteam_inventory_click;
    newwins_add_item(g_away_item_windows[i], &handler);
    handler.event = WIN_DRAW;
    handler.arg = i;
    handler.callback = (void *)awayteam_draw_inventory_slot;
    newwins_add_item(g_away_item_windows[i], &handler);
    handler.event = WIN_ENTER;
    handler.arg = i;
    handler.callback = (void *)awayteam_inventory_hover;
    newwins_add_item(g_away_item_windows[i], &handler);
    handler.event = WIN_LEAVE;
    handler.arg = 0;
    handler.callback = 0;
    newwins_add_item(g_away_item_windows[i], &handler);
  }
  window = new ("..\\objects\\awayteam.cpp", 0x776) NewwinsWindow(screen, g_away_person_window->inner.left, g_away_person_window->inner.top,
      g_away_item_windows[0]->inner.left - 1, g_screen_height - 1, 0);
  handler.event = WIN_ENTER;
  handler.arg = 0;
  handler.callback = (void *)awayteam_phaser_hover;
  newwins_add_item(window, &handler);
  handler.event = WIN_LEAVE;
  handler.arg = 1;
  handler.callback = (void *)awayteam_phaser_hover;
  newwins_add_item(window, &handler);
  g_away_scroll_up = (NewwinsWindow *)new ("..\\objects\\awayteam.cpp", 0x77d) NewwinsButton(screen, 0x19d, 0x1ab, 0x1b5, 0x1db,
      (long)resmgr_entry_ptr(g_away_images, 9), (long)resmgr_entry_ptr(g_away_images, 10), (long)resmgr_entry_ptr(g_away_images, 11), (void *)awayteam_inventory_scroll_up);
  g_away_scroll_down = (NewwinsWindow *)new ("..\\objects\\awayteam.cpp", 0x782) NewwinsButton(screen, 0x1b6, 0x1ab, 0x1ce, 0x1db,
      (long)resmgr_entry_ptr(g_away_images, 6), (long)resmgr_entry_ptr(g_away_images, 7), (long)resmgr_entry_ptr(g_away_images, 8), (void *)awayteam_inventory_scroll_down);
  g_away_phaser_slider = 0;
  g_away_phaser_panel = new ("..\\objects\\awayteam.cpp", 0x789) NewwinsWindow(screen, 0x19a, 0x191, 0x27f, 0x1a4, 0);
  for (i = 0; i < g_away_items_used; ++i) {
    if (g_away_items[i].id == TOOL_PHASER) {
      handler.event = WIN_ENTER;
      handler.arg = 0;
      handler.callback = (void *)awayteam_phaser_hover;
      newwins_add_item(g_away_phaser_panel, &handler);
      handler.event = WIN_LEAVE;
      handler.arg = 1;
      handler.callback = (void *)awayteam_phaser_hover;
      newwins_add_item(g_away_phaser_panel, &handler);
      handler.event = WIN_PRESS;
      handler.arg = 0;
      handler.callback = (void *)awayteam_phaser_slide;
      newwins_add_item(g_away_phaser_panel, &handler);
      handler.event = WIN_DRAG;
      handler.arg = 0;
      handler.callback = (void *)awayteam_phaser_slide;
      newwins_add_item(g_away_phaser_panel, &handler);
      g_away_phaser_slider = new ("..\\objects\\awayteam.cpp", 0x794) NewwinsWindow(g_away_phaser_panel, 2, 2, 0x12, 0x15, 1);
      g_away_phaser_slider->flags |= 0x10;
      handler.event = WIN_DRAW;
      handler.arg = 0;
      handler.callback = (void *)awayteam_draw_phaser_slider;
      newwins_add_item(g_away_phaser_slider, &handler);
      break;
    }
  }
  if (g_away_phaser_slider == 0) {
    screen_draw_image(g_away_phaser_panel->inner.left + 1, g_away_phaser_panel->inner.top, resmgr_entry_ptr(g_away_images, 0x16));
  }
  g_away_status_window = new ("..\\objects\\awayteam.cpp", 0x79e) NewwinsWindow(screen, 0, 0x192, 0x199, 0x1a2, 0);
  handler.event = WIN_DRAW;
  handler.arg = (long)&g_away_status_text;
  handler.callback = (void *)awayteam_draw_status_line;
  newwins_add_item(g_away_status_window, &handler);
}
#undef DAT_0020fd30
#undef DAT_0020fd74

/** @brief The hidden window's poll event, run every turn of the event loop: crew, script queue, object timers and idle chatter.
 *  @return a code that ends the loop when the team has left for the ship (world 0 or 0x5f), else -1
 *  @note DOS VA 0x3b06d, 210 bytes. */
int awayteam_world_tick(NewwinsWindow *window, WinHandler *handler, void *input)
{
  WinInput *event = (WinInput *)input;

  awayteam_ambience_tick();
  awayteam_update_crew();
  if (g_away_in_world_tick == 0) {
    g_away_in_world_tick = 1;
    if (event->key != 1) {
      if (object_queue_nonempty()) {
        object_queue_op(0, 1);
      }
      if (!g_vmstate->flag0) {
        object_timer_tick();
      }
      if (!g_vmstate->flag0) {
        if (g_vmstate->field_e4 == 0) {
          awaycurs_idle_chatter();
        }
      }
    }
    g_away_in_world_tick = 0;
  }
  if (g_vmstate->world == 0 || g_vmstate->world == 0x5f) {
    if (g_vmstate->screen == 0xfe) {
      return g_vmstate->f_28 << 8 | 0xfe;
    }
    return 0;
  }
  return -1;
}

/** @brief Draws the away screen: the HUD, the current crew member and the cursor's description; adds the Debug menu the first time.
 *  @note DOS VA 0x3b13f, 589 bytes. */
void away_ui_build(void)
{
  WinInput mouse;

  if (g_away_person_window != 0) {
    screen_draw_image(g_away_person_window->rect.left, g_away_person_window->rect.top, resmgr_entry_ptr(g_away_images, 0));
    if (g_away_phaser_slider != 0) {
      g_away_phaser_slider->flags |= 0x14;
    }
    else {
      screen_draw_image(g_away_phaser_panel->rect.left + 1, g_away_phaser_panel->rect.top, resmgr_entry_ptr(g_away_images, 0x16));
    }
    awayteam_update_span_bounds(0, 0, g_screen_width - 1, g_screen_height - 1);
    awayteam_redraw_inventory();
    awayteam_draw_verbs(0, 0, 0);
    if (g_vmstate->selectedId != -1) {
      awayteam_current_person_set(0);
    }
    g_away_person_window->flags |= WIN_REDRAW;
    g_vmstate->teamLead = 0;
    if (g_away_verb == VERB_WALK && g_vmstate->startup.argument_20) {
      g_away_verb = VERB_USE;
      awayteam_verb_click(0, 0, 0);
    }
    awayteam_set_combadge_state(g_vmstate->startup.argument_22, g_vmstate->startup.argument_21);
    mouse_poll(&mouse);
    awayteam_screen_hover(g_away_person_window, 0, &mouse);
  }
  if (g_away_flag_d0 == 0 && g_WinSCREEN_20fc58 != 0) {
    g_away_flag_d0 = (undefined4)(mono_menu_add("Debug", 0, (MENU *)0x0));
    g_away_polys_label = (undefined4)(mono_menu_add("Toggle Polys   OFF", awayteam_toggle_polys_on, g_away_flag_d0));
    g_away_objs_label = (undefined4)(mono_menu_add("Toggle Objs    OFF", awayteam_toggle_objs_on, g_away_flag_d0));
    g_away_bitmaps_label = (undefined4)(mono_menu_add("Toggle Bitmaps OFF", awayteam_toggle_bitmaps_on, g_away_flag_d0));
    mono_menubar_draw();
  }
  newwins_run_window_events(&g_main_window, 3);
  awayteam_update_span_bounds(0, 0, g_screen_width - 1, g_screen_height - 1);
  if (g_away_polys_on != 0) {
    awayteam_draw_regions();
  }
  if (g_away_objs_on != 0) {
    awayteam_draw_object_boxes();
  }
  if (g_away_bitmaps_on != 0) {
    awayteam_draw_object_origins();
  }
  while (awaycurs_cursor_stack(0) > 0) {
  }
}

/** Select the ambient track and loop point for the current away mission room. */
void awayteam_load_room_ambience(void)
{
  unsigned int room = g_vmstate->screen;
  g_ambience_room_loaded = 1;
  switch (g_vmstate->world) {
  case 2:
    switch (room) {
    case 1:
    case 2:
      sounds_load_ambient_track("adamb01.rac", 1, 0xab40, 0x1fff);
      return;
    case 3:
      sounds_load_ambient_track("adamb03.rac", 1, 0xae80, 0x1999);
      return;
    case 4:
    case 5:
    case 6:
    case 7:
      sounds_load_ambient_track("adamb04.rac", 1, 0xcbc0, 0x1fff);
      return;
    case 8:
    case 9:
    case 10:
    case 12:
      sounds_load_ambient_track("adamb08.rac", 1, 0xa1c0, 0x1999);
      return;
    case 11:
      sounds_load_ambient_track("adamb11.rac", 1, 0xab40, 0x1999);
      return;
    default:
      sounds_load_ambient_track("adamb11.rac", 1, 0xab40, 0x1999);
      return;
    }
    break;
  case 3:
    switch (room) {
    case 1:
    case 2:
    case 5:
    case 9:
      sounds_load_ambient_track("zoobirds.rac", 1, 0x1b1ee, 0x3000);
      return;
    case 3:
    case 10:
      sounds_load_ambient_track("zootree.rac", 1, 0x548e, 0x3000);
      return;
    case 4:
      sounds_load_ambient_track("zoolab.rac", 1, 0x5b9c, 0x3000);
      return;
    case 6:
      sounds_load_ambient_track("zoodesrt.rac", 1, 0x8b82, 0x3000);
      return;
    case 7:
      sounds_load_ambient_track("zooswamp.rac", 1, 0x5c08, 0x3000);
      return;
    case 8:
      sounds_load_ambient_track("zoosulfr.rac", 1, 0x419c, 0x3000);
      return;
    case 16:
      sounds_load_ambient_track("powersta.rac", 1, 0xad80, 0x3000);
      return;
    default:
      sounds_load_ambient_track("zoobirds.rac", 1, 0x1b1ee, 0x3000);
      return;
    }
    break;
  case 4:
    switch (room) {
    case 2:
    case 3:
    case 4:
      sounds_load_ambient_track("lbbigfar.rac", 1, 0x3160, 0x3fff);
      return;
    case 6: {
      int probe_active;  /**< Selects the activated probe-room ambience. */
      Object *probe = (Object *)object_find(0x40603);
      if (probe->flags.packed & 0x20) {
        probe_active = 1;
      }
      else {
        probe_active = 0;
      }
      if (probe_active) {
        sounds_load_ambient_track("probroom.rac", 1, 0x5a00, 0x3fff);
      }
      else {
        sounds_load_ambient_track("lbbignr.rac", 1, 0x4ebc, 0x3fff);
      }
      return;
    }
    case 1:
    case 5:
    case 10:
    case 11:
      sounds_load_ambient_track("lbctrfar.rac", 1, 0x4e9c, 0x3fff);
      return;
    case 8:
    case 7:
    case 12:
    case 13:
    default:
      sounds_load_ambient_track("lbctnear.rac", 1, 0x4896, 0x3fff);
      return;
    }
    break;
  case 5:
    switch (room) {
    case 1:
    case 2:
      sounds_load_ambient_track("s5amb01.rac", 1, 0xa7c0, 0x1fff);
      return;
    case 3:
      sounds_load_ambient_track("s5amb03.rac", 1, 0xeb80, 0x1fff);
      return;
    case 4:
      sounds_load_ambient_track("s5amb04.rac", 1, 0xb778, 0x1fff);
      return;
    case 5:
      sounds_load_ambient_track("s5amb05.rac", 1, 0x9a00, 0x1fff);
      return;
    case 6:
      sounds_load_ambient_track("s5amb06.rac", 1, 0xb0c0, 0x1fff);
      return;
    case 7:
      sounds_load_ambient_track("s5amb07.rac", 1, 0xb980, 0x1fff);
      return;
    case 8:
      sounds_load_ambient_track("s5amb08.rac", 1, 0x13388, 0x1fff);
      return;
    default:
      sounds_load_ambient_track("s5amb08.rac", 1, 0x13388, 0x1fff);
      return;
    }
    break;
  case 6:
    switch (room) {
    case 1:
      sounds_load_ambient_track("udamb01.rac", 1, 0x4c00, 0x2fff);
      return;
    case 2:
      sounds_load_ambient_track("udamb02.rac", 1, 0x6c32, 0x2fff);
      return;
    case 6:
      sounds_load_ambient_track("udamb06.rac", 1, 0x7a40, 0x2fff);
      return;
    case 9:
      sounds_load_ambient_track("udamb09.rac", 1, 0x62c0, 0x2fff);
      return;
    case 12:
      sounds_load_ambient_track("udamb12.rac", 1, 0x5c80, 0x2fff);
      return;
    default:
      sounds_load_ambient_track("h3amb01.rac", 1, 0x162b0, 0x2fff);
      return;
    }
    break;
  case 7:
    sounds_load_ambient_track("h3amb01.rac", 1, 0x162b0, 0x3fff);
    break;
  }
}

/** @brief Per frame: once the arrival track has ended, starts the room's ambience, and keeps it going.
 *  @note Mac TrekGame.ppc: 0x1327a0.
 *  @note DOS VA 0x3bb87, 108 bytes. */
void awayteam_ambience_tick(void)
{
  if (!g_ambience_arrival_playing && !g_ambience_room_loaded && g_ambience_arrival_started) {
    g_ambience_arrival_playing = 1;
    g_ambience_arrival_started = 0;
  }
  else if (!sounds_ambient_playing() && g_ambient_audio_enabled) {
    if (g_ambience_arrival_playing) {
      awayteam_start_room_ambience();
    }
  }
  awayteam_pump(1);
}

/** @brief The playfield's idle event: runs the triggers (unless a conversation pumps the events) and animates the phaser slider.
 *  @note DOS VA 0x3bc6a, 135 bytes. */
int awayteam_screen_tick(NewwinsWindow *window, WinHandler *handler, void *input)
{
  WinInput *event = (WinInput *)input;

  if (g_away_in_tick == 0) {
    g_away_in_tick = 1;
    if (event->key != 1) {
      viewscr_638c7();
      trigger_tick(1);
    }
    g_away_in_tick = 0;
  }
  if (g_away_phaser_slider != 0) {
    if (g_away_phaser_redraw_time < (int)g_game_clock) {
      g_away_phaser_slider->flags |= WIN_REDRAW;
      g_away_phaser_redraw_time = g_game_clock + 0x32;
    }
  }
  return -1;
}

/** @brief Runs an away mission screen: builds the HUD, beams the team in if asked, pumps events until the team leaves, and frees it all.
 *  @param beam_in  nonzero: show the transporter effect
 *  @return the event loop's result; the low byte 0xfe means the next screen is in the second byte
 *  @note DOS VA 0x3bcf1, 1579 bytes. */
int away_mission_loop(int beam_in)
{
  ListNode *node;
  void *sprites[4];
  int i;
  int count;
  WinHandler handler;

  count = 0;
  g_away_hud_window = new ("..\\objects\\awayteam.cpp", 0x9e2) NewwinsWindow(&g_main_window, 0, 0, g_screen_width - 1, g_screen_height - 1, 0);
  int result;
  g_away_images = new ("..\\objects\\awayteam.cpp", 0x9e6) MrgFile("awayteam.mrg");
  newwins_talk_set_position(0x4b, 0x1dc, 0);
  g_ambience_arrival_playing = 0;
  g_ambience_room_loaded = 0;
  g_ambience_arrival_started = 0;
  g_away_dragging = 0;
  g_away_use_started = 0;
  g_away_drag_x = -1;
  g_away_hover_id = -1;
  awayteam_create_hud_windows(g_away_hud_window);
  g_away_verb = VERB_WALK;
  g_away_person = g_vmstate->selectedId = object_first_crew(g_vmstate->awayTeam);
  g_vmstate->selected = (Object *)object_find(g_away_person);
  newwins_run_window_events(&g_main_window, 3);
  if (beam_in != 0) {
    g_away_phaser_row = 0;
    g_vmstate->field_18 = 0;
    for (node = (ListNode *)g_vmstate->awayTeam; node != 0; node = node->next) {
      if (((Object *)node->data)->sprite != 0) {
        sprites[count++] = ((Object *)node->data)->sprite;
      }
      else {
        mono_print("Object no tengo uno sprite.");
      }
    }
    energize_run_sprite_effect((int *)sprites, count, (char)0, 0, 0);
    awayteam_start_arrival_track();
    awayteam_ambience_tick();
  }
  awayteam_current_person_set(0);
  handler.event = WIN_POLL;
  handler.arg = 0;
  handler.callback = (void *)awayteam_screen_tick;
  newwins_add_item(g_away_hud_window, &handler);
  g_away_screen_window = new ("..\\objects\\awayteam.cpp", 0xa14) NewwinsWindow(&g_main_window, 0, 0, 0, 0, 0);
  handler.event = WIN_POLL;
  handler.arg = 0;
  handler.callback = (void *)awayteam_world_tick;
  newwins_add_item(g_away_screen_window, &handler);
  awaycurs_idle_cursor_timer((char)0);
  awaycurs_select_cursor(g_away_verb, 0);
  newwins_run_window_events(&g_main_window, 0);
  away_ui_build();
  do {
    awayteam_phaser_slide(0, 0, 0);
    for (node = (ListNode *)g_away_object_list; node != 0; node = node->next) {
      QueuedAction *action = (QueuedAction *)node->data;
      if (action->type == 4) {
        ScreenPoint destination;
        destination.x = action->x;
        destination.y = action->y;
        Object *walker = (Object *)object_find(action->object);
        if (awayteam_walk_to(walker, &destination, object_walk_done) == 0) {
          object_queue_op(walker, 0);
        }
      }
    }
    result = newwins_run_window_events(g_away_hud_window, 2);
    if ((result & 0xff) == 0xfe) {
      break;
    }
  } while ((result & 0xff00) && g_vmstate->world < 10);
  if (g_away_combadge_sound != 0) {
    sound_free_sample(g_away_combadge_sound);
    g_away_combadge_sound = 0;
  }
  if (g_away_sound_90 != 0) {
    sound_free_sample(g_away_sound_90);
    g_away_sound_90 = 0;
  }
  if (g_away_tricorder_sound != 0) {
    sound_free_sample(g_away_tricorder_sound);
    g_away_tricorder_sound = 0;
  }
  if (g_away_screen_window != 0) {
    delete g_away_screen_window;
    g_away_screen_window = 0;
  }
  while (awaycurs_cursor_stack(0) > 0) {
  }
  awaycurs_install_cursor(0, -1);
  g_away_selected_item = 0;
  g_away_status_buffer[0] = 0;
  g_away_status_text = 0;
  for (i = 0; i < g_away_items_used; ++i) {
    delete g_away_items[i].sprite;
  }
  g_away_items_used = 0;
  if (g_away_person_sprite != 0) {
    delete g_away_person_sprite;
    g_away_person_sprite = 0;
  }
  newwins_talk_set_position(-1, -1, 0);
  delete g_away_images;
  g_away_images = 0;
  delete g_away_person_window;
  g_away_person_window = 0;
  screen_free_sprites(g_vmstate->awayTeam);
  g_away_phaser_panel = 0;
  delete g_away_hud_window;
  memset(g_away_item_windows, 0, sizeof(g_away_item_windows));
  dbgmenu_tools_memory_sanity_check();
  return result;
}

/** One entry of the facing table: headings below `limit` degrees use `facing`. */
struct FacingStep {
  int limit;
  int facing;
};
extern FacingStep g_facing_steps[8];   /**< DOS 0x15978c: eight 45-degree sectors */

/** The facing (one of eight) for a step from (x0, y0) to (x1, y1): the heading in degrees, 0 = up and 90 = right
 *  (atan of dy / dx, +90 or +270 by the sign of dx; straight up or down when dx is 0), looked up in
 *  g_facing_steps.
 *  @return the facing, or 0.
 *  @note DOS VA 0x3c31c [asm]. */
int awayteam_facing_for_step(int x0, int y0, int x1, int y1)
{
  float dx;
  float dy;
  int angle;
  unsigned i;

  dx = x1 - x0;
  dy = y1 - y0;
  if (dx != 0) {
    angle = atan(dy / dx) * 180.0 / 3.141592653589793;
    if (dx >= 0)
      angle += 0x5a;
    else
      angle += 0x10e;
  }
  else
    angle = dy > 0.0 ? 0xb4 : 0;
  for (i = 0; i < 8; i++)
    if (angle < g_facing_steps[i].limit)
      return g_facing_steps[i].facing;
  return 0;
}

/** @brief Finds a path for a crew member and starts the walk.
 *  @param done  called at the end of the walk, or 0
 *  @return 0 when there is nowhere to go: no path, or the member is already there
 *  @note DOS VA 0x3c405, 265 bytes. */
int awayteam_walk_to(Object *walker, ScreenPoint *destination, void *done)
{
  int count;
  PathPoint path[64];

  if (walker == 0 || walker->sprite == 0) {
    return 1;
  }
  awaycurs_3f0fd(walker->x, walker->y, destination->x, destination->y, &count, path, walker);
  if (count > 1) {
    if (count == 2) {
      if (path[0].x == path[1].x && path[0].y == path[1].y) {
        return 0;
      }
    }
    if (g_away_polys_on != 0) {
      awayteam_draw_path(count, path);
    }
    sprite_set_path(walker->sprite, count, path, awayteam_walk_speed());
    if (done != 0) {
      sprite_set_path_callback(walker->sprite, 0, done);
    }
    return 1;
  }
  return 0;
}

extern char * PTR_s_OBJECT_STRUCT_00103b4c;
/** @brief Debug menu Objects > Display object: asks for an id and shows the record.
 *  @note DOS VA 0x3c50e, 142 bytes. */
void dbgmenu_objects_display_object(void)
{
  char text[64];
  int id;
  Object *object;

  if (g_WinSCREEN_20fc58 != 0) {
    if (mono_prompt("Which object ?", 0, text, 0x18) == 0) {
      return;
    }
  }
  else {
    return;
  }
  runtime_b5935(text, "%x", &id);
  object = (Object *)object_find(id);
  *(byte *)&g_away_bitmaps_on ^= 1;
  if (object != 0) {
    mono_window_from_template(&PTR_s_OBJECT_STRUCT_00103b4c, object);
  }
  else {
    mono_message("Couldn't find the object");
  }
}

/** @brief Debug overlay: writes a region's number in the middle of it.  Its bounds are never found: the comparisons are the wrong way
 *         round, and the lowest y is never set (another variable is set twice) [asm].
 *  @note DOS VA 0x3c5d9, 331 bytes. */
void awayteam_label_region(ScreenRegion *region)
{
  char text[12];
  int left;
  int top;
  int right;
  int bottom;
  int i;

  left = 10000;
  top = 10000;
  right = -1;
  right = -1;
  for (i = 0; i < region->shape->count; ++i) {
    if (region->shape->points[i].x > left) {
      left = region->shape->points[i].x;
    }
    if (region->shape->points[i].y > top) {
      top = region->shape->points[i].y;
    }
    if (region->shape->points[i].x < right) {
      right = region->shape->points[i].x;
    }
    if (region->shape->points[i].y < bottom) {
      bottom = region->shape->points[i].y;
    }
  }
  runtime_b70af(region->id, text, 10);
  awayteam_draw_debug_label(text, (short)((right - left) / 2 + left), (short)((bottom - top) / 2 + top));
}

/** @brief Debug overlay: draws a walk path.
 *  @note DOS VA 0x3c724, 219 bytes. */
void awayteam_draw_path(int count, PathPoint *path)
{
  int i;
  ClipRect clip;
  void *screen_data;

  cpputils_update_rect(0, 0, g_screen_width - 1, g_screen_height - 1);
  clip.left = clip.top = 0;
  clip.right = g_screen_width - 1;
  clip.bottom = g_screen_height - 1;
  screen_set_clip(&clip);
  screen_data = g_vmstate->screenData;
  awayteam_update_span_bounds(0, 0, g_screen_width - 1, g_screen_height - 1);
  for (i = 0; i < count - 1; i++) {
    screen_draw_line(path[i].x, path[i].y, path[i + 1].x, path[i + 1].y, 0xa0);
  }
  sprite_2769f();
}

/** @brief Debug overlay "Toggle Polys": outlines the screen's walk regions, the open ones in another colour, with their numbers.
 *  @note DOS VA 0x3c7ff, 411 bytes. */
void awayteam_draw_regions(void)
{
  ClipRect clip;
  int count;
  signed char *open;
  ScreenRegions *regions;
  short j;
  short i;

  cpputils_update_rect(0, 0, g_screen_width - 1, g_screen_height - 1);
  clip.left = clip.top = 0;
  clip.right = g_screen_width - 1;
  clip.bottom = g_screen_height - 1;
  screen_set_clip(&clip);
  regions = (ScreenRegions *)g_vmstate->screenData;
  for (i = 0; i < regions->count; i++) {
    count = regions->regions[i].shape->count;
    open = (signed char *)regions_flag_ptr(regions->regions[i].id);
    for (j = 0; j < count; j++) {
      screen_draw_line(regions->regions[i].shape->points[j].x, regions->regions[i].shape->points[j].y,
                                  regions->regions[i].shape->points[(j + 1) % count].x, regions->regions[i].shape->points[(j + 1) % count].y,
                                  *open == 1 ? 0xcf : 0xd0);
    }
    awayteam_label_region(&regions->regions[i]);
  }
}

/** @brief Debug overlay "Toggle Objs": boxes around the screen's objects.
 *  @note DOS VA 0x3c99a, 319 bytes. */
void awayteam_draw_object_boxes(void)
{
  ClipRect clip;
  int right;
  int left;
  int bottom;
  int top;
  Object *object;
  Sprite *sprite;
  ListNode *node;

  object = 0;
  cpputils_update_rect(0, 0, g_screen_width - 1, g_screen_height - 1);
  clip.left = clip.top = 0;
  clip.right = g_screen_width - 1;
  clip.bottom = g_screen_height - 1;
  screen_set_clip(&clip);
  for (node = (ListNode *)g_vmstate->lists[L_LIST_90]; node != 0; node = node->next) {
    object = (Object *)node->data;
    sprite = (Sprite *)object->sprite;
    left = sprite->left;
    right = sprite->right;
    top = sprite->top;
    bottom = sprite->bottom;
    screen_draw_line(left, top, right, top, 0xae);
    screen_draw_line(left, bottom, right, bottom, 0xae);
    screen_draw_line(left, top, left, bottom, 0xae);
    screen_draw_line(right, top, right, bottom, 0xae);
  }
}

/** @brief Debug overlay "Toggle Bitmaps": a small cross at every object's position.
 *  @note DOS VA 0x3cad9, 285 bytes. */
void awayteam_draw_object_origins(void)
{
  ClipRect clip;
  int right;
  int left;
  int bottom;
  int top;
  Object *object;
  Sprite *sprite;
  ListNode *node;

  object = 0;
  cpputils_update_rect(0, 0, g_screen_width - 1, g_screen_height - 1);
  clip.left = clip.top = 0;
  clip.right = g_screen_width - 1;
  clip.bottom = g_screen_height - 1;
  screen_set_clip(&clip);
  for (node = (ListNode *)g_vmstate->lists[L_LIST_90]; node != 0; node = node->next) {
    object = (Object *)node->data;
    sprite = (Sprite *)object->sprite;
    left = object->x - 3;
    top = object->y;
    right = left + 6;
    bottom = top;
    screen_draw_line(left, top, right, bottom, 0xae);
    top = object->y - 3;
    left = object->x;
    bottom = top + 6;
    right = left;
    screen_draw_line(left, top, right, bottom, 0xae);
  }
}

/** @brief Whether a crew member's sprite is walking a path.
 *  @note DOS VA 0x3cc3c, 56 bytes. */
int awayteam_sprite_has_path(void *sprite)
{
  return *(int *)((char *)sprite + 0xb0) != 0 ? 1 : 0;
}
