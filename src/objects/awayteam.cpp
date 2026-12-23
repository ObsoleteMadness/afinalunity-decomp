/** @file awayteam.cpp */

#define NOPROTO_dbgmenu_combat_enterprise_kill
#define NOPROTO_dbgmenu_combat_exit_result
#define NOPROTO_dbgmenu_combat_enter_result
#define NOPROTO_dbgmenu_break_out
#define NOPROTO_combat_clear_view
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

#define NOPROTO_awaycurs_depth_scale_at
#define NOPROTO_awayteam_draw_health_bar
#define NOPROTO_awayteam_object_at
#define NOPROTO_awayteam_pick_object
#define NOPROTO_awayteam_current_person_set
#define NOPROTO_newwins_icon_file
#define NOPROTO_newwins_run_window_events
#define NOPROTO_object_perform_action
#define NOPROTO_resmgr_entry_ptr
#define NOPROTO_sound_load_sample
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
#define NOPROTO_awayteam_label_region
#define NOPROTO_awayteam_draw_path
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
#define NOPROTO_awayteam_set_combadge_state
#define NOPROTO_awayteam_pump
#define NOPROTO_awayteam_draw_debug_label
#define NOPROTO_panel_draw
#include "codes.h"
#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "object.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
#include <stdlib.h>
#include "lists.h"
#include "away.h"
#include "choice_window.h"
#include "panel.h"
#include "mono.h"
extern char *g_text_object_struct;  /**< DOS 0x103b4c */

/** Framebuffer width in pixels (used for the clip span in result_general/result_ship). [asm] (DOS 0x105340) */
extern int g_screen_width;  /**< DOS 0x105340 */

/** Framebuffer height in pixels. [asm] (DOS 0x105344) */
extern int g_screen_height;  /**< DOS 0x105344 */

/** Main screen window record pumped by newwins_run_window_events (boot legal screen, energize effect, ...). [inf] (DOS 0x18aa44) */
extern NewwinsWindow g_main_window;  /**< DOS 0x18aa44 */

/** Set to 1 while a talk line is being shown, cleared afterwards. [inf] (DOS 0x1683c0) */
extern int g_replay_recording;  /**< DOS 0x1683c0 */

/** Master flag: non-zero when the sound driver is up and cues may be scheduled (g_unit_audio_enabled in globals.txt). [asm] (DOS 0x189558) */
extern byte g_sound_enabled;  /**< DOS 0x189558 */

/** Ambient/background audio enabled flag checked in units_control_audio. [inf] (DOS 0x189559) */
extern byte g_ambient_enabled;  /**< DOS 0x189559 */

/** Value copied into the sub-record at +0xc. [inf] (DOS 0x21092c) */
extern int g_sound_button;  /**< DOS 0x21092c */

/** Title screen flag set to 1. [inf] (DOS 0x20fd85) */
extern byte g_ambience_arrival_playing;  /**< DOS 0x20fd85 */

/** Title screen flag cleared to 0. [inf] (DOS 0x20fd86) */
extern byte g_ambience_room_loaded;  /**< DOS 0x20fd86 */

/** Title screen flag set to 1. [inf] (DOS 0x20fd87) */
extern byte g_ambience_arrival_started;  /**< DOS 0x20fd87 */

/** Debug toggle: polygons shown. [inf] (DOS 0x20fcc4) */
extern int g_away_polys_on;  /**< DOS 0x20fcc4 */

/** Debug menu entry "Toggle Polys   ON/OFF". [inf] (DOS 0x20fcdc) */
extern MonoMenu *g_away_polys_label;  /**< DOS 0x20fcdc */

/** Debug toggle: objects shown. [inf] (DOS 0x20fcc8) */
extern int g_away_objs_on;  /**< DOS 0x20fcc8 */

/** Debug menu entry "Toggle Objs    ON/OFF". [inf] (DOS 0x20fcd4) */
extern MonoMenu *g_away_objs_label;  /**< DOS 0x20fcd4 */

/** Debug toggle: bitmaps shown. [inf] (DOS 0x20fccc) */
extern int g_away_bitmaps_on;  /**< DOS 0x20fccc */

/** Debug menu entry "Toggle Bitmaps ON/OFF". [inf] (DOS 0x20fcd8) */
extern MonoMenu *g_away_bitmaps_label;  /**< DOS 0x20fcd8 */

/** Table (stride 0xc) upper bound of a range. [inf] (DOS 0x1597ec) */
extern byte g_away_range_hi;  /**< DOS 0x1597ec */

/** Table (stride 0xc) lower bound of a range. [inf] (DOS 0x1597e8) */
extern byte g_away_range_lo;  /**< DOS 0x1597e8 */

/** Table (stride 0xc) format string of the range readout. [inf] (DOS 0x1597e4) */
extern byte g_away_range_fmt;  /**< DOS 0x1597e4 */

/** Click lock flag in awayteam_handle_action_event. [inf] (DOS 0x20fca8) */
extern int g_away_click_lock;  /**< DOS 0x20fca8 */

/** Away-mission flag tested in away_ui_build. [inf] (DOS 0x20fcd0) */
extern int g_away_debug_menu;  /**< DOS 0x20fcd0 */

/** Linked list of away-mission objects walked by away_mission_loop. [inf] (DOS 0x2115c8) */
extern int g_delayed_actions;  /**< DOS 0x2115c8 */

/** Two rows of the health bar, which is 5 pixels wide. */
#define HEALTH_ROWS_BYTES (2 * 5)
extern char g_health_row_empty[12];          /**< DOS 0x15975c one row pair of the health bar (10 bytes) above the health */
extern char g_health_row_ok[12];             /**< DOS 0x159768 between the stun level and the health */
extern char g_health_row_stunned[12];        /**< DOS 0x159774 below the stun level */
char *newwins_icon_file(int id);
int awaycurs_depth_scale_at(char mode, int x, int y, dword *region, int scale);
void *resmgr_entry_ptr(MrgFile *archive, short index);
void *sound_load_sample(char *name, char decode, char loop);
int newwins_run_window_events(NewwinsWindow *window, int count);
unsigned object_perform_action(Object *target, char action, int actor, int tool, int x, int y);
void awayteam_draw_health_bar(int x, int y, int health, int stunned);
void awayteam_current_person_set(int next);
Object *awayteam_object_at(WinInput *click, ListNode *list);
Object *awayteam_pick_object(WinInput *click);
void trigger_tick(char on_mission);
extern char *g_away_contact_answers[];       /**< DOS 0x159780 */
/** Puts the tool in hand back into the inventory row. */
#define DESELECT_ITEM() \
  if (g_away_selected_item != 0) { \
    g_away_selected_item->sprite->show_sprite(); \
    awaycurs_install_cursor(0, -1); \
    g_away_selected_item = 0; \
  }
void awayteam_enable_walk(char enabled);
int awayteam_draw_phaser_slider(NewwinsWindow *window);
int awayteam_phaser_slide(NewwinsWindow *window, WinHandler *handler, WinInput *input);
int awayteam_open_admin_menu(NewwinsWindow *window, WinHandler *handler, WinInput *input);
int awayteam_contact_ship(void);
int awayteam_draw_verbs(NewwinsWindow *window, WinHandler *handler, WinInput *input);
int awayteam_verb_click(NewwinsWindow *window, WinHandler *handler, WinInput *input);
int awayteam_phaser_hover(NewwinsWindow *window, WinHandler *handler, WinInput *input);
int awayteam_key(NewwinsWindow *window, WinHandler *handler, WinInput *input);
int awayteam_inventory_click(NewwinsWindow *window, WinHandler *handler, WinInput *input);
int awayteam_inventory_scroll_up(void);
int awayteam_draw_inventory_slot(NewwinsWindow *window, WinHandler *handler);
void awayteam_inventory_add(int id);
void awayteam_unlock_cursor(int id);
void awayteam_inventory_remove(int id);
int awayteam_screen_tick(NewwinsWindow *window, WinHandler *handler, WinInput *input);
void awayteam_create_hud_windows(NewwinsWindow *screen);
void awayteam_draw_animated_image(PanelAnimation *image);
void gauge_draw_icons(Gauge *gauge);
void gauge_draw_ten(Gauge *gauge);
void gauge_draw_segments(Gauge *gauge);
void gauge_draw(Gauge *gauge);
void dbgmenu_combat_toggle_debug(void);
void awayteam_say_fail_line(int result, int action);
int awayteam_handle_action_event(NewwinsWindow *window, WinHandler *handler, WinInput *input);
int awayteam_world_tick(NewwinsWindow *window, WinHandler *handler, WinInput *input);
void away_ui_build(void);
int away_mission_loop(int beam_in);
void dbgmenu_objects_display_object(void);
void awayteam_label_region(ScreenRegion *region);
void awayteam_draw_path(int count, PathPoint *path);
void awayteam_draw_regions(void);
void awayteam_draw_object_boxes(void);
void awayteam_draw_object_origins(void);
extern signed char g_ctype_table[];          /**< DOS 0x102880 the C library's character classes; 0xe0: a letter or digit */
void awaycurs_idle_cursor_timer(char enable);
void awayteam_draw_image_item(PanelImage *item);
void awayteam_draw_lamp(PanelLamp *lamp);
void awayteam_draw_image_pair(PanelSensor *pair);
void panel_button_draw(PanelButton *button);
void panel_button_draw_text(PanelTextButton *button);
void panel_slider_reset(PanelToggle *slider);
void awayteam_draw_frame(ShortRect *rect);
void label_draw(PanelLabel *label);
void label_draw_highlighted(PanelLabel *label);
void gauge_draw_wide(Gauge *gauge);
void color_box_draw(PanelCheckbox *box);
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
int awayteam_walk_speed(void);
void panel_draw(Panel *panel);
int crt_rand(void);
int crt_sprintf(char *text, const char *format, ...);
void dbgmenu_combat_enterprise_kill(void);
void dbgmenu_combat_exit_result(void);
void dbgmenu_combat_enter_result(void);
void dbgmenu_break_out(void);
void awayteam_toggle_polys_on(void);
void awayteam_toggle_objs_on(void);
void awayteam_toggle_bitmaps_on(void);
void awayteam_start_arrival_track(void);

