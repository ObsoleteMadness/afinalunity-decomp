/** @file screenio.cpp */

#define NOPROTO_sound_is_playing
#include "codes.h"
#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
#include "engineering_env.h"
#include "space_env.h"
struct DosSample;

/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] (DOS 0x1896a4) */
extern SpcEnv *g_space_env;  /**< DOS 0x1896a4 */

/** Engineering environment record (freed by mech_engineering_destroy); +0xac is a toggled byte flag here. [asm] (DOS 0x1896a0) */
extern EngEnv *g_engineering_env;  /**< DOS 0x1896a0 */

char sound_is_playing(DosSample *handle);
/** @brief Adds the space screen's animated images lo..hi to a window's item list.
 *  @note Mac TrekGame.ppc: 0x19215c.
 *  @note DOS VA 0x29621, 365 bytes. */
void screenio_debug_tristate(Panel *panel, unsigned int lo, unsigned int hi, int *count)
{
  unsigned int i;
  PanelAnimation *record;
  for (i = lo; i <= hi; i++) {
    record = &g_space_env->animations[i];
    record->frame = 0;
    panel->items[*count].type = 8;
    panel->items[*count].widget = record;
    panel->items[*count].left = g_space_env->animations[i].area_left;
    panel->items[*count].top = g_space_env->animations[i].area_top;
    panel->items[*count].right = g_space_env->animations[i].area_right;
    panel->items[*count].bottom = g_space_env->animations[i].area_bottom;
    panel->items[*count].help_text = "DEBUG: Tristate";
    panel->items[*count].on_press = 0;
    panel->items[*count].has_draw = 1;
    panel->items[*count].draw = (code *)awayteam_draw_animated_image;
    (*count)++;
  }
}

/** @brief Adds a three-state indicator to a panel.
 *  @note DOS VA 0x2978e, 334 bytes. */
void screenio_add_tristate(Panel *panel, int index, int *count)
{
  PanelAnimation *record;
  record = &g_space_env->animations[index];
  record->frame = 0;
  panel->items[*count].type = 8;
  panel->items[*count].widget = record;
  panel->items[*count].left = g_space_env->animations[index].area_left;
  panel->items[*count].top = g_space_env->animations[index].area_top;
  panel->items[*count].right = g_space_env->animations[index].area_right;
  panel->items[*count].bottom = g_space_env->animations[index].area_bottom;
  panel->items[*count].help_text = "DEBUG: Tristate";
  panel->items[*count].on_press = 0;
  panel->items[*count].has_draw = 1;
  panel->items[*count].draw = (code *)awayteam_draw_animated_image;
  (*count)++;
}

/** @brief Adds the screen selection buttons lo..hi to a window's item list.
 *  @note Mac TrekGame.ppc: 0x1922d0.
 *  @note DOS VA 0x298dc, 338 bytes. */
void screenio_other_screen_selection(Panel *panel, unsigned int lo, unsigned int hi, int *count)
{
  unsigned int i;
  PanelLamp *record;
  for (i = lo; i <= hi; i++) {
    record = &g_space_env->tabs[i];
    record->lit = 0;
    panel->items[*count].type = 5;
    panel->items[*count].widget = record;
    panel->items[*count].sound = g_space_env->sounds[3];
    panel->items[*count].left = g_space_env->tabs[i].area_left;
    panel->items[*count].top = g_space_env->tabs[i].area_top;
    panel->items[*count].right = g_space_env->tabs[i].area_right;
    panel->items[*count].bottom = g_space_env->tabs[i].area_bottom;
    panel->items[*count].help_text = "Other screen selection";
    panel->items[*count].on_press = 0;
    (*count)++;
  }
}

/** @brief Adds the highlight checkboxes lo..hi to a window's item list.
 *  @note Mac TrekGame.ppc: 0x19244c.
 *  @note DOS VA 0x29a2e, 322 bytes. */
