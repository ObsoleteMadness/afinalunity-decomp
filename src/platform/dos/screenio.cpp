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
/** The panel item that is being filled in. */
#define ITEM panel->items[*count]
/** Takes the item's click area from a control: from its area_ members, or from the rectangle it is drawn in. */
#define ITEM_AREA(controls, n) \
    ITEM.left = g_space_env->controls[n].area_left; \
    ITEM.top = g_space_env->controls[n].area_top; \
    ITEM.right = g_space_env->controls[n].area_right; \
    ITEM.bottom = g_space_env->controls[n].area_bottom
#define ITEM_RECT(controls, n) \
    ITEM.left = g_space_env->controls[n].left; \
    ITEM.top = g_space_env->controls[n].top; \
    ITEM.right = g_space_env->controls[n].right; \
    ITEM.bottom = g_space_env->controls[n].bottom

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
    ITEM.type = PANEL_ANIMATION;
    ITEM.widget = record;
    ITEM_AREA(animations, i);
    ITEM.help_text = "DEBUG: Tristate";
    ITEM.on_press = 0;
    ITEM.has_draw = 1;
    ITEM.draw = (code *)awayteam_draw_animated_image;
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
  ITEM.type = PANEL_ANIMATION;
  ITEM.widget = record;
  ITEM_AREA(animations, index);
  ITEM.help_text = "DEBUG: Tristate";
  ITEM.on_press = 0;
  ITEM.has_draw = 1;
  ITEM.draw = (code *)awayteam_draw_animated_image;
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
    ITEM.type = PANEL_LAMP;
    ITEM.widget = record;
    ITEM.sound = g_space_env->sounds[3];
    ITEM_AREA(tabs, i);
    ITEM.help_text = "Other screen selection";
    ITEM.on_press = 0;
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
    ITEM.type = PANEL_CHECKBOX;
    ITEM.widget = record;
    ITEM_RECT(checkboxes, i);
    ITEM.help_text = "DEBUG: Hilight";
    ITEM.on_press = (code *)checkbox_switch_on;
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
    ITEM.type = PANEL_BUTTON;
    ITEM.widget = record;
    ITEM.sound = g_space_env->sounds[1];
    ITEM_AREA(buttons, i);
    ITEM.help_text = "DEBUG: Button";
    ITEM.on_press = (code *)button_press;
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
    ITEM.type = PANEL_TEXT_BUTTON;
    ITEM.widget = record;
    ITEM.sound = g_space_env->sounds[1];
    ITEM_AREA(text_buttons, i);
    ITEM.help_text = "DEBUG: TxtButton";
    ITEM.on_press = (code *)menu_button_press;
    (*count)++;
  }
}

/** @brief Adds a range of text fields to a panel.
 *  @note DOS VA 0x29e6a, 300 bytes. */
void screenio_add_texts(Panel *panel, unsigned int lo, unsigned int hi, int *count)
{
  unsigned int i;
  for (i = lo; i <= hi; i++) {
    ITEM.type = PANEL_LABEL;
    ITEM.widget = &g_space_env->labels[i];
    ITEM_RECT(labels, i);
    ITEM.help_text = "DEBUG: Text";
    ITEM.on_press = 0;
    (*count)++;
  }
}

/** @brief Adds one text field to a panel.
 *  @note DOS VA 0x29f96, 267 bytes. */
void screenio_add_text(Panel *panel, int index, int *count)
{
  ITEM.type = PANEL_LABEL;
  ITEM.widget = &g_space_env->labels[index];
  ITEM_RECT(labels, index);
  ITEM.help_text = "DEBUG: Text";
  ITEM.on_press = 0;
  (*count)++;
}

/** @brief Adds a range of text fields of kind 12 to a panel.
 *  @note Mac TrekGame.ppc: 0x192890.
 *  @note DOS VA 0x2a0a1, 300 bytes. */
void screenio_add_live_texts(Panel *panel, unsigned int lo, unsigned int hi, int *count)
{
  unsigned int i;
  for (i = lo; i <= hi; i++) {
    ITEM.type = PANEL_SMALL_LABEL;
    ITEM.widget = &g_space_env->labels[i];
    ITEM_RECT(labels, i);
    ITEM.help_text = "DEBUG: Text";
    ITEM.on_press = 0;
    (*count)++;
  }
}

/** @brief Adds one text field of kind 12 to a panel.
 *  @note DOS VA 0x2a1cd, 267 bytes. */
