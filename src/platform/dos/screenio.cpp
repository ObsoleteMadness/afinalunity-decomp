/** @file screenio.cpp */

#define NOPROTO_sound_is_playing
#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"

/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] (DOS 0x1896a4) */
extern undefined4 g_space_env;  /**< DOS 0x1896a4 */

/** Engineering environment record (freed by mech_engineering_destroy); +0xac is a toggled byte flag here. [asm] (DOS 0x1896a0) */
extern undefined4 g_engineering_env;  /**< DOS 0x1896a0 */

char sound_is_playing(...);
/** One entry of a panel's list of click areas (0x54 bytes); util.cpp's ClickArea. */
struct ScreenItem {
  int reserved_00;
  int left, top, right, bottom;  /**< +0x04 */
  int reserved_14[2];
  int kind;                      /**< +0x1c which record object is, see screenio_add_*: 1 button, 2 text, 4 gauge, 5 tab, 6 picture, 7 toggle, 8 animated image, 9 sensor, 10 checkbox, 11 text button, 12 live text */
  void *object;                  /**< +0x20 */
  int sound;                     /**< +0x24 played when pressed, or 0 */
  int reserved_28[2];
  const char *text;              /**< +0x30 help text */
  int reserved_34;
  int callback;                  /**< +0x38 */
  int reserved_3c[2];
  void *next_in_ring;            /**< +0x44 the next of a group of which only one can be on */
  char has_draw;                 /**< +0x48 draw is set */
  char reserved_49[3];
  void *draw;                    /**< +0x4c */
  int reserved_50;
};
struct ScreenPanel { int reserved_00; ScreenItem *items; };
/* The parts of the panel records (SpaceEnv) that this file sets up. */
struct ScreenText { int left, top, right, bottom; char *text; };                                                    /**< 0x14 bytes */
struct ScreenPicture { int left, top, right, bottom; int reserved_10[3]; };                                         /**< 0x1c bytes */
struct ScreenCheckbox { char on; char reserved_01[3]; int left, top, right, bottom; int reserved_14; int time; };   /**< 0x1c bytes */
struct ScreenGauge {                                                                                                /**< 0x30 bytes */
  int marker, value, drawn_marker, drawn_value, x, y, flags;
  int reserved_1c[2];
  int unused_24;                 /**< +0x24 only cleared here */
  int image;
  int target;                    /**< +0x2c */
};
struct ScreenButton { char locked, lit; char reserved_02[2]; int time; int reserved_08[6]; int left, top, right, bottom; int reserved_30[4]; };  /**< 0x40 bytes */
struct ScreenTextButton { char locked, lit; char reserved_02[2]; int time; int reserved_08[6]; int left, top, right, bottom; int reserved_30[4]; int menu, item, selectable, text; int reserved_50[2]; };  /**< 0x58 bytes */
struct ScreenTab { char pressed; char reserved_01[3]; int reserved_04[9]; int left, top, right, bottom; int reserved_38[2]; };  /**< 0x40 bytes */
struct ScreenAnimatedImage { int reserved_00[6]; int left, top, right, bottom; int reserved_28[5]; int frame; };    /**< 0x40 bytes */
struct ScreenToggle { char pressed; char reserved_01[3]; int time; int reserved_08[10]; int left, top, right, bottom; int reserved_40[10]; };  /**< 0x68 bytes */
struct ScreenSensor { int reserved_00[6]; int left, top, right, bottom; int reserved_28[16]; };                     /**< 0x68 bytes */
struct ScreenRecords {
  char reserved_00[0x78];
  ScreenPicture *pictures;       /**< +0x78 */
  ScreenTab *tabs;
  int reserved_80;
  ScreenText *texts;             /**< +0x84 */
  ScreenGauge *gauges;
  ScreenButton *buttons;
  ScreenToggle *toggles;         /**< +0x90 */
  ScreenAnimatedImage *animated_images;
  ScreenSensor *sensors;
  ScreenCheckbox *checkboxes;
  ScreenTextButton *text_buttons;  /**< +0xa0 */
  int *sounds;
};

/** @brief Adds the space screen's animated images lo..hi to a window's item list.
 *  @note Mac TrekGame.ppc: 0x19215c.
 *  @note DOS VA 0x29621, 365 bytes. */