void screenio_debug_hilight(Panel *panel, unsigned int lo, unsigned int hi, int *count)
{
  unsigned int i;
  PanelCheckbox *record;
  for (i = lo; i <= hi; i++) {
    record = &g_space_env->checkboxes[i];
    record->on = 0;
    record->time = 0;
    panel->items[*count].type = 10;
    panel->items[*count].widget = record;
    panel->items[*count].left = g_space_env->checkboxes[i].left;
    panel->items[*count].top = g_space_env->checkboxes[i].top;
    panel->items[*count].right = g_space_env->checkboxes[i].right;
    panel->items[*count].bottom = g_space_env->checkboxes[i].bottom;
    panel->items[*count].help_text = "DEBUG: Hilight";
    panel->items[*count].on_press = (code *)(int)checkbox_switch_on;
    (*count)++;
  }
}

/** @brief Adds a range of buttons to a panel.
 *  @note Mac TrekGame.ppc: 0x192598.
 *  @note DOS VA 0x29b70, 366 bytes. */
void screenio_add_buttons(Panel *panel, unsigned int lo, unsigned int hi, int *count)
{
  unsigned int i;
  PanelButton *record;
  for (i = lo; i <= hi; i++) {
    record = &g_space_env->buttons[i];
    record->pressed = 0;
    record->time = 0;
    panel->items[*count].type = 1;
    panel->items[*count].widget = record;
    panel->items[*count].sound = g_space_env->sounds[1];
    panel->items[*count].left = g_space_env->buttons[i].area_left;
    panel->items[*count].top = g_space_env->buttons[i].area_top;
    panel->items[*count].right = g_space_env->buttons[i].area_right;
    panel->items[*count].bottom = g_space_env->buttons[i].area_bottom;
    panel->items[*count].help_text = "DEBUG: Button";
    panel->items[*count].on_press = (code *)(int)button_press;
    (*count)++;
  }
}

/** @brief Adds the text buttons lo..hi to a window's item list, cleared to not pressed.
 *  @note DOS VA 0x29cde, 396 bytes. */
void screenio_debug_txtbutton(Panel *panel, unsigned int lo, unsigned int hi, int *count)
{
  unsigned int i;
  PanelTextButton *record;
  for (i = lo; i <= hi; i++) {
    record = &g_space_env->text_buttons[i];
    record->pressed = 0;
    record->time = 0;
    record->menu = 0;
    record->item = 0;
    record->selectable = 0;
    record->text = 0;
    panel->items[*count].type = 11;
    panel->items[*count].widget = record;
    panel->items[*count].sound = g_space_env->sounds[1];
    panel->items[*count].left = g_space_env->text_buttons[i].area_left;
    panel->items[*count].top = g_space_env->text_buttons[i].area_top;
    panel->items[*count].right = g_space_env->text_buttons[i].area_right;
    panel->items[*count].bottom = g_space_env->text_buttons[i].area_bottom;
    panel->items[*count].help_text = "DEBUG: TxtButton";
    panel->items[*count].on_press = (code *)(int)menu_button_press;
    (*count)++;
  }
}

/** @brief Adds a range of text fields to a panel.
 *  @note DOS VA 0x29e6a, 300 bytes. */
void screenio_add_texts(Panel *panel, unsigned int lo, unsigned int hi, int *count)
{
  unsigned int i;
  for (i = lo; i <= hi; i++) {
    panel->items[*count].type = 2;
    panel->items[*count].widget = &g_space_env->labels[i];
    panel->items[*count].left = g_space_env->labels[i].left;
    panel->items[*count].top = g_space_env->labels[i].top;
    panel->items[*count].right = g_space_env->labels[i].right;
    panel->items[*count].bottom = g_space_env->labels[i].bottom;
    panel->items[*count].help_text = "DEBUG: Text";
    panel->items[*count].on_press = 0;
    (*count)++;
  }
}