int crt_strcmp(const char *a, const char *b);
int crt_atoi(const char *text);
int crt_sscanf(const char *text, const char *format, ...);
int crt_abs(int value);
char *crt_itoa(int value, char *text, int radix);
void awayteam_update_crew(void);
int awayteam_inventory_hover(NewwinsWindow *window, WinHandler *handler, WinInput *input);
int awayteam_screen_hover(NewwinsWindow *window, WinHandler *handler, WinInput *input);
int awayteam_screen_drag(NewwinsWindow *window, WinHandler *handler, WinInput *input);
void awayteam_load_room_ambience(void);

void dbgmenu_combat_enterprise_kill(void)

{
  byte text [60];
  byte event_kind [4];
  Object *event_object;
  int event_other;
  int event_arg;
  int event_x;
  int event_y;
  
  if (g_combat_state == 0x0) {
    mono_message("ERROR: Space combat not initialized yet.");
  }
  else if (g_combat_state->player == 0) {
    mono_message("ERROR: No selected enterprise.");
  }
  else if (g_combat_state->player->destroyed != 0) {
    mono_message("ERROR: enterprise is already dead.");
  }
  else {
    if (g_combat_state->player->object == 0) {
      mono_message("ERROR: enterprise has no object pointer.");
    }
    else if (g_combat_state->player->object->phaser == 0) {
      mono_message("ERROR: Seems that Steve Tsai has not updated PHASER.MAP!");
      crt_sprintf((char *)text,"NOTE: Object id %d\n", g_combat_state->target->object->id);
      mono_message((char *)text);
    }
    else {
      event_kind[0] = 6;
      event_object = g_combat_state->player->object;
      event_other = 0xffffffff;
      event_arg = 0;
      event_x = 0xffffffff;
      event_y = 0xffffffff;
      ai_run_destroyed_script((CTX *)event_kind);
    }
  }
  return;
}

void dbgmenu_combat_exit_result(void)

{
  if (g_combat_state == 0x0) {
    mono_message("ERROR: Space combat not initialized yet.");
  }
  else if (g_combat_state->exit_marker == 0) {
    mono_message("ERROR: No exit object.");
  }
  else {
    ai_use_object(g_combat_state->exit_marker);
  }
  return;
}

void dbgmenu_combat_enter_result(void)

{
  if (g_combat_state == 0x0) {
    mono_message("ERROR: Space combat not initialized yet.");
  }
  else if (g_combat_state->enter_marker == 0) {
    mono_message("ERROR: No enter object.");
  }
  else {
    ai_use_object(g_combat_state->enter_marker);
  }
  return;
}

void dbgmenu_break_out(void)

{
  mono_print("breakout()\n");
  return;
}

/** @brief Draws the visible items of a panel, each by its type: button, label, frame, gauge, lamp, image and so on.
 *  @note DOS VA 0x31144, 502 bytes.
 *  @note Looks out of place in this file, but its address is among this module's functions, so the original compiled it here. [asm] */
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
        label_draw((PanelLabel *)panel->items[i].widget);
        break;
      case PANEL_FRAME:
        awayteam_draw_frame((ShortRect *)panel->items[i].widget);
        break;
      case PANEL_GAUGE:
        gauge_draw((Gauge *)panel->items[i].widget);
        break;
      case PANEL_LAMP:
        awayteam_draw_lamp((PanelLamp *)panel->items[i].widget);
        break;
      case PANEL_IMAGE:
        awayteam_draw_image_item((PanelImage *)panel->items[i].widget);
        break;
      case PANEL_TOGGLE:
        panel_slider_reset((PanelToggle *)panel->items[i].widget);
        break;
      case PANEL_ANIMATION:
        awayteam_draw_animated_image((PanelAnimation *)panel->items[i].widget);
        break;
      case PANEL_SENSOR:
        awayteam_draw_image_pair((PanelSensor *)panel->items[i].widget);
        break;
      case PANEL_CHECKBOX:
        color_box_draw((PanelCheckbox *)panel->items[i].widget);
        break;
      case PANEL_TEXT_BUTTON:
        panel_button_draw_text((PanelTextButton *)panel->items[i].widget);
        break;
      case PANEL_SMALL_LABEL:
        label_draw_highlighted((PanelLabel *)panel->items[i].widget);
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
void awayteam_draw_image_item(PanelImage *item)
{
  if (item->image != 0) {
    screen_draw_transparent(item->left, item->top, item->image);
    screen_mark_dirty(item->left, item->top, item->right, item->bottom);
  }
}

/** @brief Draws a two-state indicator: one image lit, another unlit.
 *  @note DOS VA 0x313bc, 131 bytes. */
void awayteam_draw_lamp(PanelLamp *lamp)
{
  if (lamp->lit_image != 0 && lamp->unlit_image != 0) {
    if (lamp->lit) {
      screen_draw_transparent(lamp->left, lamp->top, lamp->lit_image);
    }
    else {
      screen_draw_transparent(lamp->left, lamp->top, lamp->unlit_image);
    }
    screen_mark_dirty(lamp->left, lamp->top, lamp->right, lamp->bottom);
  }
}

/** @brief Draws two images side by side at fixed places (134,314) and (254,314).
 *  @note DOS VA 0x3143f, 141 bytes. */
void awayteam_draw_image_pair(PanelSensor *pair)
{
  if (pair->left_image != 0 && pair->right_image != 0) {
    screen_draw_transparent(0x86, 0x13a, pair->left_image);
    screen_mark_dirty(0x86, 0x13a, 0xf5, 0x1a2);
    screen_draw_transparent(0xfe, 0x13a, pair->right_image);
    screen_mark_dirty(0xfe, 0x13a, 0x16d, 0x1a2);
  }
}

/** @brief Draws a panel button, up or pressed.
 *  @note Mac TrekGame.ppc: 0x185e80.
 *  @note DOS VA 0x315c7, 130 bytes.
 *  @note Looks out of place in this file, but its address is among this module's functions, so the original compiled it here. [asm] */
void panel_button_draw(PanelButton *button)
{
  if (button->pressed) {
    if (button->pressed_image == 0) {
      return;
    }
    screen_draw_transparent(button->left, button->top, button->pressed_image);
  }
  else {
    if (button->image == 0) {
      return;
    }
    screen_draw_transparent(button->left, button->top, button->image);
  }
  screen_mark_dirty(button->left, button->top, button->right, button->bottom);
}

/** @brief Draws a panel button with its text; the text moves right when there is an icon.
 *  @note DOS VA 0x31649, 262 bytes.
 *  @note Looks out of place in this file, but its address is among this module's functions, so the original compiled it here. [asm] */
void panel_button_draw_text(PanelTextButton *button)
{
  cpputils_fill_rect(button->left + 1, button->top + 1, button->right, button->bottom, 0);
  if (button->pressed) {
    if (button->pressed_image == 0) {
      return;
    }
    screen_draw_transparent(button->left, button->top, button->pressed_image);
  }
  else {
    if (button->image == 0) {
      return;
    }
    screen_draw_transparent(button->left, button->top, button->image);
  }
  if (button->text != 0) {
    screen_select_font(2);
    if (button->selectable != 0) {
      screen_draw_string(button->text_x + 0xf, button->text_y, button->text);
    }
    else {
      screen_draw_string(button->text_x, button->text_y, button->text);
    }
  }
  screen_mark_dirty(button->left, button->top, button->right, button->bottom);
}

/** @brief Draws a slider with its knob at rest and marks it as not dragged.
 *  @note DOS VA 0x3174f, 117 bytes.
 *  @note Looks out of place in this file, but its address is among this module's functions, so the original compiled it here. [asm] */
void panel_slider_reset(PanelToggle *slider)
{
  screen_draw_transparent(slider->left, slider->top, slider->image);
  screen_draw_transparent(slider->light_x, slider->light_y, slider->light);
  slider->pressed = 0;
  slider->time = 0;
  screen_mark_dirty(slider->left, slider->top, slider->right, slider->bottom);
}

/** @brief Draws a grey frame along a rectangle.
 *  @note DOS VA 0x317c4, 225 bytes. */
void awayteam_draw_frame(ShortRect *rect)
{
  screen_draw_vline(rect->left, rect->top, rect->bottom, 0x84);
  screen_draw_vline(rect->right, rect->top, rect->bottom, 0x84);
  screen_draw_hline(rect->top, rect->left, rect->right, 0x84);
  screen_draw_hline(rect->bottom, rect->left, rect->right, 0x84);
  screen_mark_dirty(rect->left - 1, rect->top - 1, rect->right + 1, rect->bottom + 1);
}

/** @brief Draws a label in the panel font.
 *  @note DOS VA 0x318a5, 120 bytes. */
void label_draw(PanelLabel *label)
{
  screen_save_text_state();
  screen_select_font(2);
  if (label->text != 0) {
    screen_draw_string(label->left + 1, label->top + 2, label->text);
  }
  screen_mark_dirty(label->left + 1, label->top + 2, label->right + 1, label->bottom + 2);
  screen_restore_text_state();
}

/** @brief Draws a label in the small font, highlighted.
 *  @note DOS VA 0x3191d, 135 bytes. */
void label_draw_highlighted(PanelLabel *label)
{
  screen_save_text_state();
  screen_select_font(0);
  screen_set_text_colors(0xad, 0);
  if (label->text != 0) {
    screen_draw_string(label->left + 1, label->top + 2, label->text);
  }
  screen_mark_dirty(label->left + 1, label->top + 2, label->right + 1, label->bottom + 2);
  screen_restore_text_state();
}

/** @brief Fills a colour box; the selected one is drawn as a smaller black square.
 *  @note Mac TrekGame.ppc: 0x186950.
 *  @note DOS VA 0x32073, 163 bytes. */
void color_box_draw(PanelCheckbox *box)
{
  if (box->on) {
    cpputils_fill_rect(box->left + 6, box->top + 6, box->right - 6, box->bottom - 6, 0);
  }
  else {
    cpputils_fill_rect(box->left + 2, box->top + 2, box->right - 2, box->bottom - 2, box->color);
  }
  screen_mark_dirty(box->left, box->top, box->right, box->bottom);
}

/** @brief Blanks the tactical view and the strip to its left.
 *  @note DOS VA 0x3287c, 121 bytes. */