void screenio_debug_tristate(ScreenPanel *panel, unsigned int lo, unsigned int hi, int *count)
{
  unsigned int i;
  ScreenAnimatedImage *record;
  for (i = lo; i <= hi; i++) {
    record = &(*(ScreenRecords **)&g_space_env)->animated_images[i];
    record->frame = 0;
    panel->items[*count].kind = 8;
    panel->items[*count].object = record;
    panel->items[*count].left = (*(ScreenRecords **)&g_space_env)->animated_images[i].left;
    panel->items[*count].top = (*(ScreenRecords **)&g_space_env)->animated_images[i].top;
    panel->items[*count].right = (*(ScreenRecords **)&g_space_env)->animated_images[i].right;
    panel->items[*count].bottom = (*(ScreenRecords **)&g_space_env)->animated_images[i].bottom;
    panel->items[*count].text = "DEBUG: Tristate";
    panel->items[*count].callback = 0;
    panel->items[*count].has_draw = 1;
    panel->items[*count].draw = (void *)awayteam_draw_animated_image;
    (*count)++;
  }
}

/** @brief Adds a three-state indicator to a panel.
 *  @note DOS VA 0x2978e, 334 bytes. */
void screenio_add_tristate(ScreenPanel *panel, int index, int *count)
{
  ScreenAnimatedImage *record;
  record = &(*(ScreenRecords **)&g_space_env)->animated_images[index];
  record->frame = 0;
  panel->items[*count].kind = 8;
  panel->items[*count].object = record;
  panel->items[*count].left = (*(ScreenRecords **)&g_space_env)->animated_images[index].left;
  panel->items[*count].top = (*(ScreenRecords **)&g_space_env)->animated_images[index].top;
  panel->items[*count].right = (*(ScreenRecords **)&g_space_env)->animated_images[index].right;
  panel->items[*count].bottom = (*(ScreenRecords **)&g_space_env)->animated_images[index].bottom;
  panel->items[*count].text = "DEBUG: Tristate";
  panel->items[*count].callback = 0;
  panel->items[*count].has_draw = 1;
  panel->items[*count].draw = (void *)awayteam_draw_animated_image;
  (*count)++;
}

/** @brief Adds the screen selection buttons lo..hi to a window's item list.
 *  @note Mac TrekGame.ppc: 0x1922d0.
 *  @note DOS VA 0x298dc, 338 bytes. */
void screenio_other_screen_selection(ScreenPanel *panel, unsigned int lo, unsigned int hi, int *count)
{
  unsigned int i;
  ScreenTab *record;
  for (i = lo; i <= hi; i++) {
    record = &(*(ScreenRecords **)&g_space_env)->tabs[i];
    record->pressed = 0;
    panel->items[*count].kind = 5;
    panel->items[*count].object = record;
    panel->items[*count].sound = (*(ScreenRecords **)&g_space_env)->sounds[3];
    panel->items[*count].left = (*(ScreenRecords **)&g_space_env)->tabs[i].left;
    panel->items[*count].top = (*(ScreenRecords **)&g_space_env)->tabs[i].top;
    panel->items[*count].right = (*(ScreenRecords **)&g_space_env)->tabs[i].right;
    panel->items[*count].bottom = (*(ScreenRecords **)&g_space_env)->tabs[i].bottom;
    panel->items[*count].text = "Other screen selection";
    panel->items[*count].callback = 0;
    (*count)++;
  }
}

/** @brief Adds the highlight checkboxes lo..hi to a window's item list.
 *  @note Mac TrekGame.ppc: 0x19244c.
 *  @note DOS VA 0x29a2e, 322 bytes. */
void screenio_debug_hilight(ScreenPanel *panel, unsigned int lo, unsigned int hi, int *count)
{
  unsigned int i;
  ScreenCheckbox *record;
  for (i = lo; i <= hi; i++) {
    record = &(*(ScreenRecords **)&g_space_env)->checkboxes[i];
    record->on = 0;
    record->time = 0;
    panel->items[*count].kind = 10;
    panel->items[*count].object = record;
    panel->items[*count].left = (*(ScreenRecords **)&g_space_env)->checkboxes[i].left;
    panel->items[*count].top = (*(ScreenRecords **)&g_space_env)->checkboxes[i].top;
    panel->items[*count].right = (*(ScreenRecords **)&g_space_env)->checkboxes[i].right;
    panel->items[*count].bottom = (*(ScreenRecords **)&g_space_env)->checkboxes[i].bottom;
    panel->items[*count].text = "DEBUG: Hilight";
    panel->items[*count].callback = (int)checkbox_switch_on;
    (*count)++;
  }
}

