/** @file awayteam.cpp */


#include "colors.h"
#include "result_status.h"
#include "fatal.h"
#include "codes.h"
#include "keys.h"
#include "platform.h"
#include "types.h"
#include "char_class.h"
#include <math.h>
#include "classes.h"
#include "object.h"
#include "globals.h"
#include "clip_rect.h"
#include "runtime.h"
#include "adminmnu.h"
#include "ai.h"
#include "awaycurs.h"
#include "awayteam.h"
#include "config.h"
#include "converse.h"
#include "cpputils.h"
#include "crt.h"
#include "diff.h"
#include "energize.h"
#include "lowlevel.h"
#include "regions.h"
#include "resmgr.h"
#include "screen.h"
#include "sounds.h"
#include "sprite.h"
#include "sttng.h"
#include "talk.h"
#include "trace.h"
#include "tricord.h"
#include "trigger.h"
#include "util.h"
#include "viewscr.h"
#include "win.h"
#include "results.h"
#include "string_casts.h"
#include <stdlib.h>
#include "lists.h"
#include "away.h"
#include "newwins.h"
#include "panel.h"
#include "mono.h"
#include "object_codes.h"
#define WALK_DIRECTIONS 8               /**< headings a person can face */
#define AWAY_VERBS 4                    /**< buttons for the AwayVerbs */
#define ITEM_WINDOWS 6                  /**< inventory squares on the panel */
enum PhaserSetting { PHASER_LOW = 1, PHASER_MEDIUM = 2, PHASER_HIGH = 3 };
#define ROOM_BOTTOM 399                 /**< under this row of the screen are the controls */
/* How loud the background sound of a room is.  The number before it is the byte of the file from which it repeats. */
#define VOLUME_PERCENT(percent) (FULL_VOLUME * (percent) / 100)
#define UNITY_DEVICE_VOLUME 0x2fff
#define OBJECT_STATION_PROBE 0x40603      /**< the "strange machine" of the Mertens station: w_04 screen 6 */
#define MORASSIA_VOLUME 0x3000          /**< and of the other rooms that are not on Allanor */

/* Rectangles of the screen: left, top, right, bottom. */
#define PHASER_PANEL 0x19a, 0x191, 0x27f, 0x1a4   /**< the strip for the power of the phaser */
#define PHASER_SLIDER 2, 2, 0x12, 0x15   /**< its slider, inside the strip */
#define DIAGRAM_VIEW 0xfe, 0x1b, 0x27b, 0x165   /**< the diagram of the engineering screen */
#define DIAGRAM_STRIP 0xf5, 0x14, 0xf8, 0xc4   /**< the strip to its left */
#define TEXT_PANEL 0x3e, 0x186, 0xf0, 0x1dc   /**< the lower left panel of the tactical and engineering screens */
/** Makes the person of the action bar the selected one. */
#define SELECT_AWAY_PERSON() \
  g_vmstate->selectedId = g_away_person; \
  g_vmstate->selected = object_find(g_away_person)
/** Keeps a gauge's value within 0..maximum. */
#define CLAMP_GAUGE(maximum) \
  if (this->value > maximum) { \
    this->value = maximum; \
  } \
  if (this->value < 0) { \
    this->value = 0; \
  }
/** Restores the background and clips to the whole screen: the start of the debug drawings. */
#define DRAW_ON_WHOLE_SCREEN() \
  cpputils_update_rect(0, 0, g_screen_width - 1, g_screen_height - 1); \
  clip.left = clip.top = 0; \
  clip.right = g_screen_width - 1; \
  clip.bottom = g_screen_height - 1; \
  screen_set_clip(&clip)

extern MonoTemplate g_text_object_struct[];  /**< DOS 0x103b4c */

/** Framebuffer width in pixels (used for the clip span in result_general/result_ship). [asm] (DOS 0x105340) */
extern "C" int g_screen_width;  /**< DOS 0x105340 */

/** Framebuffer height in pixels. [asm] (DOS 0x105344) */
extern "C" int g_screen_height;  /**< DOS 0x105344 */

/** Main screen window record pumped by newwins_run_window_events (boot legal screen, energize effect, ...). [inf] (DOS 0x18aa44) */
extern NewwinsWindow g_main_window;  /**< DOS 0x18aa44 */

/** Set to 1 while a talk line is being shown, cleared afterwards. [inf] (DOS 0x1683c0) */
extern int g_replay_recording;  /**< DOS 0x1683c0 */

/** Master flag: non-zero when the sound driver is up and cues may be scheduled (g_unit_audio_enabled in globals.txt). [asm] (DOS 0x189558) */
extern char g_sound_enabled;  /**< DOS 0x189558 */

/** Ambient/background audio enabled flag checked in units_control_audio. [inf] (DOS 0x189559) */
extern char g_ambient_enabled;  /**< DOS 0x189559 */

#include "bridge_sounds.h"
#include "rooms.h"
#define PI 3.141592653589793
#define BAR_CELLS 10
#define HEALTH_BAR_HEIGHT 50
#define PARTY_SIZE 4
#define SLIDER_LEFT 414                  /**< the phaser's setting: a slider of 16 cells, */
#define SLIDER_CELL 14
#define SLIDER_LAST 15
#define SLIDER_LOW 4                     /**< off below this one, */
#define SLIDER_MEDIUM 8                  /**< low below this, */
#define SLIDER_HIGH 12                   /**< medium below this, then high */
#define ITEMS_STEP 10                    /**< the inventory's table grows by this many */
#define WORLD_TEXT_LENGTH 4
#define NUMBER_LENGTH 24
#define ANY_KEY 0xff
#define COLOR_REGION_OPEN 0xcf           /**< outlines of the regions, a debug aid */
#define COLOR_REGION_CLOSED 0xd0
/* Where each room's ambience starts again, in samples from its file's start. */
#define LOOP_ADAMB01 0xab40
#define LOOP_ADAMB03 0xae80
#define LOOP_ADAMB04 0xcbc0
#define LOOP_ADAMB08 0xa1c0
#define LOOP_ADAMB11 0xab40
#define LOOP_H3AMB01 0x162b0
#define LOOP_LBBIGFAR 0x3160
#define LOOP_LBBIGNR 0x4ebc
#define LOOP_LBCTNEAR 0x4896
#define LOOP_LBCTRFAR 0x4e9c
#define LOOP_POWERSTA 0xad80
#define LOOP_PROBROOM 0x5a00
#define LOOP_S5AMB01 0xa7c0
#define LOOP_S5AMB03 0xeb80
#define LOOP_S5AMB04 0xb778
#define LOOP_S5AMB05 0x9a00
#define LOOP_S5AMB06 0xb0c0
#define LOOP_S5AMB07 0xb980
#define LOOP_S5AMB08 0x13388
#define LOOP_UDAMB01 0x4c00
#define LOOP_UDAMB02 0x6c32
#define LOOP_UDAMB06 0x7a40
#define LOOP_UDAMB09 0x62c0
#define LOOP_UDAMB12 0x5c80
#define LOOP_ZOOBIRDS 0x1b1ee
#define LOOP_ZOODESRT 0x8b82
#define LOOP_ZOOLAB 0x5b9c
#define LOOP_ZOOSULFR 0x419c
#define LOOP_ZOOSWAMP 0x5c08
#define LOOP_ZOOTREE 0x548e

enum AnimationFrame { FRAME_FIRST, FRAME_SECOND, FRAME_THIRD };   /* PanelAnimation::frame */
#define GAUGE_BOXES 10                   /**< of the gauges GAUGE_WIDE and GAUGE_TEN */
#define WIDE_BOX 12
#define TEN_BOX 10
#define SEGMENTS 20                      /**< of a per cent gauge, five per cent each */
#define SEGMENT_PERCENT 5
#define SEGMENT_WIDTH 6
#define BAR_HEIGHT 15

/* Places on the screen: left, top, right, bottom (or left, top). */
#define CONTROL_PANEL 0, 400, 639, 479           /**< everything below the picture */
#define ADMIN_BUTTON 0, 0x1a5, 0x2d, 0x1df
#define PORTRAIT 0x32, 0x1aa, 0x62, 0x1dd
#define LOOK_BUTTON 0x6c, 0x1a8, 0x93, 0x1c2
#define TALK_BUTTON 0x6c, 0x1c3, 0x93, 0x1dc
#define USE_BUTTON 0x94, 0x1a8, 0xbc, 0x1c2
#define WALK_BUTTON 0x94, 0x1c3, 0xbc, 0x1dc
#define COMMUNICATOR_BUTTON 0xbf, 0x1ab, 0xe7, 0x1da
#define ITEM_1 0xf2, 0x1ab, 0x125, 0x1da         /**< the inventory bar */
#define ITEM_2 0x128, 0x1ab, 0x15b, 0x1da
#define ITEM_3 0x15e, 0x1ab, 0x191, 0x1da
#define ITEM_4 0x1da, 0x1ab, 0x20d, 0x1da
#define ITEM_5 0x210, 0x1ab, 0x243, 0x1da
#define ITEM_6 0x246, 0x1ab, 0x279, 0x1da
#define ITEMS_BACK_BUTTON 0x19d, 0x1ab, 0x1b5, 0x1db
#define ITEMS_ON_BUTTON 0x1b6, 0x1ab, 0x1ce, 0x1db
#define STATUS_LINE 0, 0x192, 0x199, 0x1a2
#define LEFT_PICTURE 0x86, 0x13a
#define LEFT_PICTURE_AREA 0x86, 0x13a, 0xf5, 0x1a2
#define RIGHT_PICTURE 0xfe, 0x13a
#define RIGHT_PICTURE_AREA 0xfe, 0x13a, 0x16d, 0x1a2
#define DIALOG_CENTRE 0x140, 200
#define ITEM_WINDOWS 6                  /**< places of the inventory bar */

/** Pictures of the away screen's archive. */
enum AwayPicture {
  PIC_PERSON_PANEL, PIC_ADMIN, PIC_ADMIN_PRESSED, PIC_PHASER_FIRST, PIC_ITEMS_DOWN = 6,
  PIC_ITEMS_DOWN_PRESSED, PIC_ITEMS_DOWN_DISABLED, PIC_ITEMS_UP, PIC_ITEMS_UP_PRESSED,
  PIC_ITEMS_UP_DISABLED, PIC_EMPTY_ITEM, PIC_LOOK, PIC_LOOK_SELECTED, PIC_WALK, PIC_WALK_SELECTED,
  PIC_TALK, PIC_TALK_SELECTED, PIC_USE, PIC_USE_SELECTED, PIC_WALK_DISABLED, PIC_PHASER_PANEL
};
#define PHASER_SLIDER_UNITS 0x32       /**< clock units between two redraws of the phaser setting: 6 a second */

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