void combat_clear_view(void)
{
  cpputils_fill_rect(0xfe, 0x1b, 0x27b, 0x165, 0);
  cpputils_fill_rect(0xf5, 0x14, 0xf8, 0xc4, 0);
  screen_mark_dirty(0xf5, 0x14, 0xf8, 0xc4);
  screen_mark_dirty(0xfe, 0x1b, 0x27b, 0x165);
}

/** @brief Draws a text in the panel font and marks 100 by 20 pixels as changed.
 *  @note DOS VA 0x328f5, 87 bytes. */
void awayteam_draw_panel_text(int x, int y, char *text)
{
  screen_save_text_state();
  screen_select_font(2);
  screen_draw_string(x, y, text);
  screen_restore_text_state();
  screen_mark_dirty(x, y, x + 100, y + 0x14);
}

/** @brief Shows a text in the lower left panel at once.
 *  @note DOS VA 0x3294c, 99 bytes. */
void awayteam_show_panel_text(char *text)
{
  if (text != 0) {
    cpputils_fill_rect(0x3e, 0x186, 0xf0, 0x1dc, 0);
    awayteam_draw_panel_text(0x3e, 400, text);
    screen_mark_dirty(0x3e, 0x186, 0xf0, 0x1dc);
    screen_update_frame();
  }
}

void awayteam_current_person_set(int next);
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
  return EVENT_DONE;
}

/** @brief Draws the status line: the description of what the mouse is over.
 *  @note DOS VA 0x38eea, 145 bytes. */
int awayteam_draw_status_line(NewwinsWindow *window)
{
  cpputils_fill_rect(window->rect.left, window->rect.top, window->rect.right, window->rect.bottom, 0x80);
  if (g_away_status_text != 0) {
    screen_save_text_state();
    screen_select_font(2);
    screen_draw_text(window->rect.left, window->rect.top, g_away_status_text);
    screen_restore_text_state();
  }
  return EVENT_PASS_ON;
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
    sound_play((DosSample *)g_sound_button, sound_get_volume());
    g_away_first_item = g_away_first_item + 1;
    awayteam_redraw_inventory();
  }
  return EVENT_DONE;
}

/** @brief Debug menu: switches the walk polygons' display and updates the menu text.
 *  @note DOS VA 0x3aedb, 134 bytes. */
void awayteam_toggle_polys_on(void)

{
  
  if (g_away_polys_on != 0) {
    g_away_polys_on = 0;
    strcpy(g_away_polys_label->label,"Toggle Polys   OFF");
    g_away_polys_label->width = strlen(g_away_polys_label->label);
  }
  else {
    g_away_polys_on = 1;
    strcpy(g_away_polys_label->label,"Toggle Polys   ON");
    g_away_polys_label->width = strlen(g_away_polys_label->label);
  }
  return;
}

/** @brief Debug menu: switches the objects' display and updates the menu text.
 *  @note DOS VA 0x3af61, 134 bytes. */
void awayteam_toggle_objs_on(void)

{
  
  if (g_away_objs_on != 0) {
    g_away_objs_on = 0;
    strcpy(g_away_objs_label->label,"Toggle Objs    OFF");
    g_away_objs_label->width = strlen(g_away_objs_label->label);
  }
  else {
    g_away_objs_on = 1;
    strcpy(g_away_objs_label->label,"Toggle Objs    ON");
    g_away_objs_label->width = strlen(g_away_objs_label->label);
  }
  return;
}

/** @brief Debug menu: switches the bitmaps' display and updates the menu text.
 *  @note DOS VA 0x3afe7, 134 bytes. */
void awayteam_toggle_bitmaps_on(void)

{
  
  if (g_away_bitmaps_on != 0) {
    g_away_bitmaps_on = 0;
    strcpy(g_away_bitmaps_label->label,"Toggle Bitmaps OFF");
    g_away_bitmaps_label->width = strlen(g_away_bitmaps_label->label);
  }
  else {
    g_away_bitmaps_on = 1;
    strcpy(g_away_bitmaps_label->label,"Toggle Bitmaps ON");
    g_away_bitmaps_label->width = strlen(g_away_bitmaps_label->label);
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
  byte track_name [144];
  int world_index;
  int offset;
  int count;
  
  world_index = g_vmstate->world + -1;
  if ((world_index < 0) || (6 < world_index)) {
    sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
  }
  count = (*(int *)(&g_away_range_hi + world_index * 0xc) - *(int *)(&g_away_range_lo + world_index * 0xc)) + 1;
  offset = crt_rand() % count;
  crt_sprintf((char *)track_name,(const char *)(*(int *)(&g_away_range_fmt + world_index * 0xc)), *(int *)(&g_away_range_lo + world_index * 0xc) + offset);
  sounds_load_ambient_track((char *)(track_name),0,0,0x3fff);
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
    if (!sounds_ambient_playing() && g_ambient_enabled) {
      awayteam_start_room_ambience();
    }
  }
  if (what & 2) {
    newwins_run_window_events(&g_main_window, RUN_ONCE);
  }
}

/** @brief Debug overlay: writes a text on the picture.
 *  @note DOS VA 0x3c59c, 61 bytes. */
void awayteam_draw_debug_label(char *text, int x, int y)
{
  screen_set_text_colors(0x14, 0);
  screen_select_font(1);
  screen_draw_text((short)x, (short)y, text);
}

/** @brief Takes a sprite off its path. [inf]
 *  @note DOS VA 0x3cc74, 24 bytes.
 *  @note Looks out of place in this file: probably an inline function of a header, of which the compiler left one copy in the first module that used it. [inf] */
void Sprite::stop_walk()
{
  *((byte *)this + 0x38) &= 0xdb;
}

/** @brief Holds a sprite on its path. [inf]
 *  @note DOS VA 0x3cc8c, 24 bytes.
 *  @note Looks out of place in this file: probably an inline function of a header, of which the compiler left one copy in the first module that used it. [inf] */
void Sprite::pause_walk()
{
  *((byte *)this + 0x38) |= 4;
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

  if (g_combat_state == 0) {
    mono_message("ERROR: Space combat not initialized yet.");
  }
  else {
    int *flag;

    if (mono_prompt("Which ship id?", 0, text, 4) != 0) {
      ship = crt_atoi(text);
      if (ship < 0 || ship > (g_combat_state)->ship_count) {
        mono_message("ERROR: Illegal ship type");
      }
      else {
        flag = &g_combat_state->ships[ship]->tactics->trace;
        *flag = !*flag;
      }
    }
  }
}

/** @brief Draws one of an image's three frames.
 *  @note DOS VA 0x314cc, 251 bytes. */