/** @brief Adds a range of buttons to a panel.
 *  @note Mac TrekGame.ppc: 0x192598.
 *  @note DOS VA 0x29b70, 366 bytes. */
void screenio_add_buttons(ScreenPanel *panel, unsigned int lo, unsigned int hi, int *count)
{
  unsigned int i;
  ScreenButton *record;
  for (i = lo; i <= hi; i++) {
    record = &(*(ScreenRecords **)&g_space_env)->buttons[i];
    record->lit = 0;
    record->time = 0;
    panel->items[*count].kind = 1;
    panel->items[*count].object = record;
    panel->items[*count].sound = (*(ScreenRecords **)&g_space_env)->sounds[1];
    panel->items[*count].left = (*(ScreenRecords **)&g_space_env)->buttons[i].left;
    panel->items[*count].top = (*(ScreenRecords **)&g_space_env)->buttons[i].top;
    panel->items[*count].right = (*(ScreenRecords **)&g_space_env)->buttons[i].right;
    panel->items[*count].bottom = (*(ScreenRecords **)&g_space_env)->buttons[i].bottom;
    panel->items[*count].text = "DEBUG: Button";
    panel->items[*count].callback = (int)button_press;
    (*count)++;
  }
}

/** @brief Adds the text buttons lo..hi to a window's item list, cleared to not pressed.
 *  @note DOS VA 0x29cde, 396 bytes. */
void screenio_debug_txtbutton(ScreenPanel *panel, unsigned int lo, unsigned int hi, int *count)
{
  unsigned int i;
  ScreenTextButton *record;
  for (i = lo; i <= hi; i++) {
    record = &(*(ScreenRecords **)&g_space_env)->text_buttons[i];
    record->lit = 0;
    record->time = 0;
    record->menu = 0;
    record->item = 0;
    record->selectable = 0;
    record->text = 0;
    panel->items[*count].kind = 11;
    panel->items[*count].object = record;
    panel->items[*count].sound = (*(ScreenRecords **)&g_space_env)->sounds[1];
    panel->items[*count].left = (*(ScreenRecords **)&g_space_env)->text_buttons[i].left;
    panel->items[*count].top = (*(ScreenRecords **)&g_space_env)->text_buttons[i].top;
    panel->items[*count].right = (*(ScreenRecords **)&g_space_env)->text_buttons[i].right;
    panel->items[*count].bottom = (*(ScreenRecords **)&g_space_env)->text_buttons[i].bottom;
    panel->items[*count].text = "DEBUG: TxtButton";
    panel->items[*count].callback = (int)menu_button_press;
    (*count)++;
  }
}

/** @brief Adds a range of text fields to a panel.
 *  @note DOS VA 0x29e6a, 300 bytes. */
void screenio_add_texts(ScreenPanel *panel, unsigned int lo, unsigned int hi, int *count)
{
  unsigned int i;
  for (i = lo; i <= hi; i++) {
    panel->items[*count].kind = 2;
    panel->items[*count].object = &(*(ScreenRecords **)&g_space_env)->texts[i];
    panel->items[*count].left = (*(ScreenRecords **)&g_space_env)->texts[i].left;
    panel->items[*count].top = (*(ScreenRecords **)&g_space_env)->texts[i].top;
    panel->items[*count].right = (*(ScreenRecords **)&g_space_env)->texts[i].right;
    panel->items[*count].bottom = (*(ScreenRecords **)&g_space_env)->texts[i].bottom;
    panel->items[*count].text = "DEBUG: Text";
    panel->items[*count].callback = 0;
    (*count)++;
  }
}

/** @brief Adds one text field to a panel.
 *  @note DOS VA 0x29f96, 267 bytes. */