/** The music played on beaming down to a world: one of the tracks first..last. */
struct ArrivalMusic {
  char *file_format;             /**< the file name, with %d for the track */
  int first;
  int last;
};
/** The arrival music of worlds 1 to 7. */
extern ArrivalMusic g_arrival_music[7];  /**< DOS 0x1597e4 */

/** Click lock flag in awayteam_handle_action_event. [inf] (DOS 0x20fca8) */
extern int g_away_click_lock;  /**< DOS 0x20fca8 */

/** Away-mission flag tested in away_ui_build. [inf] (DOS 0x20fcd0) */
extern MonoMenu *g_away_debug_menu;  /**< DOS 0x20fcd0 */

/** Linked list of away-mission objects walked by away_mission_loop. [inf] (DOS 0x2115c8) */
extern ListNode *g_delayed_actions;  /**< DOS 0x2115c8 */

/** Two rows of the health bar, which is 5 pixels wide. */
#define HEALTH_ROWS_BYTES (2 * 5)
extern char g_health_row_empty[12];          /**< DOS 0x15975c one row pair of the health bar (10 bytes) above the health */
extern char g_health_row_ok[12];             /**< DOS 0x159768 between the stun level and the health */
extern char g_health_row_stunned[12];        /**< DOS 0x159774 below the stun level */
extern char *g_away_contact_answers[];       /**< DOS 0x159780 */
/** Puts the tool in hand back into the inventory row. */
#define DESELECT_ITEM() \
  if (g_away_selected_item != 0) { \
    g_away_selected_item->sprite->show_sprite(); \
    awaycurs_install_cursor(0, -1); \
    g_away_selected_item = 0; \
  }
void awayteam_enable_walk(char enabled);
void awayteam_create_hud_windows(NewwinsWindow *screen);
void awayteam_show_panel_text(char *text);
void awayteam_select_person(int id);
int awayteam_current_person(void);


void dbgmenu_combat_enterprise_kill(void)

{
  char text [60];
  CTX event;
  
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
      sprintf(text,"NOTE: Object id %d\n", g_combat_state->target->object->id);
      mono_message(text);
    }
    else {
      BATTLE_EVENT(event, g_combat_state->player->object);
      ai_run_destroyed_script(&event);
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
      case PANEL_TOGGLE:
        panel_slider_reset(panel->items[i].toggle);
        break;
      case PANEL_BUTTON:
        panel_button_draw(panel->items[i].button);
        break;
      case PANEL_LABEL:
        label_draw(panel->items[i].label);
        break;
      case PANEL_SMALL_LABEL:
        label_draw_highlighted(panel->items[i].label);
        break;
      case PANEL_FRAME:
        awayteam_draw_frame(panel->items[i].frame);
        break;
      case PANEL_GAUGE:
        panel->items[i].gauge->draw();
        break;
      case PANEL_IMAGE:
        awayteam_draw_image_item(panel->items[i].image);
        break;
      case PANEL_LAMP:
        awayteam_draw_lamp(panel->items[i].lamp);
        break;
      case PANEL_ANIMATION:
        awayteam_draw_animated_image(panel->items[i].animation);
        break;
      case PANEL_CHECKBOX:
        color_box_draw(panel->items[i].checkbox);
        break;
      case PANEL_SENSOR:
        awayteam_draw_image_pair(panel->items[i].sensor);
        break;
      case PANEL_TEXT_BUTTON:
        panel_button_draw_text(panel->items[i].text_button);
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
      screen_draw_transparent(lamp->picture.left, lamp->picture.top, lamp->lit_image);
    }
    else {
      screen_draw_transparent(lamp->picture.left, lamp->picture.top, lamp->unlit_image);
    }
    screen_mark_dirty(lamp->picture.left, lamp->picture.top, lamp->picture.right, lamp->picture.bottom);
  }
}

/** @brief Draws two images side by side at fixed places (134,314) and (254,314).
 *  @note DOS VA 0x3143f, 141 bytes. */
void awayteam_draw_image_pair(PanelSensor *pair)
{
  if (pair->left_image != 0 && pair->right_image != 0) {
    screen_draw_transparent(LEFT_PICTURE, pair->left_image);
    screen_mark_dirty(LEFT_PICTURE_AREA);
    screen_draw_transparent(RIGHT_PICTURE, pair->right_image);
    screen_mark_dirty(RIGHT_PICTURE_AREA);
  }
}

/** Draws the picture of a button, up or pressed; a button without the picture is not drawn at all. */
#define DRAW_BUTTON_IMAGE() \
  if (button->pressed) { \
    if (button->pressed_image == 0) { \
      return; \
    } \
    screen_draw_transparent(button->picture.left, button->picture.top, button->pressed_image); \
  } \
  else { \
    if (button->image == 0) { \
      return; \
    } \
    screen_draw_transparent(button->picture.left, button->picture.top, button->image); \
  }

/** @brief Draws a panel button, up or pressed.
 *  @note Mac TrekGame.ppc: 0x185e80.
 *  @note DOS VA 0x315c7, 130 bytes.
 *  @note Looks out of place in this file, but its address is among this module's functions, so the original compiled it here. [asm] */
void panel_button_draw(PanelButton *button)
{
  DRAW_BUTTON_IMAGE();
  screen_mark_dirty(button->picture.left, button->picture.top, button->picture.right, button->picture.bottom);
}

/** @brief Draws a panel button with its text; the text moves right when there is an icon.
 *  @note DOS VA 0x31649, 262 bytes.
 *  @note Looks out of place in this file, but its address is among this module's functions, so the original compiled it here. [asm] */
void panel_button_draw_text(PanelTextButton *button)
{
  cpputils_fill_rect(button->picture.left + 1, button->picture.top + 1, button->picture.right, button->picture.bottom, 0);
  DRAW_BUTTON_IMAGE();
  if (button->text != 0) {
    screen_select_font(FONT_BLUE);
    if (button->selectable != 0) {
      screen_draw_string(button->text_x + 0xf, button->text_y, button->text);
    }
    else {
      screen_draw_string(button->text_x, button->text_y, button->text);
    }
  }
  screen_mark_dirty(button->picture.left, button->picture.top, button->picture.right, button->picture.bottom);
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
  screen_draw_vline(rect->left, rect->top, rect->bottom, COLOR_GREY_4);
  screen_draw_vline(rect->right, rect->top, rect->bottom, COLOR_GREY_4);
  screen_draw_hline(rect->top, rect->left, rect->right, COLOR_GREY_4);
  screen_draw_hline(rect->bottom, rect->left, rect->right, COLOR_GREY_4);
  screen_mark_dirty(rect->left - 1, rect->top - 1, rect->right + 1, rect->bottom + 1);
}

/** @brief Draws a label in the panel font.
 *  @note DOS VA 0x318a5, 120 bytes. */
void label_draw(PanelLabel *label)
{
  screen_save_text_state();
  screen_select_font(FONT_BLUE);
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
  screen_select_font(FONT_SMALL);
  screen_set_text_colors(COLOR_BLUE_5, 0);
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

/** @brief Blanks the diagram of the engineering screen and the strip to its left.
 *  @note DOS VA 0x3287c, 121 bytes. */
void engineering_clear_diagram(void)
{
  cpputils_fill_rect(DIAGRAM_VIEW, 0);
  cpputils_fill_rect(DIAGRAM_STRIP, 0);
  screen_mark_dirty(DIAGRAM_STRIP);
  screen_mark_dirty(DIAGRAM_VIEW);
}

/** @brief Draws a text in the panel font and marks 100 by 20 pixels as changed.
 *  @note DOS VA 0x328f5, 87 bytes. */
void awayteam_draw_panel_text(int x, int y, char *text)
{
  screen_save_text_state();
  screen_select_font(FONT_BLUE);
  screen_draw_string(x, y, text);
  screen_restore_text_state();
  screen_mark_dirty(x, y, x + 100, y + 0x14);
}

/** @brief Shows a text in the lower left panel at once.
 *  @note DOS VA 0x3294c, 99 bytes. */
void awayteam_show_panel_text(char *text)
{
  if (text != 0) {
    cpputils_fill_rect(TEXT_PANEL, 0);
    awayteam_draw_panel_text(0x3e, 400, text);
    screen_mark_dirty(TEXT_PANEL);
    screen_update_frame();
  }
}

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
  cpputils_fill_rect(window->rect.left, window->rect.top, window->rect.right, window->rect.bottom, COLOR_BLACK);
  if (g_away_status_text != 0) {
    screen_save_text_state();
    screen_select_font(FONT_BLUE);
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
    for (i = 0; i < ITEM_WINDOWS; i = i + 1) {
      g_away_item_windows[i]->flags |= WIN_REDRAW;
    }
  }
}

/** @brief Shows the tools one slot later.
 *  @note DOS VA 0x39613, 76 bytes. */
int awayteam_inventory_scroll_down(void)
{
  if (g_away_first_item + (unsigned)ITEM_WINDOWS < g_away_items_used) {
    sound_play(g_bridge_sounds[SOUND_BUTTON], sound_get_volume());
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
        g_away_screen_window->flags |= WIN_MODAL;
      }
      else {
        g_away_screen_window->flags &= ~WIN_MODAL;
      }
    }
    if (can_call_ship != -1) {
      g_away_can_call_ship = can_call_ship;
    }
  }
}

void awayteam_start_arrival_track(void)

{
  char track_name [144];
  int world_index;
  int offset;
  int count;
  
  world_index = g_vmstate->world + -1;
  if ((world_index < 0) || (WORLD_UNITY_DEVICE < world_index)) {
    sttng_fatal_error(EXIT_INTERNAL_ERROR,"Internal Error\n",config_error_exit_code());
  }
  count = g_arrival_music[world_index].last - g_arrival_music[world_index].first + 1;
  offset = rand() % count;
  sprintf(track_name,g_arrival_music[world_index].file_format, g_arrival_music[world_index].first + offset);
  sounds_load_ambient_track(track_name,0,0,AMBIENT_VOLUME);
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
  screen_set_text_colors(ENG_ORANGE, 0);
  screen_select_font(FONT_TINY);
  screen_draw_text((short)x, (short)y, text);
}