void awayteam_draw_animated_image(PanelAnimation *image)
{
  if (image->frames[0] != 0 && image->frames[1] != 0 && image->frames[2] != 0) {
    switch (image->frame) {   /* plain numbers: the three frames */
    case 0:
      screen_draw_transparent(image->left, image->top, image->frames[0]);
      break;
    case 1:
      screen_draw_transparent(image->left, image->top, image->frames[1]);
      break;
    case 2:
      screen_draw_transparent(image->left, image->top, image->frames[2]);
      break;
    default:
      image->frame = 0;
      screen_draw_transparent(image->left, image->top, image->frames[0]);
      break;
    }
    screen_mark_dirty(image->left, image->top, image->right, image->bottom);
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
    screen_draw_transparent(gauge->left + i * 10, gauge->top, gauge->image);
    screen_draw_vline(gauge->left + 1 + i * 10, gauge->top, gauge->top + 0x12, 0);
    screen_draw_vline(gauge->left + 11 + i * 10, gauge->top, gauge->top + 0x12, 0);
  }
  screen_draw_hline(gauge->top - 1, gauge->left, gauge->left + 0x67, 0);
  screen_draw_hline(gauge->top - 2, gauge->left, gauge->left + 0x67, 0);
  screen_draw_hline(gauge->top, gauge->left, gauge->left + 0x67, 0);
  screen_draw_hline(gauge->top + 0x12, gauge->left, gauge->left + 0x67, 0);
  screen_draw_hline(gauge->top + 0x11, gauge->left, gauge->left + 0x67, 0);
  if (gauge->value < 10) {
    for (i = gauge->value; i < 10; i++) {
      cpputils_fill_rect(gauge->left + i * 10, gauge->top, gauge->left + 9 + i * 10, gauge->top + 15, 0);
      cpputils_fill_rect(gauge->left + 1 + i * 10, gauge->top, gauge->left + 8 + i * 10, gauge->top + 14, 0x84);
    }
  }
  if (gauge->marker != 0) {
    screen_draw_vline(gauge->left + gauge->marker * 10, gauge->top, gauge->top + 0x11, 0xad);
    screen_draw_vline(gauge->left - 9 + gauge->marker * 10, gauge->top, gauge->top + 0x11, 0xad);
    screen_draw_hline(gauge->top, gauge->left - 9 + gauge->marker * 10, gauge->left + gauge->marker * 10, 0xad);
    screen_draw_hline(gauge->top + 0x11, gauge->left - 9 + gauge->marker * 10, gauge->left + gauge->marker * 10, 0xad);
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
    screen_draw_transparent(gauge->left, gauge->top, gauge->image);
  }
  for (i = gauge->marker; i < 10; i++) {
    cpputils_fill_rect(gauge->left + 2 + i * 12, gauge->top + 2, gauge->left + 10 + i * 12, gauge->top + 0x14, 0x82);
  }
  if (gauge->value != 0) {
    for (i = 0; i < gauge->value; i++) {
      screen_draw_vline(gauge->left + i * 12, gauge->top + 1, gauge->top + 0x16, 0xaf);
      screen_draw_vline(gauge->left + (i + 1) * 12, gauge->top + 1, gauge->top + 0x16, 0xaf);
      screen_draw_hline(gauge->top + 1, gauge->left + i * 12, gauge->left + (i + 1) * 12, 0xaf);
      screen_draw_hline(gauge->top + 0x16, gauge->left + i * 12, gauge->left + (i + 1) * 12, 0xaf);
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
    screen_draw_transparent(gauge->left, gauge->top, gauge->image);
  }
  for (i = gauge->value; i < 10; i++) {
    cpputils_fill_rect(gauge->left + 1 + i * 10, gauge->top + 1, gauge->left + 9 + i * 10, gauge->top + 0x11, 0x84);
    cpputils_fill_rect(gauge->left + 2 + i * 10, gauge->top + 2, gauge->left + 8 + i * 10, gauge->top + 0x10, 0x87);
    cpputils_fill_rect(gauge->left + 3 + i * 10, gauge->top + 3, gauge->left + 7 + i * 10, gauge->top + 0xf, 0x85);
  }
  if (gauge->marker != gauge->value && gauge->marker > 0) {
    i = gauge->marker - 1;
    screen_draw_vline(gauge->left + i * 10, gauge->top + 1, gauge->top + 0x11, 0xad);
    screen_draw_vline(gauge->left + (i + 1) * 10, gauge->top + 1, gauge->top + 0x11, 0xad);
    screen_draw_hline(gauge->top + 1, gauge->left + i * 10, gauge->left + (i + 1) * 10, 0xad);
    screen_draw_hline(gauge->top + 0x12, gauge->left + i * 10, gauge->left + (i + 1) * 10, 0xad);
  }
}

/** @brief Draws a per cent gauge of twenty segments (GAUGE_SEGMENTS): the value behind, the marker's segments in front.
 *  @note DOS VA 0x32116, 374 bytes. */
void gauge_draw_segments(Gauge *gauge)
{
  unsigned i;
  int count;

  cpputils_fill_rect(gauge->left, gauge->top, gauge->left + 0x79, gauge->top + 0x13, 0);
  if (gauge->value != 0) {
    count = gauge->value / 5;
    for (i = 0; i < count; i++) {
      cpputils_fill_rect(gauge->left + i * 6, gauge->top, gauge->left + 6 + i * 6, gauge->top + 0x11, 0xaf);
    }
  }
  count = gauge->marker / 5;
  for (i = 0; i < count; i++) {
    cpputils_fill_rect(gauge->left + 1 + i * 6, gauge->top + 1, gauge->left + 5 + i * 6, gauge->top + 0x10, 0xad);
  }
  if (count < 20) {
    for (i = count; i < 20; i++) {
      cpputils_fill_rect(gauge->left + 1 + i * 6, gauge->top + 1, gauge->left + 5 + i * 6, gauge->top + 0x10, 0x84);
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
  EngineeringUnit *target;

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
    screen_mark_dirty(gauge->left, gauge->top, gauge->left + 0x77, gauge->top + 0x13);
  }
  else if (gauge->flags & GAUGE_WIDE) {
    gauge_draw_wide(gauge);
    screen_mark_dirty(gauge->left, gauge->top, gauge->left + 0x7d, gauge->top + 0x19);
  }
  else if (gauge->flags & GAUGE_TEN) {
    gauge_draw_ten(gauge);
    screen_mark_dirty(gauge->left, gauge->top, gauge->left + 0x65, gauge->top + 0x13);
  }
  else {
    screen_draw_vline(gauge->left - 4, gauge->top, gauge->top + 15, 0xad);
    screen_draw_vline(gauge->left - 3, gauge->top, gauge->top + 15, 0xad);
    if (gauge->flags & GAUGE_ICONS) {
      gauge_draw_icons(gauge);
      screen_mark_dirty(gauge->left, gauge->top, gauge->left + 0x6c, gauge->top + 0x13);
    }
    else {
      screen_draw_transparent(gauge->left, gauge->top, gauge->image);
      full = gauge->value / 5;
      rest = gauge->value % 5;
      if (full < 20) {
        for (i = full + 1; i < 20; i++) {
          cpputils_fill_rect(gauge->left + i * 6, gauge->top, gauge->left + 4 + i * 6, gauge->top + 15, 0x84);
        }
        if (rest >= 0) {
          for (i = rest; i < 5; i++) {
            screen_draw_vline(gauge->left + full * 6 + i, gauge->top, gauge->top + 15, 0x84);
          }
        }
      }
      if (gauge->value == 0) {
        screen_draw_vline(gauge->left - 2, gauge->top, gauge->top + 15, 0);
        screen_draw_vline(gauge->left - 1, gauge->top, gauge->top + 15, 0);
      }
      if (gauge->marker != 0) {
        length = gauge->marker / 100.0;
        length = length * 118.0;
        end = (int)length + gauge->left;
        if (end > gauge->left) {
          for (i = 0; i < 7; i++) {
            screen_draw_hline(gauge->top + i, gauge->left - 2, end, 0xad);
          }
          if (gauge->left + 4 <= end) {
            screen_draw_hline(gauge->top + 6, gauge->left - 2, end - 5, 0xa9);
          }
          if (gauge->left + 3 < end) {
            screen_draw_hline(gauge->top + 6, end - 4, end, 0xad);
          }
          if (gauge->left + 2 < end) {
            screen_draw_hline(gauge->top + 7, end - 3, end, 0xad);
          }
          if (gauge->left + 1 < end) {
            screen_draw_hline(gauge->top + 8, end - 2, end, 0xad);
          }
          if (end > gauge->left) {
            screen_draw_hline(gauge->top + 9, end - 1, end, 0xad);
          }
        }
        screen_draw_vline(end, gauge->top, gauge->top + 10, 0xae);
      }
      if (gauge->flags & GAUGE_TARGET) if (gauge->unit != 0) {
        target = gauge->unit;
        cpputils_fill_rect(gauge->left, gauge->top + 0x13, gauge->left + 4, gauge->top + 0x17, 0xd);
        end = target->stability / 5;
        if (end < 1) {
          end = 1;
        }
        for (i = 1; i <= end; i++) {
          cpputils_fill_rect(gauge->left + i * 6, gauge->top + 0x13, gauge->left + 4 + i * 6, gauge->top + 0x17, 0x23);
        }
        for (i = end; i < 20; i++) {
          cpputils_fill_rect(gauge->left + i * 6, gauge->top + 0x13, gauge->left + 4 + i * 6, gauge->top + 0x17, 0x10);
        }
        screen_mark_dirty(gauge->left, gauge->top + 0x13, gauge->left + 0x77, gauge->top + 0x1a);
      }
      screen_mark_dirty(gauge->left, gauge->top, gauge->left + 0x77, gauge->top + 0x11);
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
      memcpy(out, g_health_row_empty, HEALTH_ROWS_BYTES);
      out += HEALTH_ROWS_BYTES;
    }
    else if (percent > stunned) {
      memcpy(out, g_health_row_ok, HEALTH_ROWS_BYTES);
      out += HEALTH_ROWS_BYTES;
    }
    else {
      memcpy(out, g_health_row_stunned, HEALTH_ROWS_BYTES);
      out += HEALTH_ROWS_BYTES;
    }
  }
  screen_draw_image(x, y, &bar);
  screen_mark_dirty(x, y, x + 4, y + 49);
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
  person = object_find(g_away_person);
  if (person == 0) {
    mono_print("%s\n", "current person not set!");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\objects\\awayteam.cpp", 0x135);
    sttng_fatal_error(0, "current person not set!", config_error_exit_code());
  }
  node = lists_find_node(g_vmstate->awayTeam, person);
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
    } while (!((person->flags.packed & 0x20) && (person->phaser->health > person->phaser->stun_health || node == start)));
    g_vmstate->selectedId = person->id;
    g_vmstate->selected = person;
    g_away_person = person->id;
  }
  if (g_away_person_sprite != 0) {
    delete g_away_person_sprite;
  }
  g_away_person_sprite = new ("..\\objects\\awayteam.cpp", 0x165) Sprite(newwins_icon_file(g_away_person), 0);
  g_away_person_sprite->set_animation(1);
  g_away_person_sprite->place_at(0x4b, 0x1dc, 0);
  int health = person->phaser->health;
  if (health < 0) {
    health = 0;
  }
  if (g_away_images == 0 || person == 0) {
    return;
  }
  awayteam_draw_health_bar(g_away_person_window->rect.left + 100, g_away_person_window->rect.top + 0x1a,
                 health * 100 / person->phaser->max_health, person->phaser->stun_health * 100 / person->phaser->max_health);
}

/** @brief Says the stock line for an action that did nothing ("I can't do that").
 *  @param result  what object_perform_action returned
 *  @param action  the action tried
 *  @note DOS VA 0x371f5, 110 bytes. */
void awayteam_say_fail_line(int result, int action)
{
  int unused;
  void *line;

  g_replay_recording = 0;
  line = lib3d_stock_fail_line(action, g_away_person, result);
  if (line != 0) {
    talk_dispatch_line(g_vmstate->world, g_vmstate->teamLead, (byte *)g_away_person, (char *)line, -1, -1, -1);
  }
  g_replay_recording = 1;
}