void screenio_add_text(ScreenPanel *panel, int index, int *count)
{
  panel->items[*count].kind = 2;
  panel->items[*count].object = &(*(ScreenRecords **)&g_space_env)->texts[index];
  panel->items[*count].left = (*(ScreenRecords **)&g_space_env)->texts[index].left;
  panel->items[*count].top = (*(ScreenRecords **)&g_space_env)->texts[index].top;
  panel->items[*count].right = (*(ScreenRecords **)&g_space_env)->texts[index].right;
  panel->items[*count].bottom = (*(ScreenRecords **)&g_space_env)->texts[index].bottom;
  panel->items[*count].text = "DEBUG: Text";
  panel->items[*count].callback = 0;
  (*count)++;
}

/** @brief Adds a range of text fields of kind 12 to a panel.
 *  @note Mac TrekGame.ppc: 0x192890.
 *  @note DOS VA 0x2a0a1, 300 bytes. */
void screenio_add_live_texts(ScreenPanel *panel, unsigned int lo, unsigned int hi, int *count)
{
  unsigned int i;
  for (i = lo; i <= hi; i++) {
    panel->items[*count].kind = 12;
    panel->items[*count].object = &(*(ScreenRecords **)&g_space_env)->texts[i];
    panel->items[*count].left = (*(ScreenRecords **)&g_space_env)->texts[i].left;
    panel->items[*count].top = (*(ScreenRecords **)&g_space_env)->texts[i].top;
    panel->items[*count].right = (*(ScreenRecords **)&g_space_env)->texts[i].right;
    panel->items[*count].bottom = (*(ScreenRecords **)&g_space_env)->texts[i].bottom;
    panel->items[*count].text = "DEBUG: Text";
    panel->items[*count].callback = 0;
    (*count)++;
  }
}

/** @brief Adds one text field of kind 12 to a panel.
 *  @note DOS VA 0x2a1cd, 267 bytes. */
void screenio_add_live_text(ScreenPanel *panel, int index, int *count)
{
  panel->items[*count].kind = 12;
  panel->items[*count].object = &(*(ScreenRecords **)&g_space_env)->texts[index];
  panel->items[*count].left = (*(ScreenRecords **)&g_space_env)->texts[index].left;
  panel->items[*count].top = (*(ScreenRecords **)&g_space_env)->texts[index].top;
  panel->items[*count].right = (*(ScreenRecords **)&g_space_env)->texts[index].right;
  panel->items[*count].bottom = (*(ScreenRecords **)&g_space_env)->texts[index].bottom;
  panel->items[*count].text = "DEBUG: Text";
  panel->items[*count].callback = 0;
  (*count)++;
}

/** @brief Adds the gauges lo..hi to a window's item list, with the speed or the percentage drag handler.
 *  @note Mac TrekGame.ppc: 0x192c44.
 *  @note DOS VA 0x2a2d8, 417 bytes. */
void screenio_debug_gauge(ScreenPanel *panel, unsigned int lo, unsigned int hi, int *count)
{
  unsigned int i;
  ScreenGauge *record;
  for (i = lo; i <= hi; i++) {
    record = &(*(ScreenRecords **)&g_space_env)->gauges[i];
    record->marker = 0;
    record->value = 0;
    record->drawn_marker = -1;
    record->drawn_value = -1;
    record->unused_24 = 0;
    record->target = 0;
    panel->items[*count].kind = 4;
    panel->items[*count].object = record;
    panel->items[*count].left = (*(ScreenRecords **)&g_space_env)->gauges[i].x;
    panel->items[*count].top = (*(ScreenRecords **)&g_space_env)->gauges[i].y;
    panel->items[*count].right = (*(ScreenRecords **)&g_space_env)->gauges[i].x + 0x77;
    panel->items[*count].bottom = (*(ScreenRecords **)&g_space_env)->gauges[i].y + 0x11;
    panel->items[*count].text = "DEBUG: Gauge";
    if (((*(ScreenRecords **)&g_space_env)->gauges[i].flags & 0x40) != 0)
      panel->items[*count].callback = (int)util_gauge_drag_speed;
    else
      panel->items[*count].callback = (int)util_gauge_drag_percent;
    (*count)++;
  }
}

/** @brief Adds one toggle switch to a window's item list.
 *  @note Mac TrekGame.ppc: 0x192df4.
 *  @note DOS VA 0x2a479, 291 bytes. */