/** @brief Adds one text field to a panel.
 *  @note DOS VA 0x29f96, 267 bytes. */
void screenio_add_text(Panel *panel, int index, int *count)
{
  panel->items[*count].type = 2;
  panel->items[*count].widget = &g_space_env->labels[index];
  panel->items[*count].left = g_space_env->labels[index].left;
  panel->items[*count].top = g_space_env->labels[index].top;
  panel->items[*count].right = g_space_env->labels[index].right;
  panel->items[*count].bottom = g_space_env->labels[index].bottom;
  panel->items[*count].help_text = "DEBUG: Text";
  panel->items[*count].on_press = 0;
  (*count)++;
}

/** @brief Adds a range of text fields of kind 12 to a panel.
 *  @note Mac TrekGame.ppc: 0x192890.
 *  @note DOS VA 0x2a0a1, 300 bytes. */
void screenio_add_live_texts(Panel *panel, unsigned int lo, unsigned int hi, int *count)
{
  unsigned int i;
  for (i = lo; i <= hi; i++) {
    panel->items[*count].type = 12;
    panel->items[*count].widget = &g_space_env->labels[i];
    panel->items[*count].left = g_space_env->labels[i].left;
    panel->items[*count].top = g_space_env->labels[i].top;
    panel->items[*count].right = g_space_env->labels[i].right;
    panel->items[*count].bottom = g_space_env->labels[i].bottom;
    panel->items[*count].help_text = "DEBUG: Text";
    panel->items[*count].on_press = 0;
    (*count)++;
  }
}

/** @brief Adds one text field of kind 12 to a panel.
 *  @note DOS VA 0x2a1cd, 267 bytes. */
void screenio_add_live_text(Panel *panel, int index, int *count)
{
  panel->items[*count].type = 12;
  panel->items[*count].widget = &g_space_env->labels[index];
  panel->items[*count].left = g_space_env->labels[index].left;
  panel->items[*count].top = g_space_env->labels[index].top;
  panel->items[*count].right = g_space_env->labels[index].right;
  panel->items[*count].bottom = g_space_env->labels[index].bottom;
  panel->items[*count].help_text = "DEBUG: Text";
  panel->items[*count].on_press = 0;
  (*count)++;
}

/** @brief Adds the gauges lo..hi to a window's item list, with the speed or the percentage drag handler.
 *  @note Mac TrekGame.ppc: 0x192c44.
 *  @note DOS VA 0x2a2d8, 417 bytes. */
void screenio_debug_gauge(Panel *panel, unsigned int lo, unsigned int hi, int *count)
{
  unsigned int i;
  Gauge *record;
  for (i = lo; i <= hi; i++) {
    record = &g_space_env->gauges[i];
    record->marker = 0;
    record->value = 0;
    record->drawn_marker = -1;
    record->drawn_value = -1;
    record->unused_24 = 0;
    record->unit = 0;
    panel->items[*count].type = 4;
    panel->items[*count].widget = record;
    panel->items[*count].left = g_space_env->gauges[i].left;
    panel->items[*count].top = g_space_env->gauges[i].top;
    panel->items[*count].right = g_space_env->gauges[i].left + 0x77;
    panel->items[*count].bottom = g_space_env->gauges[i].top + 0x11;
    panel->items[*count].help_text = "DEBUG: Gauge";
    if ((g_space_env->gauges[i].flags & 0x40) != 0)
      panel->items[*count].on_press = (code *)(int)util_gauge_drag_speed;
    else
      panel->items[*count].on_press = (code *)(int)util_gauge_drag_percent;
    (*count)++;
  }
}

/** @brief Adds one toggle switch to a window's item list.
 *  @note Mac TrekGame.ppc: 0x192df4.
 *  @note DOS VA 0x2a479, 291 bytes. */