/** @brief Takes a sprite off its path. [inf]
 *  @note DOS VA 0x3cc74, 24 bytes.
 *  @note Looks out of place in this file: probably an inline function of a header, of which the compiler left one copy in the first module that used it. [inf] */
void Sprite::stop_walk()
{
  this->state &= ~(SPRITE_STOPPED | SPRITE_WAITING);
}

/** @brief Holds a sprite on its path. [inf]
 *  @note DOS VA 0x3cc8c, 24 bytes.
 *  @note Looks out of place in this file: probably an inline function of a header, of which the compiler left one copy in the first module that used it. [inf] */
void Sprite::pause_walk()
{
  this->state |= SPRITE_STOPPED;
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

    if (mono_prompt("Which ship id?", 0, text, WORLD_TEXT_LENGTH) != 0) {
      ship = atoi(text);
      if (ship < 0 || ship > (g_combat_state)->ship_count) {
        mono_message("ERROR: Illegal ship type");
      }
      else {
        flag = &g_combat_state->ships[ship]->tactics->tracing;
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
    switch (image->frame) {
    case FRAME_FIRST:
      screen_draw_transparent(image->left, image->top, image->frames[0]);
      break;
    case FRAME_SECOND:
      screen_draw_transparent(image->left, image->top, image->frames[1]);
      break;
    case FRAME_THIRD:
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
void Gauge::draw_icons()
{
  unsigned i;

  CLAMP_GAUGE(10);
  for (i = 0; i < this->value; i++) {
    screen_draw_transparent(this->left + i * 10, this->top, this->image);
    screen_draw_vline(this->left + 1 + i * 10, this->top, this->top + 0x12, 0);
    screen_draw_vline(this->left + 11 + i * 10, this->top, this->top + 0x12, 0);
  }
  screen_draw_hline(this->top - 1, this->left, this->left + 0x67, 0);
  screen_draw_hline(this->top - 2, this->left, this->left + 0x67, 0);
  screen_draw_hline(this->top, this->left, this->left + 0x67, 0);
  screen_draw_hline(this->top + 0x12, this->left, this->left + 0x67, 0);
  screen_draw_hline(this->top + 0x11, this->left, this->left + 0x67, 0);
  if (this->value < BAR_CELLS) {
    for (i = this->value; i < BAR_CELLS; i++) {
      cpputils_fill_rect(this->left + i * 10, this->top, this->left + 9 + i * 10, this->top + 15, 0);
      cpputils_fill_rect(this->left + 1 + i * 10, this->top, this->left + 8 + i * 10, this->top + 14, COLOR_GREY_4);
    }
  }
  if (this->marker != 0) {
    screen_draw_vline(this->left + this->marker * 10, this->top, this->top + 0x11, COLOR_BLUE_5);
    screen_draw_vline(this->left - 9 + this->marker * 10, this->top, this->top + 0x11, COLOR_BLUE_5);
    screen_draw_hline(this->top, this->left - 9 + this->marker * 10, this->left + this->marker * 10, COLOR_BLUE_5);
    screen_draw_hline(this->top + 0x11, this->left - 9 + this->marker * 10, this->left + this->marker * 10, COLOR_BLUE_5);
  }
}

/** @brief Draws a gauge of ten wide boxes (GAUGE_WIDE): those past the marker are greyed, those up to the value framed.
 *  @note DOS VA 0x31c7e, 444 bytes. */
void Gauge::draw_wide()
{
  unsigned i;

  if (this->marker > GAUGE_BOXES) {
    this->marker = GAUGE_BOXES;
  }
  if (this->marker < 0) {
    this->marker = 0;
  }
  CLAMP_GAUGE(GAUGE_BOXES);
  if (this->image != 0) {
    screen_draw_transparent(this->left, this->top, this->image);
  }
  for (i = this->marker; i < GAUGE_BOXES; i++) {
    cpputils_fill_rect(this->left + 2 + i * WIDE_BOX, this->top + 2, this->left + 10 + i * WIDE_BOX, this->top + 0x14, COLOR_GREY_2);
  }
  if (this->value != 0) {
    for (i = 0; i < this->value; i++) {
      screen_draw_vline(this->left + i * WIDE_BOX, this->top + 1, this->top + 0x16, COLOR_BLUE_7);
      screen_draw_vline(this->left + (i + 1) * WIDE_BOX, this->top + 1, this->top + 0x16, COLOR_BLUE_7);
      screen_draw_hline(this->top + 1, this->left + i * WIDE_BOX, this->left + (i + 1) * WIDE_BOX, COLOR_BLUE_7);
      screen_draw_hline(this->top + 0x16, this->left + i * WIDE_BOX, this->left + (i + 1) * WIDE_BOX, COLOR_BLUE_7);
    }
  }
}

/** @brief Draws a gauge of ten boxes (GAUGE_TEN) over its image: the boxes past the value are greyed, the marker's box framed.
 *  @note DOS VA 0x31e3a, 569 bytes. */
void Gauge::draw_ten()
{
  unsigned i;

  if (this->marker > GAUGE_BOXES) {
    this->marker = GAUGE_BOXES;
  }
  if (this->marker < 0) {
    this->marker = 0;
  }
  CLAMP_GAUGE(GAUGE_BOXES);
  if (this->image != 0) {
    screen_draw_transparent(this->left, this->top, this->image);
  }
  for (i = this->value; i < GAUGE_BOXES; i++) {
    cpputils_fill_rect(this->left + 1 + i * TEN_BOX, this->top + 1, this->left + 9 + i * TEN_BOX, this->top + 0x11, COLOR_GREY_4);
    cpputils_fill_rect(this->left + 2 + i * TEN_BOX, this->top + 2, this->left + 8 + i * TEN_BOX, this->top + 0x10, COLOR_GREY_7);
    cpputils_fill_rect(this->left + 3 + i * TEN_BOX, this->top + 3, this->left + 7 + i * TEN_BOX, this->top + 0xf, COLOR_GREY_5);
  }
  if (this->marker != this->value && this->marker > 0) {
    i = this->marker - 1;
    screen_draw_vline(this->left + i * TEN_BOX, this->top + 1, this->top + 0x11, COLOR_BLUE_5);
    screen_draw_vline(this->left + (i + 1) * TEN_BOX, this->top + 1, this->top + 0x11, COLOR_BLUE_5);
    screen_draw_hline(this->top + 1, this->left + i * TEN_BOX, this->left + (i + 1) * TEN_BOX, COLOR_BLUE_5);
    screen_draw_hline(this->top + 0x12, this->left + i * TEN_BOX, this->left + (i + 1) * TEN_BOX, COLOR_BLUE_5);
  }
}

/** @brief Draws a per cent gauge of twenty segments (GAUGE_SEGMENTS): the value behind, the marker's segments in front.
 *  @note DOS VA 0x32116, 374 bytes. */
void Gauge::draw_segments()
{
  unsigned i;
  int count;

  cpputils_fill_rect(this->left, this->top, this->left + 0x79, this->top + 0x13, 0);
  if (this->value != 0) {
    count = this->value / SEGMENT_PERCENT;
    for (i = 0; i < count; i++) {
      cpputils_fill_rect(this->left + i * SEGMENT_WIDTH, this->top, this->left + 6 + i * SEGMENT_WIDTH, this->top + 0x11, COLOR_BLUE_7);
    }
  }
  count = this->marker / SEGMENT_PERCENT;
  for (i = 0; i < count; i++) {
    cpputils_fill_rect(this->left + 1 + i * SEGMENT_WIDTH, this->top + 1, this->left + 5 + i * SEGMENT_WIDTH, this->top + 0x10, COLOR_BLUE_5);
  }
  if (count < SEGMENTS) {
    for (i = count; i < SEGMENTS; i++) {
      cpputils_fill_rect(this->left + 1 + i * SEGMENT_WIDTH, this->top + 1, this->left + 5 + i * SEGMENT_WIDTH, this->top + 0x10, COLOR_GREY_4);
    }
  }
}

/** @brief Draws a gauge in the style its flags ask for.  The plain one is a 120 pixel per cent bar with a pointer at the marker,
 *         and under it, with GAUGE_TARGET, a second bar for its target.
 *  @note DOS VA 0x3228c, 1520 bytes. */
void Gauge::draw()
{
  unsigned i;
  unsigned end;
  int full;
  int rest;
  float length;
  EngineeringUnit *target;

  CLAMP_GAUGE(100);
  if (this->marker > 100) {
    this->marker = 100;
  }
  if (this->marker < 0) {
    this->marker = 0;
  }
  if (this->flags & GAUGE_SEGMENTS) {
    this->draw_segments();
    screen_mark_dirty(this->left, this->top, this->left + 0x77, this->top + 0x13);
  }
  else if (this->flags & GAUGE_WIDE) {
    this->draw_wide();
    screen_mark_dirty(this->left, this->top, this->left + 0x7d, this->top + 0x19);
  }
  else if (this->flags & GAUGE_TEN) {
    this->draw_ten();
    screen_mark_dirty(this->left, this->top, this->left + 0x65, this->top + 0x13);
  }
  else {
    screen_draw_vline(this->left - 4, this->top, this->top + BAR_HEIGHT, COLOR_BLUE_5);
    screen_draw_vline(this->left - 3, this->top, this->top + BAR_HEIGHT, COLOR_BLUE_5);
    if (this->flags & GAUGE_ICONS) {
      this->draw_icons();
      screen_mark_dirty(this->left, this->top, this->left + 0x6c, this->top + 0x13);
    }
    else {
      screen_draw_transparent(this->left, this->top, this->image);
      full = this->value / SEGMENT_PERCENT;
      rest = this->value % SEGMENT_PERCENT;
      if (full < SEGMENTS) {
        for (i = full + 1; i < SEGMENTS; i++) {
          cpputils_fill_rect(this->left + i * SEGMENT_WIDTH, this->top, this->left + 4 + i * SEGMENT_WIDTH, this->top + BAR_HEIGHT, COLOR_GREY_4);
        }
        if (rest >= 0) {
          for (i = rest; i < SEGMENT_PERCENT; i++) {
            screen_draw_vline(this->left + full * SEGMENT_WIDTH + i, this->top, this->top + BAR_HEIGHT, COLOR_GREY_4);
          }
        }
      }
      if (this->value == 0) {
        screen_draw_vline(this->left - 2, this->top, this->top + BAR_HEIGHT, 0);
        screen_draw_vline(this->left - 1, this->top, this->top + BAR_HEIGHT, 0);
      }
      if (this->marker != 0) {
        length = this->marker / 100.0;
        length = length * 118.0;
        end = (int)length + this->left;
        if (end > this->left) {
          for (i = 0; i < 7; i++) {
            screen_draw_hline(this->top + i, this->left - 2, end, COLOR_BLUE_5);
          }
          if (this->left + 4 <= end) {
            screen_draw_hline(this->top + 6, this->left - 2, end - 5, COLOR_BLUE_1);
          }
          if (this->left + 3 < end) {
            screen_draw_hline(this->top + 6, end - 4, end, COLOR_BLUE_5);
          }
          if (this->left + 2 < end) {
            screen_draw_hline(this->top + 7, end - 3, end, COLOR_BLUE_5);
          }
          if (this->left + 1 < end) {
            screen_draw_hline(this->top + 8, end - 2, end, COLOR_BLUE_5);
          }
          if (end > this->left) {
            screen_draw_hline(this->top + 9, end - 1, end, COLOR_BLUE_5);
          }
        }
        screen_draw_vline(end, this->top, this->top + 10, COLOR_BLUE_6);
      }
      if (this->flags & GAUGE_TARGET) if (this->unit != 0) {
        target = this->unit;
        cpputils_fill_rect(this->left, this->top + 0x13, this->left + 4, this->top + 0x17, ENG_BLUE);
        end = target->stability / SEGMENT_PERCENT;
        if (end < 1) {
          end = 1;
        }
        for (i = 1; i <= end; i++) {
          cpputils_fill_rect(this->left + i * SEGMENT_WIDTH, this->top + 0x13, this->left + 4 + i * SEGMENT_WIDTH, this->top + 0x17, ENG_GREEN);
        }
        for (i = end; i < SEGMENTS; i++) {
          cpputils_fill_rect(this->left + i * SEGMENT_WIDTH, this->top + 0x13, this->left + 4 + i * SEGMENT_WIDTH, this->top + 0x17, ENG_RED);
        }
        screen_mark_dirty(this->left, this->top + 0x13, this->left + 0x77, this->top + 0x1a);
      }
      screen_mark_dirty(this->left, this->top, this->left + 0x77, this->top + 0x11);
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
  image->height = HEALTH_BAR_HEIGHT;
  out = image->pixels;
  for (row = 0; row < HEALTH_BAR_HEIGHT; row += 2) {
    percent = 100 - row * 100 / HEALTH_BAR_HEIGHT;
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
    FATAL_ERROR("current person not set!", "..\\objects\\awayteam.cpp", 0x135);
  }
  node = lists_find_node(g_vmstate->awayTeam, person);
  if (node == 0) {
    if (next == 0) {
      if (g_vmstate->awayTeam != 0) {
        next = 1;
        node = g_vmstate->awayTeam;
      }
    }
    else {
      node = g_vmstate->awayTeam;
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
        node = g_vmstate->awayTeam;
      }
      person = (Object *)node->data;
    } while (!((person->flags.packed & OBJ_ACTIVE) && (person->phaser->health > person->phaser->stun_health || node == start)));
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
  line = talk_stock_fail_line(action, g_away_person, result);
  if (line != 0) {
    talk_dispatch_line(g_vmstate->world, g_vmstate->teamLead, g_away_person, (char *)line, -1, -1, -1);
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
      awaycurs_depth_scale_at(REGION_NEAREST, walker->x, walker->y, &walker->region, 0);
      if (walker->region != -1) {
        for (entry = g_vmstate->lists[L_ACTION_SQUARES]; entry != 0; entry = entry->next) {
          square = (Object *)entry->data;
          if (walker->region == square->region && walker->sprite->has_path()) {
            if (walker->sprite != 0) {
              walker->sprite->pause_walk();
            }
            g_vmstate->selectedId = walker->id;
            g_vmstate->selected = walker;
            object_perform_action(square, ENT_USE, walker->id, -1, -1, -1);
            if (g_vmstate->leaving_screen) {
              break;
            }
#if defined(FIX_1995_BUGS)
            {   /* the action can load another room: the original goes on along the freed list */
              ListNode *left;
              for (left = g_vmstate->lists[L_ACTION_SQUARES]; left != 0 && left != entry; left = left->next) {}
              if (lists_nth(g_vmstate->awayTeam, index) != node || node->data != walker) return;
              if (left == 0 || left->data != square) {
                if (walker->sprite != 0) {
                  walker->sprite->stop_walk();
                }
                break;
              }
            }
#endif
            if (walker->sprite != 0) {
              walker->sprite->stop_walk();
            }
          }
        }
      }
    }
  }
  if (!(g_vmstate->selected->flags.packed & OBJ_ACTIVE) || g_vmstate->selected->screen != g_vmstate->screen) {
    awayteam_current_person_set(1);
  }
  if (g_vmstate->selected == 0 || !(g_vmstate->selected->phaser->health > g_vmstate->selected->phaser->stun_health)) {
    awayteam_current_person_set(1);
  }
  heal_time = g_game_clock - SECONDS(15);
  entry = g_vmstate->awayTeam;
  while (entry != 0) {
    person = (Object *)entry->data;
    if (person->phaser->health <= person->phaser->stun_health) {
      if (person->phaser->health >= 0) {
        person->state = PERSON_STUNNED;
        if ((int)person->phaser->last_heal_time < heal_time) {
          person->phaser->health++;
          person->phaser->last_recovery_time = person->phaser->last_heal_time = g_game_clock;
          if (person->phaser->health > person->phaser->stun_health) {
            person->phaser->stunned = 0;
          }
        }
      }
      else {
        person->state = PERSON_DEAD;
      }
    }
    else if (person->phaser->health < person->phaser->max_health) {
      person->state = PERSON_HURT;
    }
    else {
      person->state = PERSON_WELL;
    }
    entry = entry->next;
  }
  entry = g_vmstate->stunnedCrew;
  if (entry != 0) {
    while (entry != 0) {
      person = (Object *)entry->data;
      if (person->phaser != 0 && person->phaser->health <= person->phaser->stun_health) {
        if ((int)person->phaser->last_heal_time < heal_time && person->phaser->health > 0) {
          person->phaser->health++;
          person->phaser->last_recovery_time = person->phaser->last_heal_time = g_game_clock;
          if (person->phaser->health > person->phaser->stun_health && person->screen == g_vmstate->screen) {
            entry = entry->next;
            person->move_with_result(1);
            person->state = PERSON_HURT;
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
#if defined(FIX_1995_BUGS)
      if (!sprite) continue;      /* carried when the game was saved; DOS reads address 0x25 */
#endif
      if (!(sprite->flags & WIN_HIDDEN)) {
        if (object->universe.x != -1 && object->universe.y != -1) {
          left = object->universe.x;
          top = object->universe.y;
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
  for (i = 0; i < PARTY_SIZE; ++i) {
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
  if (this->talk[TALK_LAST] == '-') {
    end = &this->talk[TALK_LAST - 1];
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
    sprintf(g_away_status_buffer, "%s %s %s %s", verb, this->name, preposition, target->name);
  }
  else {
    sprintf(g_away_status_buffer, "%s %s", verb, this->name);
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
      sprintf(g_away_status_buffer, "%s %s", g_away_verb_names[g_away_verb], object->name);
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

  if (mouse->y > ROOM_BOTTOM) {
    return EVENT_PASS_ON;
  }
  object = awayteam_pick_object(mouse);
  if (object == 0 || object->walkType == WALK_HOT_SPOT || object->walkType == WALK_ACTION_SQUARE) {
    g_away_status_buffer[0] = 0;
    g_away_status_text = 0;
    g_away_status_window->flags |= WIN_REDRAW;
    g_away_hover_id = -1;
    if (g_away_verb == VERB_WALK) {
      awaycurs_select_cursor(g_away_verb, awaycurs_depth_scale_at(REGION_WALKABLE_ONLY, mouse->x, mouse->y, 0, 0));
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
          sprintf(g_away_status_buffer, "%s %s", g_away_verb_names[g_away_verb], object->name);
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
      awaycurs_select_cursor(object->exitCursor + CURSOR_EXIT_0, 0);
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

/** Marks what was used in the result of an action; a tricorder that found nothing also hums. */
#define ADD_ITEM_FAILURE(result) \
  if (g_away_selected_item != 0) { \
    if (g_away_selected_item->id == OBJECT_TRICORDER && !(result & RESULT_RAN)) { \
      result |= FAIL_TRICORDER; \
      if (g_away_tricorder_sound == 0) { \
        g_away_tricorder_sound = sound_load_sample("tricordr.rac", 0, 0); \
      } \
      if (!sound_is_playing(g_away_tricorder_sound)) { \
        sound_play(g_away_tricorder_sound, sound_get_volume()); \
      } \
    } \
    else { \
      result |= FAIL_OTHER_OBJECT; \
    } \
  } \
  else { \
    result &= ~FAIL_OTHER_OBJECT; \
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
  unsigned char untouched_after_tool_mode[3];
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
        if (mouse->y > ROOM_BOTTOM) {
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
        SELECT_AWAY_PERSON();
        result = object_perform_action(g_vmstate->teamLead, ENT_GET, g_away_person, target_id, mouse->x, mouse->y);
        if (result != 0) {
          awayteam_say_fail_line(result, ENT_GET);
        }
      }
      else {
        Object *hit = awayteam_pick_object(mouse);
        if (hit != 0) {
          if (hit == g_vmstate->teamLead) {
            target_id = g_away_selected_item != 0 ? g_away_selected_item->id : -1;
            g_vmstate->selected->queue_op(QUEUE_FLUSH);
            SELECT_AWAY_PERSON();
            result = object_perform_action(g_vmstate->teamLead, ENT_USE, g_away_person, target_id, mouse->x, mouse->y);
            if (g_away_selected_item != 0) {
              result |= FAIL_OTHER_OBJECT;
            }
            else {
              result &= ~FAIL_OTHER_OBJECT;
            }
            awayteam_say_fail_line(result, 0);
          }
          else {
            target_id = hit->id;
            if (g_vmstate->teamLead != 0) {
              g_vmstate->selected->queue_op(QUEUE_FLUSH);
              SELECT_AWAY_PERSON();
              result = object_perform_action(g_vmstate->teamLead, ENT_USE, g_away_person, target_id, mouse->x, mouse->y);
              ADD_ITEM_FAILURE(result);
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
    if (press->y > ROOM_BOTTOM) {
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
      if (!g_vmstate->startup.no_walking) {
        g_vmstate->selected->queue_op(QUEUE_FLUSH);
        SELECT_AWAY_PERSON();
        if (picked->walkType == WALK_HOT_SPOT && picked->width > 1) {
          result = object_perform_action(0, ACTION_WALK, g_away_person, -1, mouse->x, mouse->y);
        }
        else {
          result = object_perform_action(picked, ACTION_WALK, g_away_person, tool_id, mouse->x, mouse->y);
        }
        if (result != 0) {
          awayteam_say_fail_line(result, ACTION_WALK);
        }
      }
      else if (picked->walkType == WALK_HOT_SPOT) {
        g_vmstate->selected->queue_op(QUEUE_FLUSH);
        SELECT_AWAY_PERSON();
        result = object_perform_action(picked, ENT_USE, g_away_person, tool_id, mouse->x, mouse->y);
        if (result != 0) {
          awayteam_say_fail_line(result, 0);
        }
      }
      break;
    case VERB_LOOK:
      g_vmstate->selected->queue_op(QUEUE_FLUSH);
      if (g_vmstate->startup.no_walking && g_vmstate->teamLead->walkType == WALK_HOT_SPOT) {
        SELECT_AWAY_PERSON();
        object_perform_action(g_vmstate->teamLead, ENT_USE, g_away_person, -1, mouse->x, mouse->y);
      }
      else {
        SELECT_AWAY_PERSON();
        result = object_perform_action(g_vmstate->teamLead, ENT_LOOK, g_away_person, -1, mouse->x, mouse->y);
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
        g_vmstate->selected->queue_op(QUEUE_FLUSH);
        SELECT_AWAY_PERSON();
        result = object_perform_action(picked, ENT_USE, g_away_person, g_away_selected_item->id, mouse->x, mouse->y);
        ADD_ITEM_FAILURE(result);
        awayteam_say_fail_line(result, 0);
      }
      break;
    case VERB_TALK:
      tool_id = g_away_selected_item != 0 ? g_away_selected_item->id : -1;
      g_vmstate->selected->queue_op(QUEUE_FLUSH);
      SELECT_AWAY_PERSON();
      result = object_perform_action(g_vmstate->teamLead, ACTION_TALK, g_away_person, tool_id, mouse->x, mouse->y);
      if (result != 0) {
        awayteam_say_fail_line(result, ACTION_TALK);
      }
      break;
    }
  }
  else {
    if (g_away_verb == VERB_WALK) {
      if (!g_vmstate->startup.no_walking) if (g_vmstate->selected->flags.packed & OBJ_ACTIVE) {
        g_vmstate->selected->queue_op(QUEUE_FLUSH);
        SELECT_AWAY_PERSON();
        result = object_perform_action(picked, ACTION_WALK, g_away_person, -1, mouse->x, mouse->y);
        if (result != 0) {
          awayteam_say_fail_line(result, ACTION_WALK);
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
    g_away_verb_buttons[VERB_WALK].image = g_away_images->entry(PIC_WALK);
    g_away_verb_buttons[VERB_WALK].window->flags &= ~WIN_DISABLED;
  }
  else {
    if (g_away_verb == VERB_WALK) {
      g_away_verb = VERB_LOOK;
    }
    g_away_verb_buttons[VERB_WALK].image = g_away_verb_buttons[VERB_WALK].selected_image = g_away_images->entry(PIC_WALK_DISABLED);
    g_away_verb_buttons[VERB_WALK].window->flags |= WIN_DISABLED | WIN_REDRAW;
  }
}

/** @brief Draws the phaser slider: three frames in turn.
 *  @note DOS VA 0x3898c, 116 bytes. */
int awayteam_draw_phaser_slider(NewwinsWindow *window)
{
  g_away_phaser_frame = (g_away_phaser_frame + 1) % 3;
  screen_draw_image_clipped(window->rect.left + 8, window->rect.top + 10, g_away_images->entry(g_away_phaser_frame + PIC_PHASER_FIRST));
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
    g_away_phaser_row = (mouse->x - SLIDER_LEFT) / SLIDER_CELL;
  }
  if (g_away_phaser_row > SLIDER_LAST) {
    g_away_phaser_row = SLIDER_LAST;
  }
  g_away_phaser_slider->inner.left = g_away_phaser_row * SLIDER_CELL + 2;
  g_away_phaser_slider->inner.top = 2;
  g_away_phaser_slider->inner.right = (g_away_phaser_row + 1) * SLIDER_CELL + 3;
  g_away_phaser_slider->inner.bottom = 21;
  g_away_phaser_slider->rect = g_away_phaser_slider->inner;
  g_away_phaser_slider->flags |= WIN_MOVED;
  if (input != 0) {
    if (g_away_phaser_row < SLIDER_LOW) {
      g_vmstate->phaserSetting = 0;
    }
    else if (g_away_phaser_row < SLIDER_MEDIUM) {
      g_vmstate->phaserSetting = PHASER_LOW;
      g_away_status_text = "Phaser on low setting";
    }
    else if (g_away_phaser_row < SLIDER_HIGH) {
      g_vmstate->phaserSetting = PHASER_MEDIUM;
      g_away_status_text = "Phaser on medium setting";
    }
    else {
      g_vmstate->phaserSetting = PHASER_HIGH;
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
  if (choice != ADMIN_CLOSED) {
    if (SCREEN_ARG_BITS(choice)) {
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
  sound_play(g_away_combadge_sound, sound_get_volume());
  {
  QuestionWindow *question = new ("..\\objects\\awayteam.cpp", 0x553)
      QuestionWindow(DIALOG_CENTRE, "Do you wish to contact the ship?", g_away_contact_answers, OBJECT_COMMUNICATOR, 0);
  answer = newwins_run_window_events(question, RUN_LOOP_RESTING);
  delete question;
  }
  if (answer == 0) {
    Object *badge = object_find(OBJECT_COMMUNICATOR);
    SELECT_AWAY_PERSON();
    object_perform_action(badge, ENT_USE, g_away_person, -1, -1, -1);
    return 0;
  }
  return EVENT_DONE;
}

/** @brief Draws the four verb buttons, the current one lit.
 *  @note DOS VA 0x38d5e, 218 bytes. */
int awayteam_draw_verbs(NewwinsWindow *window, WinHandler *handler, WinInput *input)
{
  int verb;

  for (verb = 0; verb < AWAY_VERBS; ++verb) {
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
  if (g_away_verb == VERB_WALK && g_vmstate->startup.no_walking) {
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

  if (g_away_screen_window->flags & WIN_MODAL) {
    return result;
  }
  if (handler->event == WIN_KEY) {
    WinInput *press = input;
    key = press->key;
    if (IS_LETTER_OR_DIGIT(key)) {
      key = toupper(key);
    }
  }
  else if (handler->event == WIN_RIGHT_PRESS) {
    switch (g_away_verb) {
    case VERB_LOOK:
      key = 'U';
      break;
    case VERB_USE:
      if (!g_vmstate->startup.no_walking) {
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
    if (!g_vmstate->startup.no_walking) {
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
      if (icon->get_flags() & SPRITE_SHOWN) {
        if (g_away_selected_item == 0 && g_away_verb == VERB_LOOK && g_away_items[g_away_first_item + handler->arg].id == OBJECT_TRICORDER) {
          tricord_run(g_vmstate->world, TRICORD_NO_ENTRY);
        }
        else if ((g_away_selected_item != 0 && g_away_verb == VERB_USE) || g_away_verb == VERB_LOOK) {
          awayteam_handle_action_event(0, 0, (WinInput *)object_find(g_away_items[g_away_first_item + handler->arg].id));
        }
        else {
          for (int i = g_away_first_item; i < g_away_items_used && g_away_first_item + (ITEM_WINDOWS - 1) > i; ++i) {
            if (!(g_away_items[i].sprite->get_flags() & SPRITE_SHOWN)) {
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
      if (!(icon->get_flags() & SPRITE_SHOWN)) {
        Object *target = object_find(g_away_items[g_away_first_item + handler->arg].id);
        SELECT_AWAY_PERSON();
        object_perform_action(target, ENT_USE, g_away_person, -1, mouse->x, mouse->y);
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
    sound_play(g_bridge_sounds[SOUND_BUTTON], sound_get_volume());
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
    if (i < g_away_first_item || g_away_first_item + ITEM_WINDOWS <= i) {
      icon->hide_sprite();
    }
    else if (i - g_away_first_item == handler->arg) {
      screen_draw_image(window->rect.left, window->rect.top, g_away_images->entry(PIC_EMPTY_ITEM));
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
    ENABLE_BUTTON(g_away_scroll_up);
  }
  if (g_away_first_item + (ITEM_WINDOWS + 1) <= g_away_items_used) {
    ENABLE_BUTTON(g_away_scroll_down);
  }
  else {
    if (!(g_away_scroll_down->flags & WIN_DISABLED)) {
      awaycurs_cursor_stack(0);
    }
    g_away_scroll_down->flags |= WIN_DISABLED | WIN_REDRAW;
  }
  if (i == g_away_items_used || g_away_first_item + (ITEM_WINDOWS - 1) == i) {
    screen_draw_image(window->rect.left, window->rect.top, g_away_images->entry(PIC_EMPTY_ITEM));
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
    items = (AwayItem *)util_alloc_zeroed_array(size_t((g_away_items_used + ITEMS_STEP) * sizeof(AwayItem)), "..\\objects\\awayteam.cpp", 0x6b9);
    if (g_away_items_used != 0) {
      memcpy(items, g_away_items, g_away_items_used * sizeof(AwayItem));
    }
    g_away_items_size += ITEMS_STEP;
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
  if (id == OBJECT_PHASER) {
    if (!(g_away_phaser_panel == 0 || g_away_phaser_slider != 0)) {
      delete g_away_phaser_panel;
      g_away_phaser_panel = new ("..\\objects\\awayteam.cpp", 0x6cc) NewwinsWindow(g_away_hud_window, PHASER_PANEL, 0);
      ADD_HANDLER(g_away_phaser_panel, handler, WIN_ENTER, 0, awayteam_phaser_hover);
      ADD_HANDLER(g_away_phaser_panel, handler, WIN_LEAVE, 1, awayteam_phaser_hover);
      ADD_HANDLER(g_away_phaser_panel, handler, WIN_PRESS, 0, awayteam_phaser_slide);
      ADD_HANDLER(g_away_phaser_panel, handler, WIN_DRAG, 0, awayteam_phaser_slide);
      g_away_phaser_slider = new ("..\\objects\\awayteam.cpp", 0x6d5) NewwinsWindow(g_away_phaser_panel, PHASER_SLIDER, 1);
      g_away_phaser_slider->flags |= WIN_CAPTURE;
      ADD_HANDLER(g_away_phaser_slider, handler, WIN_DRAW, 0, awayteam_draw_phaser_slider);
    }
  }
  items[g_away_items_used].id = id;
  items[g_away_items_used].always_zero = 0;
  icon = new ("..\\objects\\awayteam.cpp", 0x6dd) Sprite(newwins_icon_file(id), 0);
  items[g_away_items_used].sprite = icon;
  icon->hide_sprite();
  g_away_items_used++;
  g_away_first_item = g_away_items_used - ITEM_WINDOWS;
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
      if (id == OBJECT_PHASER) {
        delete g_away_phaser_panel;
        g_away_phaser_panel = new ("..\\objects\\awayteam.cpp", 0x70f) NewwinsWindow(g_away_hud_window, PHASER_PANEL, 0);
        g_away_phaser_slider = 0;
        newwins_run_window_events(g_away_phaser_panel, RUN_PLACE_WINDOWS);
        screen_draw_image(g_away_phaser_panel->inner.left + 1, g_away_phaser_panel->inner.top, g_away_images->entry(PIC_PHASER_PANEL));
      }
      break;
    }
  }
  if (g_away_first_item + ITEM_WINDOWS > g_away_items_used) {
    g_away_first_item = g_away_items_used - ITEM_WINDOWS;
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
  int untouched_after_handler;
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

  ADD_HANDLER(screen, handler, WIN_MOVE, 0, awayteam_screen_hover);
  ADD_HANDLER(screen, handler, WIN_RELEASE, 0, awayteam_handle_action_event);
  ADD_HANDLER(screen, handler, WIN_PRESS, 0, awayteam_handle_action_event);
  ADD_HANDLER(screen, handler, WIN_RIGHT_PRESS, ANY_KEY, awayteam_key);
  ADD_HANDLER(screen, handler, WIN_KEY, 0, awayteam_key);
  ADD_HANDLER(screen, handler, WIN_DRAG, 0, awayteam_screen_drag);
  g_away_person_window = new ("..\\objects\\awayteam.cpp", 0x734) NewwinsWindow(screen, CONTROL_PANEL, 0);
  screen_draw_image(g_away_person_window->inner.left, g_away_person_window->inner.top, g_away_images->entry(PIC_PERSON_PANEL));
  window = new ("..\\objects\\awayteam.cpp", 0x738) NewwinsButton(screen, ADMIN_BUTTON,
      g_away_images->entry(PIC_ADMIN), g_away_images->entry(PIC_ADMIN_PRESSED), g_away_images->entry(PIC_ADMIN), (void *)awayteam_open_admin_menu);
  g_away_small_window = new ("..\\objects\\awayteam.cpp", 0x73f) NewwinsWindow(screen, PORTRAIT, 0);
  g_away_small_window->rect = g_away_small_window->inner;
  ADD_HANDLER(g_away_small_window, handler, WIN_PRESS, 0, awayteam_next_person);
  g_away_verb_buttons[VERB_LOOK].window = new ("..\\objects\\awayteam.cpp", 0x745) NewwinsWindow(screen, LOOK_BUTTON, 0);
  g_away_verb_buttons[VERB_LOOK].image = g_away_images->entry(PIC_LOOK);
  g_away_verb_buttons[VERB_LOOK].selected_image = g_away_images->entry(PIC_LOOK_SELECTED);
  ADD_HANDLER(g_away_verb_buttons[VERB_LOOK].window, handler, WIN_PRESS, VERB_LOOK, awayteam_verb_click);
  ADD_HANDLER(g_away_verb_buttons[VERB_LOOK].window, handler, WIN_DRAW, VERB_LOOK, awayteam_draw_verbs);
  g_away_verb_buttons[VERB_TALK].window = new ("..\\objects\\awayteam.cpp", 0x74c) NewwinsWindow(screen, TALK_BUTTON, 0);
  g_away_verb_buttons[VERB_TALK].image = g_away_images->entry(PIC_TALK);
  g_away_verb_buttons[VERB_TALK].selected_image = g_away_images->entry(PIC_TALK_SELECTED);
  ADD_HANDLER(g_away_verb_buttons[VERB_TALK].window, handler, WIN_PRESS, VERB_TALK, awayteam_verb_click);
  ADD_HANDLER(g_away_verb_buttons[VERB_TALK].window, handler, WIN_DRAW, VERB_TALK, awayteam_draw_verbs);
  g_away_verb_buttons[VERB_USE].window = new ("..\\objects\\awayteam.cpp", 0x753) NewwinsWindow(screen, USE_BUTTON, 0);
  g_away_verb_buttons[VERB_USE].image = g_away_images->entry(PIC_USE);
  g_away_verb_buttons[VERB_USE].selected_image = g_away_images->entry(PIC_USE_SELECTED);
  ADD_HANDLER(g_away_verb_buttons[VERB_USE].window, handler, WIN_PRESS, VERB_USE, awayteam_verb_click);
  ADD_HANDLER(g_away_verb_buttons[VERB_USE].window, handler, WIN_DRAW, VERB_USE, awayteam_draw_verbs);
  g_away_verb_buttons[VERB_WALK].window = new ("..\\objects\\awayteam.cpp", 0x75a) NewwinsWindow(screen, WALK_BUTTON, 0);
  g_away_verb_buttons[VERB_WALK].image = g_away_images->entry(PIC_WALK);
  g_away_verb_buttons[VERB_WALK].selected_image = g_away_images->entry(PIC_WALK_SELECTED);
  ADD_HANDLER(g_away_verb_buttons[VERB_WALK].window, handler, WIN_PRESS, VERB_WALK, awayteam_verb_click);
  ADD_HANDLER(g_away_verb_buttons[VERB_WALK].window, handler, WIN_DRAW, VERB_WALK, awayteam_draw_verbs);
  window = new ("..\\objects\\awayteam.cpp", 0x762) NewwinsWindow(screen, COMMUNICATOR_BUTTON, 0);
  ADD_HANDLER(window, handler, WIN_PRESS, 0, awayteam_contact_ship);
  i = 0;
  g_away_item_windows[i++] = new ("..\\objects\\awayteam.cpp", 0x767) NewwinsWindow(screen, ITEM_1, 0);
  g_away_item_windows[i++] = new ("..\\objects\\awayteam.cpp", 0x768) NewwinsWindow(screen, ITEM_2, 0);
  g_away_item_windows[i++] = new ("..\\objects\\awayteam.cpp", 0x769) NewwinsWindow(screen, ITEM_3, 0);
  g_away_item_windows[i++] = new ("..\\objects\\awayteam.cpp", 0x76a) NewwinsWindow(screen, ITEM_4, 0);
  g_away_item_windows[i++] = new ("..\\objects\\awayteam.cpp", 0x76b) NewwinsWindow(screen, ITEM_5, 0);
  g_away_item_windows[i++] = new ("..\\objects\\awayteam.cpp", 0x76c) NewwinsWindow(screen, ITEM_6, 0);
  for (i = 0; i < sizeof(g_away_item_windows) / sizeof(g_away_item_windows[0]); ++i) {
    ADD_HANDLER(g_away_item_windows[i], handler, WIN_PRESS, i, awayteam_inventory_click);
    ADD_HANDLER(g_away_item_windows[i], handler, WIN_RELEASE, i, awayteam_inventory_click);
    ADD_HANDLER(g_away_item_windows[i], handler, WIN_DRAW, i, awayteam_draw_inventory_slot);
    ADD_HANDLER(g_away_item_windows[i], handler, WIN_ENTER, i, awayteam_inventory_hover);
    ADD_HANDLER(g_away_item_windows[i], handler, WIN_LEAVE, 0, 0);
  }
  window = new ("..\\objects\\awayteam.cpp", 0x776) NewwinsWindow(screen, g_away_person_window->inner.left, g_away_person_window->inner.top,
      g_away_item_windows[0]->inner.left - 1, g_screen_height - 1, 0);
  ADD_HANDLER(window, handler, WIN_ENTER, 0, awayteam_phaser_hover);
  ADD_HANDLER(window, handler, WIN_LEAVE, 1, awayteam_phaser_hover);
  g_away_scroll_up = new ("..\\objects\\awayteam.cpp", 0x77d) NewwinsButton(screen, ITEMS_BACK_BUTTON,
      g_away_images->entry(PIC_ITEMS_UP), g_away_images->entry(PIC_ITEMS_UP_PRESSED), g_away_images->entry(PIC_ITEMS_UP_DISABLED), (void *)awayteam_inventory_scroll_up);
  g_away_scroll_down = new ("..\\objects\\awayteam.cpp", 0x782) NewwinsButton(screen, ITEMS_ON_BUTTON,
      g_away_images->entry(PIC_ITEMS_DOWN), g_away_images->entry(PIC_ITEMS_DOWN_PRESSED), g_away_images->entry(PIC_ITEMS_DOWN_DISABLED), (void *)awayteam_inventory_scroll_down);
  g_away_phaser_slider = 0;
  g_away_phaser_panel = new ("..\\objects\\awayteam.cpp", 0x789) NewwinsWindow(screen, PHASER_PANEL, 0);
  for (i = 0; i < g_away_items_used; ++i) {
    if (g_away_items[i].id == OBJECT_PHASER) {
      ADD_HANDLER(g_away_phaser_panel, handler, WIN_ENTER, 0, awayteam_phaser_hover);
      ADD_HANDLER(g_away_phaser_panel, handler, WIN_LEAVE, 1, awayteam_phaser_hover);
      ADD_HANDLER(g_away_phaser_panel, handler, WIN_PRESS, 0, awayteam_phaser_slide);
      ADD_HANDLER(g_away_phaser_panel, handler, WIN_DRAG, 0, awayteam_phaser_slide);
      g_away_phaser_slider = new ("..\\objects\\awayteam.cpp", 0x794) NewwinsWindow(g_away_phaser_panel, PHASER_SLIDER, 1);
      g_away_phaser_slider->flags |= WIN_CAPTURE;
      ADD_HANDLER(g_away_phaser_slider, handler, WIN_DRAW, 0, awayteam_draw_phaser_slider);
      break;
    }
  }
  if (g_away_phaser_slider == 0) {
    screen_draw_image(g_away_phaser_panel->inner.left + 1, g_away_phaser_panel->inner.top, g_away_images->entry(PIC_PHASER_PANEL));
  }
  g_away_status_window = new ("..\\objects\\awayteam.cpp", 0x79e) NewwinsWindow(screen, STATUS_LINE, 0);
  ADD_HANDLER(g_away_status_window, handler, WIN_DRAW, &g_away_status_text, awayteam_draw_status_line);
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
        ((Object *)0)->queue_op(QUEUE_RUN);
      }
      if (!g_vmstate->leaving_screen) {
        object_timer_tick();
      }
      if (!g_vmstate->leaving_screen) {
        if (g_vmstate->hintLevel == 0) {
          awaycurs_idle_chatter();
        }
      }
    }
    g_away_in_world_tick = 0;
  }
  if (g_vmstate->world == 0 || g_vmstate->world == WORLD_ENTERPRISE) {
    if (g_vmstate->screen == SCREEN_ENDING) {
      return SCREEN_WITH_ARG(SCREEN_ENDING, g_vmstate->nextEntrance);
    }
    return 0;
  }
  return EVENT_PASS_ON;
}

/** @brief Draws the away screen: the HUD, the current crew member and the cursor's description; adds the Debug menu the first time.
 *  @note DOS VA 0x3b13f, 589 bytes. */
#if defined(FIX_1995_BUGS)
int g_away_from_saved_game;             /**< the next away screen is that of a game that was just loaded */
#endif
void away_ui_build(void)
{
  WinInput mouse;

  if (g_away_person_window != 0) {
    screen_draw_image(g_away_person_window->rect.left, g_away_person_window->rect.top, g_away_images->entry(PIC_PERSON_PANEL));
    if (g_away_phaser_slider != 0) {
      g_away_phaser_slider->flags |= WIN_REDRAW | WIN_CAPTURE;
    }
    else {
      screen_draw_image(g_away_phaser_panel->rect.left + 1, g_away_phaser_panel->rect.top, g_away_images->entry(PIC_PHASER_PANEL));
    }
    screen_mark_dirty(0, 0, g_screen_width - 1, g_screen_height - 1);
    awayteam_redraw_inventory();
    awayteam_draw_verbs(0, 0, 0);
    if (g_vmstate->selectedId != -1) {
      awayteam_current_person_set(0);
    }
    g_away_person_window->flags |= WIN_REDRAW;
    g_vmstate->teamLead = 0;
    if (g_away_verb == VERB_WALK && g_vmstate->startup.no_walking) {
      g_away_verb = VERB_USE;
      awayteam_verb_click(0, 0, 0);
    }
#if defined(FIX_1995_BUGS)
    if (g_away_from_saved_game) {       /* the menu opens only in a room that is not locked, but the room's record can still say that it is */
      g_vmstate->startup.events_hidden = 0;
      g_away_from_saved_game = 0;
    }
#endif
    awayteam_set_combadge_state(g_vmstate->startup.events_hidden, g_vmstate->startup.can_call_ship);
    mouse_poll((MouseState *)&mouse);
    awayteam_screen_hover(g_away_person_window, 0, &mouse);
  }
  if (g_away_debug_menu == 0 && g_mono_screen != 0) {
    g_away_debug_menu = mono_menu_add("Debug", 0, 0x0);
    g_away_polys_label = mono_menu_add("Toggle Polys   OFF", (void *)awayteam_toggle_polys_on, g_away_debug_menu);
    g_away_objs_label = mono_menu_add("Toggle Objs    OFF", (void *)awayteam_toggle_objs_on, g_away_debug_menu);
    g_away_bitmaps_label = mono_menu_add("Toggle Bitmaps OFF", (void *)awayteam_toggle_bitmaps_on, g_away_debug_menu);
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
    switch (room) {
    case ALLANOR_ARRIVAL_ZONE:
    case ALLANOR_ROOM_2:
      sounds_load_ambient_track("adamb01.rac", 1, LOOP_ADAMB01, VOLUME_PERCENT(25));
      return;
    case ALLANOR_WATER_ROOM:
      sounds_load_ambient_track("adamb03.rac", 1, LOOP_ADAMB03, VOLUME_PERCENT(20));
      return;
    case ALLANOR_MAINTENANCE:
    case ALLANOR_BIG_DOOR:
    case ALLANOR_ROBOT_CHARGER:
    case ALLANOR_CHODAK_MEETING:
      sounds_load_ambient_track("adamb04.rac", 1, LOOP_ADAMB04, VOLUME_PERCENT(25));
      return;
    case ALLANOR_TRANSPORTER:
    case ALLANOR_HALLWAY:
    case ALLANOR_SECURITY_CHAMBER:
    case ALLANOR_MAIN_COMPUTER:
      sounds_load_ambient_track("adamb08.rac", 1, LOOP_ADAMB08, VOLUME_PERCENT(20));
      return;
    case ALLANOR_HALL_OF_RECORDS:
      sounds_load_ambient_track("adamb11.rac", 1, LOOP_ADAMB11, VOLUME_PERCENT(20));
      return;
    default:
      sounds_load_ambient_track("adamb11.rac", 1, LOOP_ADAMB11, VOLUME_PERCENT(20));
      return;
    }
    break;
  case WORLD_MORASSIA:
    switch (room) {
    case MORASSIA_LEFT_PATHWAYS:
    case MORASSIA_RIGHT_PATHWAYS:
    case MORASSIA_SHUTTLE_DOCK:
    case MORASSIA_QUARANTINE_SHELTER:
      sounds_load_ambient_track("zoobirds.rac", 1, LOOP_ZOOBIRDS, MORASSIA_VOLUME);
      return;
    case MORASSIA_CONSTABLES_OFFICE:
    case MORASSIA_BANTER_FLAGS:
      sounds_load_ambient_track("zootree.rac", 1, LOOP_ZOOTREE, MORASSIA_VOLUME);
      return;
    case MORASSIA_LABORATORY:
      sounds_load_ambient_track("zoolab.rac", 1, LOOP_ZOOLAB, MORASSIA_VOLUME);
      return;
    case MORASSIA_CANYON_BIOTOPE:
      sounds_load_ambient_track("zoodesrt.rac", 1, LOOP_ZOODESRT, MORASSIA_VOLUME);
      return;
    case MORASSIA_BOGFOREST_BIOTOPE:
      sounds_load_ambient_track("zooswamp.rac", 1, LOOP_ZOOSWAMP, MORASSIA_VOLUME);
      return;
    case MORASSIA_MARINE_BIOTOPE:
      sounds_load_ambient_track("zoosulfr.rac", 1, LOOP_ZOOSULFR, MORASSIA_VOLUME);
      return;
    case MORASSIA_POWER_GRID:
      sounds_load_ambient_track("powersta.rac", 1, LOOP_POWERSTA, MORASSIA_VOLUME);
      return;
    default:
      sounds_load_ambient_track("zoobirds.rac", 1, LOOP_ZOOBIRDS, MORASSIA_VOLUME);
      return;
    }
    break;
  case WORLD_MERTENS:
    switch (room) {
    case MERTENS_AMPHITHEATER_LEFT:
    case MERTENS_UPPER_SHAFT:
    case MERTENS_AMPHITHEATER_RIGHT:
      sounds_load_ambient_track("lbbigfar.rac", 1, LOOP_LBBIGFAR, AMBIENT_VOLUME);
      return;
    case MERTENS_LOWER_SHAFT: {
      int probe_active;  /**< Selects the activated probe-room ambience. */
      Object *probe = object_find(OBJECT_STATION_PROBE);
      if (probe->flags.packed & OBJ_ACTIVE) {
        probe_active = 1;
      }
      else {
        probe_active = 0;
      }
      if (probe_active) {
        sounds_load_ambient_track("probroom.rac", 1, LOOP_PROBROOM, AMBIENT_VOLUME);
      }
      else {
        sounds_load_ambient_track("lbbignr.rac", 1, LOOP_LBBIGNR, AMBIENT_VOLUME);
      }
      return;
    }
    case MERTENS_TRANSPORTER:
    case MERTENS_STATION_ADMIN:
    case MERTENS_TRANSPORTER_PANEL:
    case MERTENS_LIFE_SUPPORT_PANEL:
      sounds_load_ambient_track("lbctrfar.rac", 1, LOOP_LBCTRFAR, AMBIENT_VOLUME);
      return;
    case MERTENS_ENGINEERING_LEFT:
    case MERTENS_ENGINEERING_RIGHT:
    case MERTENS_POWER_SHUTOFF_PANEL:
    case MERTENS_CORE_JETTISON_PANEL:
    default:
      sounds_load_ambient_track("lbctnear.rac", 1, LOOP_LBCTNEAR, AMBIENT_VOLUME);
      return;
    }
    break;
  case WORLD_FRIGIS:
    switch (room) {
    case FRIGIS_TWIN_PYRAMIDS:
    case FRIGIS_FAR_PYRAMID:
      sounds_load_ambient_track("s5amb01.rac", 1, LOOP_S5AMB01, VOLUME_PERCENT(25));
      return;
    case FRIGIS_DISCIPLINE_TEMPLE:
      sounds_load_ambient_track("s5amb03.rac", 1, LOOP_S5AMB03, VOLUME_PERCENT(25));
      return;
    case FRIGIS_FLOOR_PUZZLE:
      sounds_load_ambient_track("s5amb04.rac", 1, LOOP_S5AMB04, VOLUME_PERCENT(25));
      return;
    case FRIGIS_FIFTH_SCROLL_ROOM:
      sounds_load_ambient_track("s5amb05.rac", 1, LOOP_S5AMB05, VOLUME_PERCENT(25));
      return;
    case FRIGIS_CHANTER_TEMPLE:
      sounds_load_ambient_track("s5amb06.rac", 1, LOOP_S5AMB06, VOLUME_PERCENT(25));
      return;
    case FRIGIS_SEEKER_TEMPLE:
      sounds_load_ambient_track("s5amb07.rac", 1, LOOP_S5AMB07, VOLUME_PERCENT(25));
      return;
    case FRIGIS_ADVICE:
      sounds_load_ambient_track("s5amb08.rac", 1, LOOP_S5AMB08, VOLUME_PERCENT(25));
      return;
    default:
      sounds_load_ambient_track("s5amb08.rac", 1, LOOP_S5AMB08, VOLUME_PERCENT(25));
      return;
    }
    break;
  case WORLD_UNITY_DEVICE:
    switch (room) {
    case UNITY_EXTERIOR_BAY:
      sounds_load_ambient_track("udamb01.rac", 1, LOOP_UDAMB01, UNITY_DEVICE_VOLUME);
      return;
    case UNITY_INTERIOR_BAY:
      sounds_load_ambient_track("udamb02.rac", 1, LOOP_UDAMB02, UNITY_DEVICE_VOLUME);
      return;
    case UNITY_TESTING_CHAMBER:
      sounds_load_ambient_track("udamb06.rac", 1, LOOP_UDAMB06, UNITY_DEVICE_VOLUME);
      return;
    case UNITY_CONTROL_TOWER:
      sounds_load_ambient_track("udamb09.rac", 1, LOOP_UDAMB09, UNITY_DEVICE_VOLUME);
      return;
    case UNITY_FIELD_GENERATOR:
      sounds_load_ambient_track("udamb12.rac", 1, LOOP_UDAMB12, UNITY_DEVICE_VOLUME);
      return;
    default:
      sounds_load_ambient_track("h3amb01.rac", 1, LOOP_H3AMB01, UNITY_DEVICE_VOLUME);
      return;
    }
    break;
  case WORLD_HORST_III:
    sounds_load_ambient_track("h3amb01.rac", 1, LOOP_H3AMB01, AMBIENT_VOLUME);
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
    if (g_away_phaser_redraw_time < g_game_clock) {
      g_away_phaser_slider->flags |= WIN_REDRAW;
      g_away_phaser_redraw_time = g_game_clock + PHASER_SLIDER_UNITS;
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
  Sprite *sprites[4];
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
  g_vmstate->selected = object_find(g_away_person);
  newwins_run_window_events(&g_main_window, RUN_PLACE_WINDOWS);
  if (beam_in != 0) {
    g_away_phaser_row = 0;
    g_vmstate->phaserSetting = 0;
    for (node = g_vmstate->awayTeam; node != 0; node = node->next) {
      if (((Object *)node->data)->sprite != 0) {
        sprites[count++] = ((Object *)node->data)->sprite;
      }
      else {
        mono_print("Object no tengo uno sprite.");
      }
    }
    energize_run_sprite_effect(sprites, count, 0, 0, 0);
    awayteam_start_arrival_track();
    awayteam_ambience_tick();
  }
  awayteam_current_person_set(0);
  ADD_HANDLER(g_away_hud_window, handler, WIN_POLL, 0, awayteam_screen_tick);
  g_away_screen_window = new ("..\\objects\\awayteam.cpp", 0xa14) NewwinsWindow(&g_main_window, 0, 0, 0, 0, 0);
  ADD_HANDLER(g_away_screen_window, handler, WIN_POLL, 0, awayteam_world_tick);
  awaycurs_idle_cursor_timer(0);
  awaycurs_select_cursor(g_away_verb, 0);
  newwins_run_window_events(&g_main_window, RUN_ONCE);
  away_ui_build();
  do {
    awayteam_phaser_slide(0, 0, 0);
    for (node = g_delayed_actions; node != 0; node = node->next) {
      QueuedAction *action = (QueuedAction *)node->data;
      if (action->type == ACTION_WALK) {
        Point16 destination;
        destination.x = action->x;
        destination.y = action->y;
        Object *walker = object_find(action->object);
        if (walker->walk_to(&destination, (void *)object_walk_done) == 0) {
          walker->queue_op(QUEUE_RUN_DELAYED);
        }
      }
    }
    result = newwins_run_window_events(g_away_hud_window, RUN_LOOP);
    if (SCREEN_CODE(result) == SCREEN_ENDING) {
      break;
    }
  } while (SCREEN_ARG_BITS(result) && g_vmstate->world < LAST_AWAY_WORLD + 1);
  if (g_away_combadge_sound != 0) {
    sound_free_sample(g_away_combadge_sound);
    g_away_combadge_sound = 0;
  }
  if (g_away_unused_sound != 0) {
    sound_free_sample(g_away_unused_sound);
    g_away_unused_sound = 0;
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
extern FacingStep g_facing_steps[WALK_DIRECTIONS];   /**< DOS 0x15978c: eight 45-degree sectors */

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
    angle = atan(dy / dx) * 180.0 / PI;
    if (dx >= 0)
      angle += 90 /* degrees */;
    else
      angle += 270;
  }
  else
    angle = dy > 0.0 ? 180 : 0;
  for (i = 0; i < WALK_DIRECTIONS; i++)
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

  if (g_mono_screen != 0) {
    if (mono_prompt("Which object ?", 0, text, NUMBER_LENGTH) == 0) {
      return;
    }
  }
  else {
    return;
  }
  sscanf(text, "%x", &id);
  object = object_find(id);
  g_away_bitmaps_on ^= 1;
  if (object != 0) {
    mono_window_from_template(g_text_object_struct, (char *)object);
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
  itoa(region->id, text, 10);
  awayteam_draw_debug_label(text, (short)((right - left) / 2 + left), (short)((bottom - top) / 2 + top));
}

/** @brief Debug overlay: draws a walk path.
 *  @note DOS VA 0x3c724, 219 bytes. */
void awayteam_draw_path(int count, PathPoint *path)
{
  int i;
  ClipRect clip;
  void *screen_data;

  DRAW_ON_WHOLE_SCREEN();
  screen_data = g_vmstate->screenData;
  screen_mark_dirty(0, 0, g_screen_width - 1, g_screen_height - 1);
  for (i = 0; i < count - 1; i++) {
    screen_draw_line(path[i].x, path[i].y, path[i + 1].x, path[i + 1].y, COLOR_RED_0);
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

  DRAW_ON_WHOLE_SCREEN();
  regions = g_vmstate->screenData;
  for (i = 0; i < regions->count; i++) {
    count = regions->regions[i].shape->count;
    open = regions_flag_ptr(regions->regions[i].id);
    for (j = 0; j < count; j++) {
      screen_draw_line(regions->regions[i].shape->points[j].x, regions->regions[i].shape->points[j].y,
                                  regions->regions[i].shape->points[(j + 1) % count].x, regions->regions[i].shape->points[(j + 1) % count].y,
                                  *open == 1 ? COLOR_REGION_OPEN : COLOR_REGION_CLOSED);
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
  DRAW_ON_WHOLE_SCREEN();
  for (node = g_vmstate->lists[L_ON_SCREEN]; node != 0; node = node->next) {
    object = (Object *)node->data;
    sprite = object->sprite;
    left = sprite->rect.left;
    right = sprite->rect.right;
    top = sprite->rect.top;
    bottom = sprite->rect.bottom;
    screen_draw_line(left, top, right, top, COLOR_BLUE_6);
    screen_draw_line(left, bottom, right, bottom, COLOR_BLUE_6);
    screen_draw_line(left, top, left, bottom, COLOR_BLUE_6);
    screen_draw_line(right, top, right, bottom, COLOR_BLUE_6);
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
  DRAW_ON_WHOLE_SCREEN();
  for (node = g_vmstate->lists[L_ON_SCREEN]; node != 0; node = node->next) {
    object = (Object *)node->data;
    sprite = object->sprite;
    left = object->x - 3;
    top = object->y;
    right = left + 6;
    bottom = top;
    screen_draw_line(left, top, right, bottom, COLOR_BLUE_6);
    top = object->y - 3;
    left = object->x;
    bottom = top + 6;
    right = left;
    screen_draw_line(left, top, right, bottom, COLOR_BLUE_6);
  }
}

/** @brief Whether a crew member's sprite is walking a path.
 *  @note DOS VA 0x3cc3c, 56 bytes.
 *  @note Looks out of place in this file: probably an inline function of a header, of which the compiler left one copy in the first module that used it. [inf] */
int Sprite::has_path()
{
  return this->path != 0;
}

/* ---- the globals that this module owns ---- */
char g_health_row_empty[12] = {132, 132, 132, 132, 132, 128, 128, 128, 128, 128};
char g_health_row_ok[12] = {196, 196, 196, 196, 196, 128, 128, 128, 128, 128};
char g_health_row_stunned[12] = {162, 163, 163, 163, 162, 128, 128, 128, 128, 128};
char *g_away_contact_answers[3] = {"Hail", "Ignore"};
FacingStep g_facing_steps[WALK_DIRECTIONS] = {{22}, {68, 2}, {113, 3}, {158, 4}, {203, 6}, {248, 8}, {292, 9}, {338, 10}};
int g_away_locked_cursor = -1;
int g_away_hover_id = -1;
char *g_away_verb_names[4] = {"Look at", "Walk to", "Talk to", "Use"};
ArrivalMusic g_arrival_music[7] = {{0}, {"adint%02d.rac", 1, 4}, {"zoint%02d.rac", 1, 6}, {"lbint%02d.rac", 1, 3}, {"s5int%02d.rac", 1,
    4}, {"udint%02d.rac", 1, 2}, {"h3int%02d.rac", 1, 2}};
int g_away_click_lock;
int g_away_phaser_frame;
int g_away_in_world_tick;
int g_away_in_tick;
int g_away_phaser_redraw_time;
int g_away_polys_on;
int g_away_objs_on;
int g_away_bitmaps_on;
MonoMenu *g_away_debug_menu;
MonoMenu *g_away_objs_label;
MonoMenu *g_away_bitmaps_label;
MonoMenu *g_away_polys_label;
AwayVerbButton g_away_verb_buttons[4];
NewwinsWindow *g_away_item_windows[6];
NewwinsWindow *g_away_screen_window;
NewwinsWindow *g_away_status_window;
NewwinsWindow *g_away_person_window;
NewwinsWindow *g_away_hud_window;
char *g_away_status_text;
char g_away_status_buffer[0x34];
NewwinsWindow *g_away_phaser_slider;
NewwinsWindow *g_away_phaser_panel;
NewwinsWindow *g_away_small_window;
NewwinsWindow *g_away_scroll_up;
NewwinsWindow *g_away_scroll_down;
unsigned char g_away_use_started;
byte g_ambience_arrival_playing;
byte g_ambience_room_loaded;
byte g_ambience_arrival_started;
AudioSample *g_away_combadge_sound;
AudioSample *g_away_tricorder_sound;
AudioSample *g_away_unused_sound;
MrgFile *g_away_images;
Sprite *g_away_person_sprite;
short g_away_drag_x;
short g_away_drag_y;
unsigned char g_away_dragging;
unsigned char g_away_can_call_ship;
int g_away_person;
AwayVerb g_away_verb;
AwayItem *g_away_selected_item;
int g_away_items_size;
int g_away_first_item;
int g_away_items_used;
AwayItem *g_away_items;
int g_away_phaser_row;