void screenio_debug_toggle(ScreenPanel *panel, int index, int *count)
{
  ScreenToggle *record;
  record = &(*(ScreenRecords **)&g_space_env)->toggles[index];
  record->pressed = 0;
  record->time = 0;
  panel->items[*count].kind = 7;
  panel->items[*count].object = record;
  panel->items[*count].left = (*(ScreenRecords **)&g_space_env)->toggles[index].left;
  panel->items[*count].top = (*(ScreenRecords **)&g_space_env)->toggles[index].top;
  panel->items[*count].right = (*(ScreenRecords **)&g_space_env)->toggles[index].right;
  panel->items[*count].bottom = (*(ScreenRecords **)&g_space_env)->toggles[index].bottom;
  panel->items[*count].text = "DEBUG: Toggle";
  panel->items[*count].callback = (int)toggle_draw_pressed;
  (*count)++;
}

/** @brief Adds a page tag to a panel.
 *  @note DOS VA 0x2a59c, 307 bytes. */
void screenio_add_tag(ScreenPanel *panel, int index, int *count)
{
  ScreenTab *record;
  record = &(*(ScreenRecords **)&g_space_env)->tabs[index];
  record->pressed = 0;
  panel->items[*count].kind = 5;
  panel->items[*count].object = record;
  panel->items[*count].sound = (*(ScreenRecords **)&g_space_env)->sounds[3];
  panel->items[*count].left = (*(ScreenRecords **)&g_space_env)->tabs[index].left;
  panel->items[*count].top = (*(ScreenRecords **)&g_space_env)->tabs[index].top;
  panel->items[*count].right = (*(ScreenRecords **)&g_space_env)->tabs[index].right;
  panel->items[*count].bottom = (*(ScreenRecords **)&g_space_env)->tabs[index].bottom;
  panel->items[*count].text = "DEBUG: Tag";
  panel->items[*count].callback = 0;
  (*count)++;
}

/** @brief Adds one picture to a window's item list.
 *  @note Mac TrekGame.ppc: 0x192f34.
 *  @note DOS VA 0x2a6cf, 252 bytes. */
void screenio_debug_pic(ScreenPanel *panel, int index, int *count)
{
  panel->items[*count].kind = 6;
  panel->items[*count].object = &(*(ScreenRecords **)&g_space_env)->pictures[index];
  panel->items[*count].left = (*(ScreenRecords **)&g_space_env)->pictures[index].left;
  panel->items[*count].top = (*(ScreenRecords **)&g_space_env)->pictures[index].top;
  panel->items[*count].right = (*(ScreenRecords **)&g_space_env)->pictures[index].right;
  panel->items[*count].bottom = (*(ScreenRecords **)&g_space_env)->pictures[index].bottom;
  panel->items[*count].text = "DEBUG: Pic";
  panel->items[*count].callback = 0;
  (*count)++;
}

/** @brief Adds one button to a panel.
 *  @note Mac TrekGame.ppc: 0x192704.
 *  @note DOS VA 0x2a7cb, 335 bytes. */
void screenio_add_button(ScreenPanel *panel, int index, int *count)
{
  ScreenButton *record;
  record = &(*(ScreenRecords **)&g_space_env)->buttons[index];
  record->lit = 0;
  record->time = 0;
  panel->items[*count].kind = 1;
  panel->items[*count].object = record;
  panel->items[*count].sound = (*(ScreenRecords **)&g_space_env)->sounds[1];
  panel->items[*count].left = (*(ScreenRecords **)&g_space_env)->buttons[index].left;
  panel->items[*count].top = (*(ScreenRecords **)&g_space_env)->buttons[index].top;
  panel->items[*count].right = (*(ScreenRecords **)&g_space_env)->buttons[index].right;
  panel->items[*count].bottom = (*(ScreenRecords **)&g_space_env)->buttons[index].bottom;
  panel->items[*count].text = "DEBUG: Button";
  panel->items[*count].callback = (int)button_press;
  (*count)++;
}

/** @brief Adds one text button to a panel.
 *  @note DOS VA 0x2a91a, 365 bytes. */