void screenio_debug_toggle(Panel *panel, int index, int *count)
{
  PanelToggle *record;
  record = &g_space_env->toggles[index];
  record->pressed = 0;
  record->time = 0;
  panel->items[*count].type = 7;
  panel->items[*count].widget = record;
  panel->items[*count].left = g_space_env->toggles[index].area_left;
  panel->items[*count].top = g_space_env->toggles[index].area_top;
  panel->items[*count].right = g_space_env->toggles[index].area_right;
  panel->items[*count].bottom = g_space_env->toggles[index].area_bottom;
  panel->items[*count].help_text = "DEBUG: Toggle";
  panel->items[*count].on_press = (code *)(int)toggle_draw_pressed;
  (*count)++;
}

/** @brief Adds a page tag to a panel.
 *  @note DOS VA 0x2a59c, 307 bytes. */
void screenio_add_tag(Panel *panel, int index, int *count)
{
  PanelLamp *record;
  record = &g_space_env->tabs[index];
  record->lit = 0;
  panel->items[*count].type = 5;
  panel->items[*count].widget = record;
  panel->items[*count].sound = g_space_env->sounds[3];
  panel->items[*count].left = g_space_env->tabs[index].area_left;
  panel->items[*count].top = g_space_env->tabs[index].area_top;
  panel->items[*count].right = g_space_env->tabs[index].area_right;
  panel->items[*count].bottom = g_space_env->tabs[index].area_bottom;
  panel->items[*count].help_text = "DEBUG: Tag";
  panel->items[*count].on_press = 0;
  (*count)++;
}

/** @brief Adds one picture to a window's item list.
 *  @note Mac TrekGame.ppc: 0x192f34.
 *  @note DOS VA 0x2a6cf, 252 bytes. */
void screenio_debug_pic(Panel *panel, int index, int *count)
{
  panel->items[*count].type = 6;
  panel->items[*count].widget = &g_space_env->pictures[index];
  panel->items[*count].left = g_space_env->pictures[index].left;
  panel->items[*count].top = g_space_env->pictures[index].top;
  panel->items[*count].right = g_space_env->pictures[index].right;
  panel->items[*count].bottom = g_space_env->pictures[index].bottom;
  panel->items[*count].help_text = "DEBUG: Pic";
  panel->items[*count].on_press = 0;
  (*count)++;
}

/** @brief Adds one button to a panel.
 *  @note Mac TrekGame.ppc: 0x192704.
 *  @note DOS VA 0x2a7cb, 335 bytes. */
void screenio_add_button(Panel *panel, int index, int *count)
{
  PanelButton *record;
  record = &g_space_env->buttons[index];
  record->pressed = 0;
  record->time = 0;
  panel->items[*count].type = 1;
  panel->items[*count].widget = record;
  panel->items[*count].sound = g_space_env->sounds[1];
  panel->items[*count].left = g_space_env->buttons[index].area_left;
  panel->items[*count].top = g_space_env->buttons[index].area_top;
  panel->items[*count].right = g_space_env->buttons[index].area_right;
  panel->items[*count].bottom = g_space_env->buttons[index].area_bottom;
  panel->items[*count].help_text = "DEBUG: Button";
  panel->items[*count].on_press = (code *)(int)button_press;
  (*count)++;
}

/** @brief Adds one text button to a panel.
 *  @note DOS VA 0x2a91a, 365 bytes. */
void screenio_add_text_button(Panel *panel, int index, int *count)
{
  PanelTextButton *record;
  record = &g_space_env->text_buttons[index];
  record->pressed = 0;
  record->time = 0;
  record->menu = 0;
  record->item = 0;
  record->selectable = 0;
  record->text = 0;
  panel->items[*count].type = 11;
  panel->items[*count].widget = record;
  panel->items[*count].sound = g_space_env->sounds[1];
  panel->items[*count].left = g_space_env->text_buttons[index].area_left;
  panel->items[*count].top = g_space_env->text_buttons[index].area_top;
  panel->items[*count].right = g_space_env->text_buttons[index].area_right;
  panel->items[*count].bottom = g_space_env->text_buttons[index].area_bottom;
  panel->items[*count].help_text = "DEBUG: TxtButton";
  panel->items[*count].on_press = (code *)(int)menu_button_press;
  (*count)++;
}