/** @brief The away screen's per-frame work on the crew: raises the action squares someone walked onto, moves on from a crew
 *         member who left or fell, and lets the wounded and the stunned recover one point every 15 seconds.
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

  for (index = 0; (node = lists_nth(g_vmstate->awayTeam, index)) != 0; ++index) {
    walker = (Object *)node->data;
    if (walker->region == -1) {
      awaycurs_depth_scale_at(2, walker->x, walker->y, &walker->region, 0);
      if (walker->region != -1) {
        for (entry = (ListNode *)g_vmstate->lists[L_ACTION_SQUARES]; entry != 0; entry = entry->next) {
          square = (Object *)entry->data;
          if (walker->region == square->region && walker->sprite->has_path()) {
            if (walker->sprite != 0) {
              walker->sprite->pause_walk();
            }
            g_vmstate->selectedId = walker->id;
            g_vmstate->selected = walker;
            object_perform_action(square, 0, walker->id, -1, -1, -1);
            if (g_vmstate->flag0) {
              break;
            }
            if (walker->sprite != 0) {
              walker->sprite->stop_walk();
            }
          }
        }
      }
    }
  }
  if (!(g_vmstate->selected->flags.packed & 0x20) || g_vmstate->selected->screen != g_vmstate->screen) {
    awayteam_current_person_set(1);
  }
  if (g_vmstate->selected == 0 || !(g_vmstate->selected->phaser->health > g_vmstate->selected->phaser->stun_health)) {
    awayteam_current_person_set(1);
  }
  heal_time = g_game_clock - SECONDS(15);
  entry = (ListNode *)g_vmstate->awayTeam;
  while (entry != 0) {
    person = (Object *)entry->data;
    if (person->phaser->health <= person->phaser->stun_health) {
      if (person->phaser->health >= 0) {
        person->state = 2;
        if ((int)person->phaser->deadline_1c < heal_time) {
          person->phaser->health++;
          person->phaser->deadline_20 = person->phaser->deadline_1c = g_game_clock;
          if (person->phaser->health > person->phaser->stun_health) {
            person->phaser->stunned = 0;
          }
        }
      }
      else {
        person->state = 3;
      }
    }
    else if (person->phaser->health < person->phaser->max_health) {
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
      if (person->phaser != 0 && person->phaser->health <= person->phaser->stun_health) {
        if ((int)person->phaser->deadline_1c < heal_time && person->phaser->health > 0) {
          person->phaser->health++;
          person->phaser->deadline_20 = person->phaser->deadline_1c = g_game_clock;
          if (person->phaser->health > person->phaser->stun_health && person->screen == g_vmstate->screen) {
            entry = entry->next;
            person->move_with_result(1);
            person->state = 1;
            continue;
          }
          person->diff_record_phaser();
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
      sprite = object->sprite;
      if (!(sprite->flags & 0x200)) {
        if (object->universeX != -1 && object->universeY != -1) {
          left = object->universeX;
          top = object->universeY;
          right = object->width + left - 1;
          bottom = object->height + top - 1;
        }
        else {
          left = sprite->rect.left;
          top = sprite->rect.top;
          right = sprite->rect.right;
          bottom = sprite->rect.bottom;
        }
        if (click->x <= right && click->x >= left && click->y <= bottom && click->y >= top) {
          if (best == 0 || sprite->get_layer() < best->sprite->get_layer()) {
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
  lists[0] = g_vmstate->lists[L_ON_SCREEN];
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
          else if (object->sprite->get_layer() < best->sprite->get_layer()) {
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
 *  @note DOS VA 0x378c4, 326 bytes.
 *  @note Looks out of place in this file, but its address is among this module's functions, so the original compiled it here. [asm] */
void Object::describe_use(Object *target)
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
  if (this->talk[98] == '-') {
    end = &this->talk[97];
    while (*end != '-') {
      end--;
    }
    start = end - 1;
    while (*start != '-') {
      start--;
    }
    if (this->talk > end || this->talk > start) {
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
    crt_sprintf(g_away_status_buffer, "%s %s %s %s", verb, this->name, preposition, target->name);
  }
  else {
    crt_sprintf(g_away_status_buffer, "%s %s", verb, this->name);
  }
}

/** @brief Mouse over an inventory slot: describes the tool in the status line.
 *  @note DOS VA 0x37a0a, 346 bytes. */
int awayteam_inventory_hover(NewwinsWindow *window, WinHandler *handler, WinInput *input)
{
  Object *object;
  Object *held;
  int slot;

  slot = g_away_first_item + handler->arg;
  if (slot < g_away_items_used && &g_away_items[slot] != g_away_selected_item) {
    object = object_find(g_away_items[slot].id);
    switch (g_away_verb) {
    case VERB_USE:
      if (g_away_selected_item != 0) {
        if (g_away_selected_item->id > LAST_CREW_ID) {
          held = object_find(g_away_selected_item->id);
          awaycurs_select_cursor(g_away_verb, 1);
          held->describe_use(object);
          g_away_status_text = g_away_status_buffer;
          g_away_status_window->flags |= WIN_REDRAW;
        }
        break;
      }
    case VERB_LOOK:
      awaycurs_select_cursor(g_away_verb, 1);
      crt_sprintf(g_away_status_buffer, "%s %s", g_away_verb_names[g_away_verb], object->name);
      g_away_status_text = g_away_status_buffer;
      g_away_status_window->flags |= WIN_REDRAW;
      break;
    }
  }
  else {
    awaycurs_select_cursor(g_away_verb, 0);
  }
  return EVENT_PASS_ON;
}

/** @brief Mouse over the picture: chooses the cursor and describes the object under it in the status line.
 *  @note DOS VA 0x37b64, 613 bytes. */
int awayteam_screen_hover(NewwinsWindow *window, WinHandler *handler, WinInput *input)
{
  Object *object;
  WinInput *mouse = input;

  if (mouse->y > 399) {
    return EVENT_PASS_ON;
  }
  object = awayteam_pick_object(mouse);
  if (object == 0 || object->walkType == 2 || object->walkType == 3) {
    g_away_status_buffer[0] = 0;
    g_away_status_text = 0;
    g_away_status_window->flags |= WIN_REDRAW;
    g_away_hover_id = -1;
    if (g_away_verb == VERB_WALK) {
      awaycurs_select_cursor(g_away_verb, awaycurs_depth_scale_at(0, mouse->x, mouse->y, 0, 0));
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
        Object *held = object_find(g_away_selected_item->id);
        held->describe_use(object);
      }
      else if (g_away_dragging && g_vmstate->teamLead != 0 && g_vmstate->teamLead != object) {
        if (strlen(object->name)) {
          g_vmstate->teamLead->describe_use(object);
        }
      }
      else if (strlen(object->name)) {
        if (g_away_verb != VERB_USE) {
          crt_sprintf(g_away_status_buffer, "%s %s", g_away_verb_names[g_away_verb], object->name);
        }
        else if (object->id > LAST_CREW_ID) {
          object->describe_use(0);
        }
      }
      g_away_status_text = g_away_status_buffer;
      g_away_status_window->flags |= WIN_REDRAW;
    }
    exit_cursor = 0;
    if (object->exitFlags > 0) {
      exit_cursor |= g_away_verb == VERB_WALK && object->exit_bits.walkable;
    }
    if (exit_cursor) {
      awaycurs_select_cursor(object->exitCursor + 8, 0);
    }
    else {
      awaycurs_select_cursor(g_away_verb, 1);
    }
  }
  return EVENT_PASS_ON;
}

/** @brief Mouse moved over the picture while a button is down: more than 15 pixels from the press the object under it is
 *         picked up as the cursor, to be used on another.
 *  @note DOS VA 0x37dc9, 458 bytes. */