void screenio_add_text_button(ScreenPanel *panel, int index, int *count)
{
  ScreenTextButton *record;
  record = &(*(ScreenRecords **)&g_space_env)->text_buttons[index];
  record->lit = 0;
  record->time = 0;
  record->menu = 0;
  record->item = 0;
  record->selectable = 0;
  record->text = 0;
  panel->items[*count].kind = 11;
  panel->items[*count].object = record;
  panel->items[*count].sound = (*(ScreenRecords **)&g_space_env)->sounds[1];
  panel->items[*count].left = (*(ScreenRecords **)&g_space_env)->text_buttons[index].left;
  panel->items[*count].top = (*(ScreenRecords **)&g_space_env)->text_buttons[index].top;
  panel->items[*count].right = (*(ScreenRecords **)&g_space_env)->text_buttons[index].right;
  panel->items[*count].bottom = (*(ScreenRecords **)&g_space_env)->text_buttons[index].bottom;
  panel->items[*count].text = "DEBUG: TxtButton";
  panel->items[*count].callback = (int)menu_button_press;
  (*count)++;
}

/** @brief Adds one sensor view to a window's item list.
 *  @note Mac TrekGame.ppc: 0x1931b8.
 *  @note DOS VA 0x2aa87, 268 bytes. */
void screenio_debug_sensor(ScreenPanel *panel, int index, int *count)
{
  panel->items[*count].kind = 9;
  panel->items[*count].object = &(*(ScreenRecords **)&g_space_env)->sensors[index];
  panel->items[*count].left = (*(ScreenRecords **)&g_space_env)->sensors[index].left;
  panel->items[*count].top = (*(ScreenRecords **)&g_space_env)->sensors[index].top;
  panel->items[*count].right = (*(ScreenRecords **)&g_space_env)->sensors[index].right;
  panel->items[*count].bottom = (*(ScreenRecords **)&g_space_env)->sensors[index].bottom;
  panel->items[*count].text = "DEBUG: Sensor";
  panel->items[*count].callback = 0;
  (*count)++;
}

/** @brief Links a range of panel items in a ring.
 *  @note DOS VA 0x2ab93, 101 bytes. */
void screenio_link_ring(ScreenPanel *panel, unsigned int lo, unsigned int hi)
{
  unsigned int i;
  for (i = lo; i <= hi - 1U; i++)
    panel->items[i].next_in_ring = &panel->items[i + 1];
  panel->items[hi].next_in_ring = &panel->items[lo];
}

/** @brief Releases the other items of a window's list when one is pressed, each by its type.
 *  @note Mac TrekGame.ppc: 0x193340.
 *  @note DOS VA 0x2abf8, 337 bytes. */
void screenio_undefined_item_type(ScreenItem *self)
{
  ScreenItem *cur;
  char *button_record;
  char *checkbox;
  char *text_button;
  cur = (ScreenItem *)self->next_in_ring;
  for (; cur != self; cur = (ScreenItem *)cur->next_in_ring) {
    if (cur->sound != 0) {
      if (!sound_is_playing(cur->sound))
        sound_play(cur->sound, sound_get_volume());
    }
    switch ((unsigned int)cur->kind) {
    case 1:
      button_record = (char *)cur->object;
      if (button_record[1] != (char)0) {
        *(int *)(button_record + 4) = 0;
        button_press(button_record);
      }
      break;
    case 10:
      checkbox = (char *)cur->object;
      if (*checkbox != (char)0) {
        *(int *)(checkbox + 0x18) = 0;
        checkbox_switch_off(checkbox);
      }
      break;
    case 11:
      text_button = (char *)cur->object;
      if (text_button[1] != (char)0) {
        *(int *)(text_button + 4) = 0;
        menu_button_press(text_button);
      }
      break;
    default:
      mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Undefined item type!", "..\\lib\\screenio.cpp", 0x45e);
      mono_print("ITEM ID %d\n", cur->kind);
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
void screenio_toggle_delegate(int button)

{
  *(bool *)(g_engineering_env + 0xac) = *(signed char *)(g_engineering_env + 0xac) == (signed char)'\0';
  if (*(signed char *)(g_engineering_env + 0xac) != (signed char)'\0') {
    *(undefined4 *)(button + 0x60) = *(undefined4 *)(*(int *)(g_engineering_env + 0x84) + 0x2c);
    *(undefined4 *)(button + 100) = *(undefined4 *)(*(int *)(g_engineering_env + 0x84) + 0x30);
  }
  else {
    *(undefined4 *)(button + 0x60) = *(undefined4 *)(*(int *)(g_engineering_env + 0x84) + 0x30);
    *(undefined4 *)(button + 100) = *(undefined4 *)(*(int *)(g_engineering_env + 0x84) + 0x2c);
  }
  toggle_draw_released(button);
  return;
}