void screenio_add_live_text(Panel *panel, int index, int *count)
{
  ITEM.type = PANEL_SMALL_LABEL;
  ITEM.widget = &g_space_env->labels[index];
  ITEM_RECT(labels, index);
  ITEM.help_text = "DEBUG: Text";
  ITEM.on_press = 0;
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
    ITEM.type = PANEL_GAUGE;
    ITEM.widget = record;
    ITEM.left = g_space_env->gauges[i].left;
    ITEM.top = g_space_env->gauges[i].top;
    ITEM.right = g_space_env->gauges[i].left + 0x77;
    ITEM.bottom = g_space_env->gauges[i].top + 0x11;
    ITEM.help_text = "DEBUG: Gauge";
    if ((g_space_env->gauges[i].flags & GAUGE_WIDE) != 0)
      ITEM.on_press = (code *)util_gauge_drag_speed;
    else
      ITEM.on_press = (code *)util_gauge_drag_percent;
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
  ITEM.type = PANEL_TOGGLE;
  ITEM.widget = record;
  ITEM_AREA(toggles, index);
  ITEM.help_text = "DEBUG: Toggle";
  ITEM.on_press = (code *)toggle_draw_pressed;
  (*count)++;
}

/** @brief Adds a page tag to a panel.
 *  @note DOS VA 0x2a59c, 307 bytes. */
void screenio_add_tag(Panel *panel, int index, int *count)
{
  PanelLamp *record;
  record = &g_space_env->tabs[index];
  record->lit = 0;
  ITEM.type = PANEL_LAMP;
  ITEM.widget = record;
  ITEM.sound = g_space_env->sounds[3];
  ITEM_AREA(tabs, index);
  ITEM.help_text = "DEBUG: Tag";
  ITEM.on_press = 0;
  (*count)++;
}

/** @brief Adds one picture to a window's item list.
 *  @note Mac TrekGame.ppc: 0x192f34.
 *  @note DOS VA 0x2a6cf, 252 bytes. */
void screenio_debug_pic(Panel *panel, int index, int *count)
{
  ITEM.type = PANEL_IMAGE;
  ITEM.widget = &g_space_env->pictures[index];
  ITEM_RECT(pictures, index);
  ITEM.help_text = "DEBUG: Pic";
  ITEM.on_press = 0;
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
  ITEM.type = PANEL_BUTTON;
  ITEM.widget = record;
  ITEM.sound = g_space_env->sounds[1];
  ITEM_AREA(buttons, index);
  ITEM.help_text = "DEBUG: Button";
  ITEM.on_press = (code *)button_press;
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
  ITEM.type = PANEL_TEXT_BUTTON;
  ITEM.widget = record;
  ITEM.sound = g_space_env->sounds[1];
  ITEM_AREA(text_buttons, index);
  ITEM.help_text = "DEBUG: TxtButton";
  ITEM.on_press = (code *)menu_button_press;
  (*count)++;
}

/** @brief Adds one sensor view to a window's item list.
 *  @note Mac TrekGame.ppc: 0x1931b8.
 *  @note DOS VA 0x2aa87, 268 bytes. */
void screenio_debug_sensor(Panel *panel, int index, int *count)
{
  ITEM.type = PANEL_SENSOR;
  ITEM.widget = &g_space_env->sensors[index];
  ITEM_AREA(sensors, index);
  ITEM.help_text = "DEBUG: Sensor";
  ITEM.on_press = 0;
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
  PanelButton *button_record;
  PanelCheckbox *checkbox;
  PanelTextButton *text_button;
  cur = (PanelItem *)self->next_in_ring;
  for (; cur != self; cur = (PanelItem *)cur->next_in_ring) {
    if (cur->sound != 0) {
      if (!sound_is_playing(cur->sound))
        sound_play(cur->sound, sound_get_volume());
    }
    switch (cur->type) {
    case PANEL_BUTTON:
      button_record = cur->button;
      if ((char)button_record->pressed != (char)0) {
        button_record->time = 0;
        button_press(button_record);
      }
      break;
    case PANEL_CHECKBOX:
      checkbox = cur->checkbox;
      if (checkbox->on != (char)0) {
        checkbox->time = 0;
        checkbox_switch_off(checkbox);
      }
      break;
    case PANEL_TEXT_BUTTON:
      text_button = cur->text_button;
      if ((char)text_button->pressed != (char)0) {
        text_button->time = 0;
        menu_button_press(text_button);
      }
      break;
    default:
      mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Undefined item type!", "..\\lib\\screenio.cpp", 0x45e);
      mono_print("ITEM ID %d\n", cur->type);
      return;
    }
  }
}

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