int awayteam_screen_drag(NewwinsWindow *window, WinHandler *handler, WinInput *input)
{
  WinInput *mouse = input;

  if (g_vmstate->selected == 0 || !(g_vmstate->selected->phaser->health > g_vmstate->selected->phaser->stun_health)) {
    return EVENT_PASS_ON;
  }
  if (g_away_drag_x != -1 && !g_away_dragging) {
    if (abs(g_away_drag_x - mouse->x) > 15 || abs(g_away_drag_y - mouse->y) > 15) {
      Object *object = g_vmstate->teamLead;
      if (object != 0 && object->id > LAST_CREW_ID) {
        int id = object->id;
        char *icon_name = newwins_icon_file(id);
        if (strcmp(icon_name, "deficon.spr") != 0) {
          Sprite *icon = new ("..\\objects\\awayteam.cpp", 0x37b) Sprite(newwins_icon_file(id), 0);
          icon->step_script();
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
  return EVENT_DONE;
}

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
  int result;
  const AwayActionPoint *click;
  unsigned int action_result;
  Object *picked;
  int target_id;
};

extern short g_away_drag_x; /* DOS 0x20fd9c */
extern short g_away_drag_y; /* DOS 0x20fd9e */


/** @brief The left button in the picture, or a tool picked in the inventory: performs the current verb on what is there.
 *         USE waits for the release, so that one object can be dragged onto another.
 *  @param handler  0 when called for an inventory tool; input is then its Object
 *  @param input    the mouse (WinInput)
 *  @note DOS VA 0x37f93, 2325 bytes. */
int awayteam_handle_action_event(NewwinsWindow *window, WinHandler *handler, WinInput *input)
{
  WinInput *mouse = input;
  unsigned result;
  Object *picked;
  int target_id = -1;

  if (g_vmstate->selected == 0 || !(g_vmstate->selected->phaser->health > g_vmstate->selected->phaser->stun_health)) {
    return EVENT_PASS_ON;
  }
  if (handler != 0 && handler->event == WIN_RELEASE) {
    if (g_away_verb == VERB_USE && g_away_click_lock == 0) {
      if (g_away_drag_x == -1) {
        if (mouse->y > 399) {
          return EVENT_PASS_ON;
        }
        if (g_vmstate->teamLead == 0) {
          return EVENT_DONE;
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
            g_vmstate->selected->queue_op(2);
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
              g_vmstate->selected->queue_op(2);
              g_vmstate->selectedId = g_away_person;
              g_vmstate->selected = object_find(g_away_person);
              result = object_perform_action(g_vmstate->teamLead, 0, g_away_person, target_id, mouse->x, mouse->y);
              if (g_away_selected_item != 0) {
                if (g_away_selected_item->id == TOOL_TRICORDER && !(result & 0x8000)) {
                  result |= 0x100000;
                  if (g_away_tricorder_sound == 0) {
                    g_away_tricorder_sound = sound_load_sample("tricordr.rac", 0, 0);
                  }
                  if (!sound_is_playing((DosSample *)g_away_tricorder_sound)) {
                    sound_play((DosSample *)g_away_tricorder_sound, sound_get_volume());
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
    return EVENT_DONE;
  }
  if (handler == 0) {
    picked = (Object *)input;
  }
  else {
    WinInput *press = input;
    if (press->y > 399) {
      return EVENT_PASS_ON;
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
        g_vmstate->selected->queue_op(2);
        g_vmstate->selectedId = g_away_person;
        g_vmstate->selected = object_find(g_away_person);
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
        g_vmstate->selected->queue_op(2);
        g_vmstate->selectedId = g_away_person;
        g_vmstate->selected = object_find(g_away_person);
        result = object_perform_action(picked, 0, g_away_person, tool_id, mouse->x, mouse->y);
        if (result != 0) {
          awayteam_say_fail_line(result, 0);
        }
      }
      break;
    case VERB_LOOK:
      g_vmstate->selected->queue_op(2);
      if (g_vmstate->startup.argument_20 && g_vmstate->teamLead->walkType == 2) {
        g_vmstate->selectedId = g_away_person;
        g_vmstate->selected = object_find(g_away_person);
        object_perform_action(g_vmstate->teamLead, 0, g_away_person, -1, mouse->x, mouse->y);
      }
      else {
        g_vmstate->selectedId = g_away_person;
        g_vmstate->selected = object_find(g_away_person);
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
        g_vmstate->selected->queue_op(2);
        g_vmstate->selectedId = g_away_person;
        g_vmstate->selected = object_find(g_away_person);
        result = object_perform_action(picked, 0, g_away_person, g_away_selected_item->id, mouse->x, mouse->y);
        if (g_away_selected_item != 0) {
          if (g_away_selected_item->id == TOOL_TRICORDER && !(result & 0x8000)) {
            result |= 0x100000;
            if (g_away_tricorder_sound == 0) {
              g_away_tricorder_sound = sound_load_sample("tricordr.rac", 0, 0);
            }
            if (!sound_is_playing((DosSample *)g_away_tricorder_sound)) {
              sound_play((DosSample *)g_away_tricorder_sound, sound_get_volume());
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
      g_vmstate->selected->queue_op(2);
      g_vmstate->selectedId = g_away_person;
      g_vmstate->selected = object_find(g_away_person);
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
        g_vmstate->selected->queue_op(2);
        g_vmstate->selectedId = g_away_person;
        g_vmstate->selected = object_find(g_away_person);
        result = object_perform_action(picked, 4, g_away_person, -1, mouse->x, mouse->y);
        if (result != 0) {
          awayteam_say_fail_line(result, 4);
        }
      }
    }
  }
  return EVENT_DONE;
}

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
  return EVENT_PASS_ON;
}

/** @brief Mouse on the phaser panel: moves the slider and sets the phaser (0 off, 1 low, 2 medium, 3 high).
 *  @param input  the mouse, or 0 to put the slider back at the current row
 *  @note DOS VA 0x38a00, 340 bytes. */
int awayteam_phaser_slide(NewwinsWindow *window, WinHandler *handler, WinInput *input)
{
  WinInput *mouse = input;

  if (g_away_phaser_slider == 0) {
    return EVENT_PASS_ON;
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
      g_vmstate->phaserSetting = 0;
    }
    else if (g_away_phaser_row < 8) {
      g_vmstate->phaserSetting = 1;
      g_away_status_text = "Phaser on low setting";
    }
    else if (g_away_phaser_row < 12) {
      g_vmstate->phaserSetting = 2;
      g_away_status_text = "Phaser on medium setting";
    }
    else {
      g_vmstate->phaserSetting = 3;
      g_away_status_text = "Phaser on high setting";
    }
    g_away_status_window->flags |= WIN_REDRAW;
  }
  return EVENT_PASS_ON;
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
    return EVENT_DONE;
  }
  if (!g_sound_enabled) {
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
    return EVENT_PASS_ON;
  }
  if (g_away_combadge_sound == 0) {
    g_away_combadge_sound = sound_load_sample("combadge.rac", 0, 0);
  }
  sound_play((DosSample *)g_away_combadge_sound, sound_get_volume());
  {
  QuestionWindow *question = new ("..\\objects\\awayteam.cpp", 0x553)
      QuestionWindow(0x140, 200, "Do you wish to contact the ship?", g_away_contact_answers, TOOL_COMMBADGE, 0);
  answer = newwins_run_window_events((NewwinsWindow *)question, 1);
  delete question;
  }
  if (answer == 0) {
    Object *badge = object_find(TOOL_COMMBADGE);
    g_vmstate->selectedId = g_away_person;
    g_vmstate->selected = object_find(g_away_person);
    object_perform_action(badge, 0, g_away_person, -1, -1, -1);
    return 0;
  }
  return EVENT_DONE;
}

/** @brief Draws the four verb buttons, the current one lit.
 *  @note DOS VA 0x38d5e, 218 bytes. */
int awayteam_draw_verbs(NewwinsWindow *window, WinHandler *handler, WinInput *input)
{
  int verb;

  for (verb = 0; verb < 4; ++verb) {
    screen_draw_image(g_away_verb_buttons[verb].window->rect.left, g_away_verb_buttons[verb].window->rect.top,
                   g_away_verb == verb ? g_away_verb_buttons[verb].selected_image : g_away_verb_buttons[verb].image);

    screen_mark_dirty(g_away_verb_buttons[verb].window->rect.left, g_away_verb_buttons[verb].window->rect.top,
                                g_away_verb_buttons[verb].window->rect.right, g_away_verb_buttons[verb].window->rect.bottom);
  }
  return EVENT_PASS_ON;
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
  return EVENT_DONE;
}

/** @brief Mouse enters (handler->arg 0) or leaves (1) the phaser panel: switches the cursor.
 *  @note DOS VA 0x38f7b, 66 bytes. */
int awayteam_phaser_hover(NewwinsWindow *window, WinHandler *handler, WinInput *input)
{
  WinInput *unused = input;

  if (handler->arg == 0) {
    awaycurs_cursor_stack(1);
  }
  else {
    awaycurs_cursor_stack(0);
  }
  return EVENT_PASS_ON;
}

/** @brief Keys and the right mouse button.  L, W, T and U choose the verb, the right button steps through them, Space goes to
 *         the next crew member, Esc opens the menu, Backspace repeats the last voices.
 *  @note DOS VA 0x38fbd, 654 bytes. */
int awayteam_key(NewwinsWindow *window, WinHandler *handler, WinInput *input)
{
  unsigned key;
  int result = -2;

  if (g_away_screen_window->flags & 0x800) {
    return result;
  }
  if (handler->event == WIN_KEY) {
    WinInput *press = input;
    key = press->key;
    if (g_ctype_table[(unsigned char)(key + 1)] & 0xe0) {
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
  case CHAR_ESC:
    result = awayteam_open_admin_menu(0, 0, 0);
    return result;
  case CHAR_BACKSPACE:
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

/** @brief Click on an inventory slot (handler->arg): event 3 takes the tool in hand or puts it back (LOOK describes it, and
 *         opens the tricorder); event 4, a release, uses it on the current crew member.
 *  @note DOS VA 0x3928c, 834 bytes. */
int awayteam_inventory_click(NewwinsWindow *window, WinHandler *handler, WinInput *input)
{
  WinInput *mouse = input;

  g_away_drag_x = -1;
  g_away_drag_y = -1;
  g_away_use_started = 0;
  g_away_dragging = 0;
  if (g_vmstate->selected == 0 || !(g_vmstate->selected->phaser->health > g_vmstate->selected->phaser->stun_health)) {
    return EVENT_PASS_ON;
  }
  switch (handler->event) {
  case WIN_PRESS:
    if (handler->arg < g_away_items_used) {
      Sprite *icon = g_away_items[g_away_first_item + handler->arg].sprite;
      if (icon->get_flags() & 1) {
        if (g_away_selected_item == 0 && g_away_verb == VERB_LOOK && g_away_items[g_away_first_item + handler->arg].id == TOOL_TRICORDER) {
          tricord_run(g_vmstate->world, 0x8000);
        }
        else if ((g_away_selected_item != 0 && g_away_verb == VERB_USE) || g_away_verb == VERB_LOOK) {
          awayteam_handle_action_event(0, 0, (WinInput *)object_find(g_away_items[g_away_first_item + handler->arg].id));
        }
        else {
          for (int i = g_away_first_item; i < g_away_items_used && g_away_first_item + 5 > i; ++i) {
            if (!((g_away_items[i].sprite)->get_flags() & 1)) {
              g_away_items[i].sprite->show_sprite();
            }
          }
          icon->hide_sprite();
          newwins_run_window_events(&g_main_window, RUN_ONCE_SPRITES_4);
          g_away_selected_item = &g_away_items[g_away_first_item + handler->arg];
          awaycurs_install_cursor(g_away_selected_item->sprite, g_away_selected_item->id);
          g_away_verb = VERB_USE;
          awayteam_draw_verbs(0, 0, 0);
          g_vmstate->teamLead = object_find(g_away_selected_item->id);
        }
      }
      else {
        icon->show_sprite();
        awaycurs_install_cursor(0, -1);
        g_away_selected_item = 0;
      }
      g_away_item_windows[handler->arg]->flags |= WIN_REDRAW;
    }
    break;
  case WIN_RELEASE:
    if (handler->arg < g_away_items_used) {
      Sprite *icon = g_away_items[g_away_first_item + handler->arg].sprite;
      if (!(icon->get_flags() & 1)) {
        Object *target = object_find(g_away_items[g_away_first_item + handler->arg].id);
        g_vmstate->selectedId = g_away_person;
        g_vmstate->selected = object_find(g_away_person);
        object_perform_action(target, 0, g_away_person, -1, mouse->x, mouse->y);
      }
    }
    break;
  }
  return EVENT_DONE;
}

/** @brief Shows the tools one slot earlier.
 *  @note DOS VA 0x395ce, 69 bytes. */
int awayteam_inventory_scroll_up(void)
{
  if (g_away_first_item > 0) {
    sound_play((DosSample *)g_sound_button, sound_get_volume());
    g_away_first_item--;
    awayteam_redraw_inventory();
  }
  return EVENT_DONE;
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
      icon->hide_sprite();
    }
    else if (i - g_away_first_item == handler->arg) {
      screen_draw_image(window->rect.left, window->rect.top, resmgr_entry_ptr(g_away_images, 0xc));
      if (icon != 0) {
        icon->place_at((window->rect.right - window->rect.left) / 2 + window->rect.left, window->rect.bottom + 1, 0);
        if (&g_away_items[i] != g_away_selected_item) {
          icon->show_sprite();
        }
        icon->set_layer(window->get_layer() - 1);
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
  return EVENT_PASS_ON;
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
    items = (AwayItem *)util_alloc_zeroed_array(size_t((g_away_items_used + 10) * sizeof(AwayItem)), "..\\objects\\awayteam.cpp", 0x6b9);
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
      handler.callback = awayteam_phaser_hover;
      g_away_phaser_panel->add_item(&handler);
      handler.event = WIN_LEAVE;
      handler.arg = 1;
      handler.callback = awayteam_phaser_hover;
      g_away_phaser_panel->add_item(&handler);
      handler.event = WIN_PRESS;
      handler.arg = 0;
      handler.callback = awayteam_phaser_slide;
      g_away_phaser_panel->add_item(&handler);
      handler.event = WIN_DRAG;
      handler.arg = 0;
      handler.callback = awayteam_phaser_slide;
      g_away_phaser_panel->add_item(&handler);
      g_away_phaser_slider = new ("..\\objects\\awayteam.cpp", 0x6d5) NewwinsWindow(g_away_phaser_panel, 2, 2, 0x12, 0x15, 1);
      g_away_phaser_slider->flags |= 0x10;
      handler.event = WIN_DRAW;
      handler.arg = 0;
      handler.callback = awayteam_draw_phaser_slider;
      g_away_phaser_slider->add_item(&handler);
    }
  }
  items[g_away_items_used].id = id;
  items[g_away_items_used].unused_04 = 0;
  icon = new ("..\\objects\\awayteam.cpp", 0x6dd) Sprite(newwins_icon_file(id), 0);
  items[g_away_items_used].sprite = icon;
  icon->hide_sprite();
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
        newwins_run_window_events(g_away_phaser_panel, RUN_PLACE_WINDOWS);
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
  handler.callback = awayteam_screen_hover;
  screen->add_item(&handler);
  handler.event = WIN_RELEASE;
  handler.arg = 0;
  handler.callback = awayteam_handle_action_event;
  screen->add_item(&handler);
  handler.event = WIN_PRESS;
  handler.arg = 0;
  handler.callback = awayteam_handle_action_event;
  screen->add_item(&handler);
  handler.event = WIN_RIGHT_PRESS;
  handler.arg = 0xff;
  handler.callback = awayteam_key;
  screen->add_item(&handler);
  handler.event = WIN_KEY;
  handler.arg = 0;
  handler.callback = awayteam_key;
  screen->add_item(&handler);
  handler.event = WIN_DRAG;
  handler.arg = 0;
  handler.callback = awayteam_screen_drag;
  screen->add_item(&handler);
  g_away_person_window = new ("..\\objects\\awayteam.cpp", 0x734) NewwinsWindow(screen, 0, 400, 639, 479, 0);
  screen_draw_image(g_away_person_window->inner.left, g_away_person_window->inner.top, resmgr_entry_ptr(g_away_images, 0));
  window = (NewwinsWindow *)new ("..\\objects\\awayteam.cpp", 0x738) NewwinsButton(screen, 0, 0x1a5, 0x2d, 0x1df,
      (long)resmgr_entry_ptr(g_away_images, 1), (long)resmgr_entry_ptr(g_away_images, 2), (long)resmgr_entry_ptr(g_away_images, 1), awayteam_open_admin_menu);
  g_away_small_window = new ("..\\objects\\awayteam.cpp", 0x73f) NewwinsWindow(screen, 0x32, 0x1aa, 0x62, 0x1dd, 0);
  g_away_small_window->rect = g_away_small_window->inner;
  handler.event = WIN_PRESS;
  handler.arg = 0;
  handler.callback = awayteam_next_person;
  g_away_small_window->add_item(&handler);
  g_away_verb_buttons[VERB_LOOK].window = new ("..\\objects\\awayteam.cpp", 0x745) NewwinsWindow(screen, 0x6c, 0x1a8, 0x93, 0x1c2, 0);
  g_away_verb_buttons[VERB_LOOK].image = resmgr_entry_ptr(g_away_images, 0xd);
  g_away_verb_buttons[VERB_LOOK].selected_image = resmgr_entry_ptr(g_away_images, 0xe);
  handler.event = WIN_PRESS;
  handler.arg = VERB_LOOK;
  handler.callback = awayteam_verb_click;
  g_away_verb_buttons[VERB_LOOK].window->add_item(&handler);
  handler.event = WIN_DRAW;
  handler.arg = VERB_LOOK;
  handler.callback = awayteam_draw_verbs;
  g_away_verb_buttons[VERB_LOOK].window->add_item(&handler);
  g_away_verb_buttons[VERB_TALK].window = new ("..\\objects\\awayteam.cpp", 0x74c) NewwinsWindow(screen, 0x6c, 0x1c3, 0x93, 0x1dc, 0);
  g_away_verb_buttons[VERB_TALK].image = resmgr_entry_ptr(g_away_images, 0x11);
  g_away_verb_buttons[VERB_TALK].selected_image = resmgr_entry_ptr(g_away_images, 0x12);
  handler.event = WIN_PRESS;
  handler.arg = VERB_TALK;
  handler.callback = awayteam_verb_click;
  g_away_verb_buttons[VERB_TALK].window->add_item(&handler);
  handler.event = WIN_DRAW;
  handler.arg = VERB_TALK;
  handler.callback = awayteam_draw_verbs;
  g_away_verb_buttons[VERB_TALK].window->add_item(&handler);
  g_away_verb_buttons[VERB_USE].window = new ("..\\objects\\awayteam.cpp", 0x753) NewwinsWindow(screen, 0x94, 0x1a8, 0xbc, 0x1c2, 0);
  g_away_verb_buttons[VERB_USE].image = resmgr_entry_ptr(g_away_images, 0x13);
  g_away_verb_buttons[VERB_USE].selected_image = resmgr_entry_ptr(g_away_images, 0x14);
  handler.event = WIN_PRESS;
  handler.arg = VERB_USE;
  handler.callback = awayteam_verb_click;
  g_away_verb_buttons[VERB_USE].window->add_item(&handler);
  handler.event = WIN_DRAW;
  handler.arg = VERB_USE;
  handler.callback = awayteam_draw_verbs;
  g_away_verb_buttons[VERB_USE].window->add_item(&handler);
  g_away_verb_buttons[VERB_WALK].window = new ("..\\objects\\awayteam.cpp", 0x75a) NewwinsWindow(screen, 0x94, 0x1c3, 0xbc, 0x1dc, 0);
  g_away_verb_buttons[VERB_WALK].image = resmgr_entry_ptr(g_away_images, 0xf);
  g_away_verb_buttons[VERB_WALK].selected_image = resmgr_entry_ptr(g_away_images, 0x10);
  handler.event = WIN_PRESS;
  handler.arg = VERB_WALK;
  handler.callback = awayteam_verb_click;
  g_away_verb_buttons[VERB_WALK].window->add_item(&handler);
  handler.event = WIN_DRAW;
  handler.arg = VERB_WALK;
  handler.callback = awayteam_draw_verbs;
  g_away_verb_buttons[VERB_WALK].window->add_item(&handler);
  window = new ("..\\objects\\awayteam.cpp", 0x762) NewwinsWindow(screen, 0xbf, 0x1ab, 0xe7, 0x1da, 0);
  handler.event = WIN_PRESS;
  handler.arg = 0;
  handler.callback = awayteam_contact_ship;
  window->add_item(&handler);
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
    handler.callback = awayteam_inventory_click;
    g_away_item_windows[i]->add_item(&handler);
    handler.event = WIN_RELEASE;
    handler.arg = i;
    handler.callback = awayteam_inventory_click;
    g_away_item_windows[i]->add_item(&handler);
    handler.event = WIN_DRAW;
    handler.arg = i;
    handler.callback = awayteam_draw_inventory_slot;
    g_away_item_windows[i]->add_item(&handler);
    handler.event = WIN_ENTER;
    handler.arg = i;
    handler.callback = awayteam_inventory_hover;
    g_away_item_windows[i]->add_item(&handler);
    handler.event = WIN_LEAVE;
    handler.arg = 0;
    handler.callback = 0;
    g_away_item_windows[i]->add_item(&handler);
  }
  window = new ("..\\objects\\awayteam.cpp", 0x776) NewwinsWindow(screen, g_away_person_window->inner.left, g_away_person_window->inner.top,
      g_away_item_windows[0]->inner.left - 1, g_screen_height - 1, 0);
  handler.event = WIN_ENTER;
  handler.arg = 0;
  handler.callback = awayteam_phaser_hover;
  window->add_item(&handler);
  handler.event = WIN_LEAVE;
  handler.arg = 1;
  handler.callback = awayteam_phaser_hover;
  window->add_item(&handler);
  g_away_scroll_up = (NewwinsWindow *)new ("..\\objects\\awayteam.cpp", 0x77d) NewwinsButton(screen, 0x19d, 0x1ab, 0x1b5, 0x1db,
      (long)resmgr_entry_ptr(g_away_images, 9), (long)resmgr_entry_ptr(g_away_images, 10), (long)resmgr_entry_ptr(g_away_images, 11), awayteam_inventory_scroll_up);
  g_away_scroll_down = (NewwinsWindow *)new ("..\\objects\\awayteam.cpp", 0x782) NewwinsButton(screen, 0x1b6, 0x1ab, 0x1ce, 0x1db,
      (long)resmgr_entry_ptr(g_away_images, 6), (long)resmgr_entry_ptr(g_away_images, 7), (long)resmgr_entry_ptr(g_away_images, 8), awayteam_inventory_scroll_down);
  g_away_phaser_slider = 0;
  g_away_phaser_panel = new ("..\\objects\\awayteam.cpp", 0x789) NewwinsWindow(screen, 0x19a, 0x191, 0x27f, 0x1a4, 0);
  for (i = 0; i < g_away_items_used; ++i) {
    if (g_away_items[i].id == TOOL_PHASER) {
      handler.event = WIN_ENTER;
      handler.arg = 0;
      handler.callback = awayteam_phaser_hover;
      g_away_phaser_panel->add_item(&handler);
      handler.event = WIN_LEAVE;
      handler.arg = 1;
      handler.callback = awayteam_phaser_hover;
      g_away_phaser_panel->add_item(&handler);
      handler.event = WIN_PRESS;
      handler.arg = 0;
      handler.callback = awayteam_phaser_slide;
      g_away_phaser_panel->add_item(&handler);
      handler.event = WIN_DRAG;
      handler.arg = 0;
      handler.callback = awayteam_phaser_slide;
      g_away_phaser_panel->add_item(&handler);
      g_away_phaser_slider = new ("..\\objects\\awayteam.cpp", 0x794) NewwinsWindow(g_away_phaser_panel, 2, 2, 0x12, 0x15, 1);
      g_away_phaser_slider->flags |= 0x10;
      handler.event = WIN_DRAW;
      handler.arg = 0;
      handler.callback = awayteam_draw_phaser_slider;
      g_away_phaser_slider->add_item(&handler);
      break;
    }
  }
  if (g_away_phaser_slider == 0) {
    screen_draw_image(g_away_phaser_panel->inner.left + 1, g_away_phaser_panel->inner.top, resmgr_entry_ptr(g_away_images, 0x16));
  }
  g_away_status_window = new ("..\\objects\\awayteam.cpp", 0x79e) NewwinsWindow(screen, 0, 0x192, 0x199, 0x1a2, 0);
  handler.event = WIN_DRAW;
  handler.arg = (long)&g_away_status_text;
  handler.callback = awayteam_draw_status_line;
  g_away_status_window->add_item(&handler);
}

/** @brief The hidden window's poll event, run every turn of the event loop: crew, script queue, object timers and idle chatter.
 *  @return a code that ends the loop when the team has left for the ship (world 0 or 0x5f), else -1
 *  @note DOS VA 0x3b06d, 210 bytes. */
int awayteam_world_tick(NewwinsWindow *window, WinHandler *handler, WinInput *input)
{
  WinInput *event = input;

  awayteam_ambience_tick();
  awayteam_update_crew();
  if (g_away_in_world_tick == 0) {
    g_away_in_world_tick = 1;
    if (event->key != 1) {
      if (object_queue_nonempty()) {
        ((Object *)0)->queue_op(1);
      }
      if (!g_vmstate->flag0) {
        object_timer_tick();
      }
      if (!g_vmstate->flag0) {
        if (g_vmstate->hintLevel == 0) {
          awaycurs_idle_chatter();
        }
      }
    }
    g_away_in_world_tick = 0;
  }
  if (g_vmstate->world == 0 || g_vmstate->world == WORLD_ENTERPRISE) {
    if (g_vmstate->screen == 0xfe) {
      return g_vmstate->nextEntrance << 8 | 0xfe;
    }
    return 0;
  }
  return EVENT_PASS_ON;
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
    screen_mark_dirty(0, 0, g_screen_width - 1, g_screen_height - 1);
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
    mouse_poll((MousePollState *)&mouse);
    awayteam_screen_hover(g_away_person_window, 0, &mouse);
  }
  if (g_away_debug_menu == 0 && g_mono_screen_raw != 0) {
    g_away_debug_menu = (int)(mono_menu_add("Debug", 0, 0x0));
    g_away_polys_label = (MonoMenu *)mono_menu_add("Toggle Polys   OFF", awayteam_toggle_polys_on, (MonoMenu *)g_away_debug_menu);
    g_away_objs_label = (MonoMenu *)mono_menu_add("Toggle Objs    OFF", awayteam_toggle_objs_on, (MonoMenu *)g_away_debug_menu);
    g_away_bitmaps_label = (MonoMenu *)mono_menu_add("Toggle Bitmaps OFF", awayteam_toggle_bitmaps_on, (MonoMenu *)g_away_debug_menu);
    mono_menubar_draw();
  }
  newwins_run_window_events(&g_main_window, RUN_PLACE_WINDOWS);
  screen_mark_dirty(0, 0, g_screen_width - 1, g_screen_height - 1);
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
  case WORLD_ALLANOR:
    switch (room) {   /* plain numbers: the rooms of this world (its screen numbers) */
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
  case WORLD_MORASSIA:
    switch (room) {   /* plain numbers: the rooms of this world (its screen numbers) */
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
  case WORLD_MERTENS:
    switch (room) {   /* plain numbers: the rooms of this world (its screen numbers) */
    case 2:
    case 3:
    case 4:
      sounds_load_ambient_track("lbbigfar.rac", 1, 0x3160, 0x3fff);
      return;
    case 6: {
      int probe_active;  /**< Selects the activated probe-room ambience. */
      Object *probe = object_find(0x40603);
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
  case WORLD_FRIGIS:
    switch (room) {   /* plain numbers: the rooms of this world (its screen numbers) */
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
  case WORLD_UNITY_DEVICE:
    switch (room) {   /* plain numbers: the rooms of this world (its screen numbers) */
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
  case WORLD_HORST_III:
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
  else if (!sounds_ambient_playing() && g_ambient_enabled) {
    if (g_ambience_arrival_playing) {
      awayteam_start_room_ambience();
    }
  }
  awayteam_pump(1);
}

/** @brief The playfield's idle event: runs the triggers (unless a conversation pumps the events) and animates the phaser slider.
 *  @note DOS VA 0x3bc6a, 135 bytes. */
int awayteam_screen_tick(NewwinsWindow *window, WinHandler *handler, WinInput *input)
{
  WinInput *event = input;

  if (g_away_in_tick == 0) {
    g_away_in_tick = 1;
    if (event->key != 1) {
      viewscr_refresh();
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
  return EVENT_PASS_ON;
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
  g_away_person = g_vmstate->selectedId = object_first_crew((ListNode *)g_vmstate->awayTeam);
  g_vmstate->selected = object_find(g_away_person);
  newwins_run_window_events(&g_main_window, RUN_PLACE_WINDOWS);
  if (beam_in != 0) {
    g_away_phaser_row = 0;
    g_vmstate->phaserSetting = 0;
    for (node = (ListNode *)g_vmstate->awayTeam; node != 0; node = node->next) {
      if (((Object *)node->data)->sprite != 0) {
        sprites[count++] = ((Object *)node->data)->sprite;
      }
      else {
        mono_print("Object no tengo uno sprite.");
      }
    }
    energize_run_sprite_effect((int *)sprites, count, 0, 0, 0);
    awayteam_start_arrival_track();
    awayteam_ambience_tick();
  }
  awayteam_current_person_set(0);
  handler.event = WIN_POLL;
  handler.arg = 0;
  handler.callback = awayteam_screen_tick;
  g_away_hud_window->add_item(&handler);
  g_away_screen_window = new ("..\\objects\\awayteam.cpp", 0xa14) NewwinsWindow(&g_main_window, 0, 0, 0, 0, 0);
  handler.event = WIN_POLL;
  handler.arg = 0;
  handler.callback = awayteam_world_tick;
  g_away_screen_window->add_item(&handler);
  awaycurs_idle_cursor_timer(0);
  awaycurs_select_cursor(g_away_verb, 0);
  newwins_run_window_events(&g_main_window, RUN_ONCE);
  away_ui_build();
  do {
    awayteam_phaser_slide(0, 0, 0);
    for (node = (ListNode *)g_delayed_actions; node != 0; node = node->next) {
      QueuedAction *action = (QueuedAction *)node->data;
      if (action->type == 4) {
        Point16 destination;
        destination.x = action->x;
        destination.y = action->y;
        Object *walker = object_find(action->object);
        if (walker->walk_to(&destination, object_walk_done) == 0) {
          walker->queue_op(0);
        }
      }
    }
    result = newwins_run_window_events(g_away_hud_window, RUN_LOOP);
    if ((result & 0xff) == 0xfe) {
      break;
    }
  } while ((result & 0xff00) && g_vmstate->world < 10);
  if (g_away_combadge_sound != 0) {
    sound_free_sample((DosSample *)g_away_combadge_sound);
    g_away_combadge_sound = 0;
  }
  if (g_away_unused_sound != 0) {
    sound_free_sample((DosSample *)g_away_unused_sound);
    g_away_unused_sound = 0;
  }
  if (g_away_tricorder_sound != 0) {
    sound_free_sample((DosSample *)g_away_tricorder_sound);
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
 *  @note DOS VA 0x3c405, 265 bytes.
 *  @note Looks out of place in this file, but its address is among this module's functions, so the original compiled it here. [asm] */
int Object::walk_to(Point16 *destination, void *done)
{
  int count;
  PathPoint path[64];

  if (this == 0 || this->sprite == 0) {
    return 1;
  }
  awaycurs_plan_path(this->x, this->y, destination->x, destination->y, &count, path, this);
  if (count > 1) {
    if (count == 2) {
      if (path[0].x == path[1].x && path[0].y == path[1].y) {
        return 0;
      }
    }
    if (g_away_polys_on != 0) {
      awayteam_draw_path(count, path);
    }
    this->sprite->set_path(count, (SpriteWaypoint *)path, awayteam_walk_speed());
    if (done != 0) {
      this->sprite->set_path_callback(0, (void (*)(Object *))done);
    }
    return 1;
  }
  return 0;
}

/** @brief Debug menu Objects > Display object: asks for an id and shows the record.
 *  @note DOS VA 0x3c50e, 142 bytes. */
void dbgmenu_objects_display_object(void)
{
  char text[64];
  int id;
  Object *object;

  if (g_mono_screen_raw != 0) {
    if (mono_prompt("Which object ?", 0, text, 0x18) == 0) {
      return;
    }
  }
  else {
    return;
  }
  crt_sscanf(text, "%x", &id);
  object = object_find(id);
  g_away_bitmaps_on ^= 1;
  if (object != 0) {
    mono_window_from_template((MonoTemplate *)&g_text_object_struct, (char *)object);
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
  crt_itoa(region->id, text, 10);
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
  screen_mark_dirty(0, 0, g_screen_width - 1, g_screen_height - 1);
  for (i = 0; i < count - 1; i++) {
    screen_draw_line(path[i].x, path[i].y, path[i + 1].x, path[i + 1].y, 0xa0);
  }
  screen_update_frame();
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
  regions = g_vmstate->screenData;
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
  for (node = (ListNode *)g_vmstate->lists[L_ON_SCREEN]; node != 0; node = node->next) {
    object = (Object *)node->data;
    sprite = object->sprite;
    left = sprite->rect.left;
    right = sprite->rect.right;
    top = sprite->rect.top;
    bottom = sprite->rect.bottom;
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
  for (node = (ListNode *)g_vmstate->lists[L_ON_SCREEN]; node != 0; node = node->next) {
    object = (Object *)node->data;
    sprite = object->sprite;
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
 *  @note DOS VA 0x3cc3c, 56 bytes.
 *  @note Looks out of place in this file: probably an inline function of a header, of which the compiler left one copy in the first module that used it. [inf] */
int Sprite::has_path()
{
  return this->path != 0 ? 1 : 0;
}