/** @brief Adds one sensor view to a window's item list.
 *  @note Mac TrekGame.ppc: 0x1931b8.
 *  @note DOS VA 0x2aa87, 268 bytes. */
void screenio_debug_sensor(Panel *panel, int index, int *count)
{
  panel->items[*count].type = 9;
  panel->items[*count].widget = &g_space_env->sensors[index];
  panel->items[*count].left = g_space_env->sensors[index].area_left;
  panel->items[*count].top = g_space_env->sensors[index].area_top;
  panel->items[*count].right = g_space_env->sensors[index].area_right;
  panel->items[*count].bottom = g_space_env->sensors[index].area_bottom;
  panel->items[*count].help_text = "DEBUG: Sensor";
  panel->items[*count].on_press = 0;
  (*count)++;
}

/** @brief Links a range of panel items in a ring.
 *  @note DOS VA 0x2ab93, 101 bytes. */
void screenio_link_ring(Panel *panel, unsigned int lo, unsigned int hi)
{
  unsigned int i;
  for (i = lo; i <= hi - 1U; i++)
    panel->items[i].next_in_ring = &panel->items[i + 1];
  panel->items[hi].next_in_ring = &panel->items[lo];
}

/** @brief Releases the other items of a window's list when one is pressed, each by its type.
 *  @note Mac TrekGame.ppc: 0x193340.
 *  @note DOS VA 0x2abf8, 337 bytes. */
void screenio_undefined_item_type(PanelItem *self)
{
  PanelItem *cur;
  char *button_record;
  char *checkbox;
  char *text_button;
  cur = (PanelItem *)self->next_in_ring;
  for (; cur != self; cur = (PanelItem *)cur->next_in_ring) {
    if (cur->sound != 0) {
      if (!sound_is_playing((DosSample *)cur->sound))
        sound_play((DosSample *)cur->sound, sound_get_volume());
    }
    switch (cur->type) {
    case PANEL_BUTTON:
      button_record = (char *)cur->widget;
      if (button_record[1] != (char)0) {
        *(int *)(button_record + 4) = 0;
        button_press((PanelButton *)button_record);
      }
      break;
    case PANEL_CHECKBOX:
      checkbox = (char *)cur->widget;
      if (*checkbox != (char)0) {
        *(int *)(checkbox + 0x18) = 0;
        checkbox_switch_off((PanelCheckbox *)checkbox);
      }
      break;
    case PANEL_TEXT_BUTTON:
      text_button = (char *)cur->widget;
      if (text_button[1] != (char)0) {
        *(int *)(text_button + 4) = 0;
        menu_button_press((PanelTextButton *)text_button);
      }
      break;
    default:
      mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Undefined item type!", "..\\lib\\screenio.cpp", 0x45e);
      mono_print("ITEM ID %d\n", cur->type);
      return;
    }
  }
}

#ifndef HAVE_BLK_8
#define HAVE_BLK_8 1
struct BLK_8 { unsigned long d[2]; };
#endif
/** @brief Switches automatic power control and shows the matching picture on its button.
 *  @note DOS VA 0x2ad49, 167 bytes. */
void screenio_toggle_delegate(PanelTextButton *button)

{
  g_engineering_env->delegate_on = g_engineering_env->delegate_on == (signed char)'\0';
  if (g_engineering_env->delegate_on != (signed char)'\0') {
    button[1].left = (int)g_engineering_env->images[11];
    button[1].top = (int)g_engineering_env->images[12];
  }
  else {
    button[1].left = (int)g_engineering_env->images[12];
    button[1].top = (int)g_engineering_env->images[11];
  }
  toggle_draw_released((PanelToggle *)button);
  return;
}

