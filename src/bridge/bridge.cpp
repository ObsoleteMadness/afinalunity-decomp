/** @file bridge.cpp
 *  @brief Bridge screen, its callbacks, and crew and viewscreen sprites.
 *  The DOS reconstruction is verified with Watcom 10.0. Mac addresses identify reference routines.
 *  Check changes with tools/src/verify_trek.py bridge.cpp --strict. */

#include "colors.h"
#include "codes.h"
#include "hail.h"
#include "keys.h"
#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "sprite.h"
#include "newwins.h"
#include "resmgr.h"
#define BRIDGE_CREW 5                   /**< people who sit or stand on the bridge */
#define COURSE_ROWS 4                   /**< windows of the course panel */
#include "astro.h"
#include "astro_codes.h"
#include "panel.h"
#include "clip_rect.h"
#include "runtime.h"
#include "lists.h"
#include "adminmnu.h"
#include "awaycurs.h"
#include "bridge.h"
#include "converse.h"
#include "cpputils.h"
#include "crt.h"
#include "diff.h"
#include "fvfaudio.h"
#include "lowlevel.h"
#include "object.h"
#include "screen.h"
#include "sounds.h"
#include "speeches.h"
#include "talk.h"
#include "trigger.h"
#include "universe.h"
#include "util.h"
#include "viewscr.h"
#include "string_casts.h"
#include "object_codes.h"
/* The sprites that the main viewscreen shows (their numbers in sprite.lst). */
#define VIEW_AT_WARP 0x30b
#define VIEW_OPEN_SPACE 0x30f
#define VIEW_PLANET 0x336               /**< and the next one: a planet, in the colours of the system */
enum DoorAnimation { DOOR_OPENS = 1, DOOR_CLOSES = 3 };
#define MOST_OCCUPANTS 10               /**< the menu of the people in a room */

/* Rectangles of the screen: left, top, right, bottom. */
#define HOTSPOT_LABEL 0x1ec, 0x188, 0x251, 0x197   /**< the name of the place under the cursor */

/** Starts the conversation of the waiting hail and clears it. */
#define SPEAK_PENDING_HAIL() \
  sprintf(message, "@%d,%d,%d", 0x5f, g_pending_hail.conversation, g_pending_hail.situation); \
  g_pending_hail.conversation = -1; \
  g_pending_hail.type = -1; \
  speaker = g_pending_hail.object_id != -1 ? object_find(g_pending_hail.object_id) : 0; \
  talk_dispatch_line(WORLD_ENTERPRISE, speaker, 0, message, -1, -1, -1);
extern "C" void *g_frame_buffer;  /**< DOS 0x10534c */
extern char *g_voice_sector_alignment_lines[];  /**< DOS 0x159e2c */
extern PopupMenuRow g_bridge_door_menu[3];  /**< DOS 0x160c98: where the turbolift goes */

/** Framebuffer width in pixels (used for the clip span in result_general/result_ship). [asm] (DOS 0x105340) */
extern "C" int g_screen_width;  /**< DOS 0x105340 */

/** Framebuffer height in pixels. [asm] (DOS 0x105344) */
extern "C" int g_screen_height;  /**< DOS 0x105344 */

/** Sound volume setting (read by sound_get_volume / shiploop_get_sound_volume). Lives in the INI/options data area. [asm] (DOS 0x102ac4) */
extern int g_sound_volume;  /**< DOS 0x102ac4 */

/** Main screen window record pumped by newwins_run_window_events (boot legal screen, energize effect, ...). [inf] (DOS 0x18aa44) */
extern NewwinsWindow g_main_window;  /**< DOS 0x18aa44 */

/** Sprite list/manager passed to sprite_update_all. [inf] (DOS 0x20fa10) */
#include "sprite_table.h"

/** Current ship object compared against in the damage_* routines. [asm] (DOS 0x1896a8) */
extern SHIPUNIT *g_player_systems;  /**< DOS 0x1896a8 */

/** Script argument (0xffffffff = none) handed to the viewscreen/flight movie code. [inf] (DOS 0x167f8c) */
extern int g_viewscr_trigger_arg;  /**< DOS 0x167f8c */


/** Non-zero once the computer rectangle has been set. [inf] (DOS 0x210350) */
extern int g_course_pending;  /**< DOS 0x210350 */


/** List of tricorder log entries. [inf] (DOS 0x2114f0) */
extern ListNode *g_replay_list;  /**< DOS 0x2114f0 */

#include "bridge_sounds.h"
#include "screen_size.h"
#define DOOR_MENU_ITEMS 3
#define COURSE_WINDOWS 3
#define COLOR_UNUSED 0x80
#define BRIDGE_HOTSPOTS 11
#define VIEW_HEIGHT 364                  /**< the picture of the bridge; the panel lies below */
#define VIEW_COLORS 15                   /**< colours of the planet on the view screen that are chosen by chance, */
#define VIEW_COLORS_OFFSET 0x5c          /**< and where they are in its sprite's file */
#define ANIM_FIDGET 5                    /**< one time in four the second of the crew starts with it */
/* The voice line for an empty room: its group, subgroup and number. */
#define VOICE_NO_ANSWER 0xfe, 2, 0xa8
#define VOICE_ROOM_EMPTY 0xfe, 0, 0xa4
#define UNUSED_PLACE 0x60, 0x189         /**< speeches_say_line does nothing with these two */
enum CourseRow { COURSE_ROW_TOP, COURSE_ROW_MIDDLE, COURSE_ROW_BOTTOM };   /* the list of places on the bridge */
#define SECTOR_UNITS 20                  /**< galaxy units along one side of a sector */

/* Places on the screen: left, top, right, bottom (or left, top). */
#define COURSE_ROW_1 0xab, 0x1a7, 0x1d1, 0x1b6   /**< the list of courses */
#define COURSE_ROW_2 0xab, 0x1bb, 0x1d1, 0x1ca
#define COURSE_ROW_3 0xab, 0x1cf, 0x1d1, 0x1de
#define NAVIGATION_LINE 3, 0x183, 0x1d2, 0x1a0
#define SECTOR_FIELD 5, 0x187, 0xa1, 0x19a
#define WARP_FIELD 0xa4, 0x187, 0xf8, 0x19a
#define DESTINATION_FIELD 0xfb, 0x187, 0x1d2, 0x19a
#define SECTOR_TEXT 9, 0x18b
#define WARP_TEXT 0xa8, 0x18b
#define DESTINATION_TEXT 0xff, 0x18b
#define ADMIN_BUTTON 3, 0x1a5, 0x30, 0x1df
#define VIEWSCREEN_BUTTON 0x1e4, 0x1aa, 0x25c, 0x1d3
#define COURSE_UP_BUTTON 0x75, 0x1aa, 0xa4, 0x1c1
#define COURSE_DOWN_BUTTON 0x75, 0x1c2, 0xa4, 0x1d9
#define DOOR_MENU 0x1bf, 0x55

/** Pictures that the bridge borrows from the transporter room's archive. */
enum BridgeTransporterPicture {
  PIC_COURSE_UP, PIC_COURSE_UP_PRESSED, PIC_COURSE_UP_DISABLED, PIC_COURSE_DOWN, PIC_COURSE_DOWN_PRESSED,
  PIC_COURSE_DOWN_DISABLED, PIC_ADMIN = 18, PIC_ADMIN_PRESSED
};

/** The two texts of the button that switches the viewscreen (sensor.mrg). */
enum BridgePicture {
  PIC_BRIDGE_PRESSED, PIC_BRIDGE, PIC_VIEWSCREEN_PRESSED, PIC_VIEWSCREEN
};


/** Array of per-row button record pointers (flag +0x14 |= 4 highlights). [inf] (DOS 0x210908) */
/** The three rows of the travel list, and the line that says where the ship is going. */
#define BRIDGE_NAVIGATION 3
extern NewwinsWindow *g_bridge_course_windows[COURSE_ROWS];  /**< DOS 0x210908 */

/** Non-zero once the warp/impulse status line has been shown. [inf] (DOS 0x21096a) */
extern byte g_bridge_status_shown;  /**< DOS 0x21096a */

/** Word: current speed setting shown on the bridge. [inf] (DOS 0x210902) */
extern ushort g_bridge_course_blink;  /**< DOS 0x210902 */

#define BRIDGE_WARP_DIVISOR 100.0

#define BRIDGE_IMPULSE_DIVISOR 10.0


/** Bridge state flag tested in bridge_tick. [inf] (DOS 0x2108d8) */
extern int g_bridge_tick_busy;  /**< DOS 0x2108d8 */

/** The course windows are redrawn when this differs from g_bridge_panels_wanted: once, on the first tick. [asm] (DOS 0x160a90) */
extern int g_bridge_panels_shown;  /**< DOS 0x160a90 */

/** Nothing ever sets it: always 0. [asm] (DOS 0x2109c0) */
extern int g_bridge_panels_wanted;  /**< DOS 0x2109c0 */

/** Ticks of the bridge: the galaxy moves on every 25th. [asm] (DOS 0x160a8c) */
extern int g_bridge_tick_count;  /**< DOS 0x160a8c */

/** Cleared by bridge_loop/bridge_on_arrival. [inf] (DOS 0x210904) */
extern int g_bridge_journey_tick_deadline;  /**< DOS 0x210904 */

/** The Allegiance last announced. [asm] (DOS 0x210966) */
extern short g_bridge_allegiance;  /**< DOS 0x210968: allegiance of the sector the ship is in */

/** Word storing the speed setting. [inf] (DOS 0x210900) */
extern short g_bridge_speed_shown;  /**< DOS 0x210900 */

/** Bridge flag tested in bridge_on_arrival. [inf] (DOS 0x2108dc) */
extern int g_bridge_journey_started;  /**< DOS 0x2108dc */

/** Bridge flag tested in bridge_on_arrival. [inf] (DOS 0x210334) */
extern char *g_bridge_pending_log_text;  /**< DOS 0x210334 */

// Module-local names for the generated DOS globals used by the bridge.
/** Global bridge right door. [inf] (DOS 0x210940) */
extern Sprite *g_bridge_right_door;  /**< DOS 0x210940 */
/** Global bridge left door. [inf] (DOS 0x210944) */
extern Sprite *g_bridge_left_door;  /**< DOS 0x210944 */
/** Global bridge advice sprite. [inf] (DOS 0x210948) */
extern Sprite *g_bridge_advice_sprite;  /**< DOS 0x210948 */
/** Global bridge transporter resources. [inf] (DOS 0x21094c) */
extern MrgFile *g_bridge_transporter_resources;  /**< DOS 0x21094c */
/** Global bridge panel resources. [inf] (DOS 0x210950) */
extern MrgFile *g_bridge_panel_resources;  /**< DOS 0x210950 */
/** Global bridge viewscreen frame. [inf] (DOS 0x210954) */
extern Sprite *g_bridge_viewscreen_frame;  /**< DOS 0x210954 */
/** Global bridge viewscan sprite. [inf] (DOS 0x210958) */
extern Sprite *g_bridge_viewscan_sprite;  /**< DOS 0x210958 */
/** Global bridge viewscreen image. [inf] (DOS 0x21095c) */
extern Sprite *g_bridge_viewscreen_image;  /**< DOS 0x21095c */
/** Global bridge title sprite. [inf] (DOS 0x210960) */
extern Sprite *g_bridge_title_sprite;  /**< DOS 0x210960 */
/** Global bridge window. [inf] (DOS 0x210970) */
extern NewwinsWindow *g_bridge_window;  /**< DOS 0x210970 */
/** Global bridge view button. [inf] (DOS 0x210920) */
extern NewwinsButton *g_bridge_view_button;  /**< DOS 0x210920 */
/** Global bridge course up button. [inf] (DOS 0x210918) */
extern NewwinsButton *g_bridge_course_up_button;  /**< DOS 0x210918 */
/** Global bridge course down button. [inf] (DOS 0x21091c) */
extern NewwinsButton *g_bridge_course_down_button;  /**< DOS 0x21091c */
/** Global bridge course list. [inf] (DOS 0x2109b8) */
extern ListNode *g_travel_history;  /**< DOS 0x2109b8 */
/** Global bridge course scroll. [inf] (DOS 0x2109bc) */
extern int g_travel_cursor;  /**< DOS 0x2109bc */
/** Global bridge view animation. [inf] (DOS 0x160cb0) */
extern int g_bridge_view_animation;  /**< DOS 0x160cb0 */
/** Global bridge current sector. [inf] (DOS 0x2108fc) */
extern int g_bridge_current_sector;  /**< DOS 0x2108fc */
/** Global bridge sector cue. [inf] (DOS 0x21096c) */
extern AudioSample *g_bridge_sector_cue;  /**< DOS 0x21096c */

/** @brief Load the bridge button and tactical sound samples.
 *  @note [dec] DOS STTNG.OVL 0x5f33c.
 *  @note Mac TrekGame.ppc reference 0x176fa4.
 */
void bridge_load_sounds(void)
{
  g_bridge_sounds[SOUND_CLICK] = sound_load_sample("beep14.mac",0,0);
  g_bridge_sounds[SOUND_BUTTON] = sound_load_sample("softbop.mac",0,0);
  g_bridge_sounds[SOUND_BEEP_11] = sound_load_sample("beep11.mac",0,0);
  g_bridge_sounds[SOUND_SELECT] = sound_load_sample("beep7.mac",0,0);
  g_bridge_sounds[SOUND_TACTICAL] = sound_load_sample("tactical.mac",0,0);
  g_bridge_sounds[SOUND_LEVEL] = sound_load_sample("level21.mac",0,0);
  g_bridge_sounds[SOUND_BEEP_1] = sound_load_sample("beep1.mac",0,0);
  return;
}

/** @brief Release the seven cached bridge sound samples.
 *  @note [dec] DOS STTNG.OVL 0x5f3fc.
 *  @note Mac TrekGame.ppc reference 0x177074.
 */
void bridge_free_sounds(void)
{
  int sampleIndex;

  for (sampleIndex = 0; sampleIndex < BRIDGE_SOUND_COUNT; sampleIndex++) {
    if (g_bridge_sounds[sampleIndex] != 0) {
      sound_free_sample(g_bridge_sounds[sampleIndex]);
      g_bridge_sounds[sampleIndex] = 0;
    }
  }
  return;
}

/** One bridge hotspot table entry, also passed as the argument to its window handlers. */
struct BridgeHotspot {
  char *label;
  unsigned objectId;
  int x;
  int y;
  int width;
  int height;
  unsigned action;
  NewwinsWindow *window;
  unsigned priority;
};

extern BridgeHotspot g_bridge_hotspots[BRIDGE_HOTSPOTS];   /**< DOS 0x160a94 */

/** @brief Draw the label under the pointer and select its bridge cursor.
 *  @note [dec] DOS STTNG.OVL 0x5f459.
 *  @note Mac TrekGame.ppc reference 0x1770e4.
 */
int bridge_update_hover_label(NewwinsWindow *unusedWindow,WinHandler *event)
{
  BridgeHotspot *hotspot;

  screen_save_text_state();
  screen_select_font(FONT_BLUE);
  cpputils_fill_rect(HOTSPOT_LABEL,COLOR_BLACK);
  hotspot = (BridgeHotspot *)event->arg;
  if (hotspot != 0) {
    int textWidth = text_pixel_width(hotspot->label,strlen(hotspot->label));
    screen_draw_text(0x21f - textWidth / 2,0x188,hotspot->label);
    switch (hotspot->action) {
    case HOTSPOT_ADVICE:
    case HOTSPOT_CREW_1:
    case HOTSPOT_CREW_2:
    case HOTSPOT_CREW_3:
    case HOTSPOT_CREW_4:
      awaycurs_select_cursor(2,1);
      break;
    default:
      awaycurs_select_cursor(VERB_USE,1);
      break;
    }
  }
  else {
    awaycurs_select_cursor(-1,0);
  }
  screen_mark_dirty(HOTSPOT_LABEL);
  screen_restore_text_state();
  return EVENT_PASS_ON;
}

/** @brief Enable or disable the ten interactive bridge hotspots.
 *  @note [dec] DOS STTNG.OVL 0x5f566.
 *  @note Mac TrekGame.ppc reference 0x177210.
 */
void bridge_enable_hotspots(int disabled)
{
  uint hotspotIndex;

  for (hotspotIndex = 0; hotspotIndex < BRIDGE_HOTSPOTS - 1; hotspotIndex = hotspotIndex + 1) {
    if (disabled != 0) {
      g_bridge_hotspots[hotspotIndex].window->flags |= WIN_DISABLED;
    }
    else {
      g_bridge_hotspots[hotspotIndex].window->flags &= ~WIN_DISABLED;
    }
  }
  return;
}

/** @brief Toggle between the bridge and the full viewscreen display.
 *  @note [dec] DOS STTNG.OVL 0x5f5b1.
 *  @note Mac TrekGame.ppc reference 0x17727c.
 */
int bridge_toggle_viewscreen(NewwinsButton *button,WinHandler *event,int transition)
{
  int row;
  NewwinsButton *viewButton;
  void *releasedImage;
  void *pressedImage;
  int viewAnimation;

  viewButton = button;
  if (event->event == WIN_PRESS) {
    sound_play(g_bridge_sounds[SOUND_SELECT],sound_get_volume());
    while (sound_is_playing(g_bridge_sounds[SOUND_SELECT])) {
      sounds_service();
    }
    sounds_fade(FADE_OUT, FADE_SOUND | FADE_SCREEN);
  }
  memset(g_frame_buffer,COLOR_UNUSED,SCREEN_WIDTH * VIEW_HEIGHT);
  screen_mark_dirty(0,0,g_screen_width + -1,VIEW_HEIGHT - 1);
  screen_update_frame();
  if ((g_bridge_viewscreen_frame != 0) && ((g_bridge_viewscreen_frame->get_flags() & SPRITE_SHOWN) != 0)) {
    g_bridge_viewscreen_frame->hide_sprite();
    g_bridge_viewscan_sprite->hide_sprite();
    g_bridge_viewscreen_image->hide_sprite();
    for (row = 0; row < COURSE_ROWS; row = row + 1) {
      g_bridge_course_windows[row]->flags |= WIN_REDRAW;
    }
    cpputils_show_picture("bridge.rm", (transition != 0 ? PICTURE_KEEP_SCREEN : 0) | (PICTURE_PALETTE | PICTURE_128_COLOURS | PICTURE_RESET_PALETTE));
    bridge_create_crew_sprites();
    g_bridge_right_door->show_sprite();
    g_bridge_left_door->show_sprite();
    g_bridge_advice_sprite->show_sprite();
    releasedImage = g_bridge_panel_resources->entry(PIC_VIEWSCREEN);
    pressedImage = g_bridge_panel_resources->entry(PIC_VIEWSCREEN_PRESSED);
    viewButton->swap_images(&releasedImage,&pressedImage,0);
    viewButton->flags |= WIN_REDRAW;
    bridge_enable_hotspots(0);
    screen_mark_dirty(0,0,g_screen_width + -1,g_screen_height + -1);
  }
  else {
    if (g_bridge_title_sprite != 0) {
      delete g_bridge_title_sprite;
      g_bridge_title_sprite = 0;
    }
    byte *palette;
    if (g_ast_stat->moving != (signed char)'\0') {
      if (g_ast_stat->impulse == 0) {
        viewAnimation = VIEW_AT_WARP;
      }
      else {
        viewAnimation = VIEW_OPEN_SPACE;
      }
    }
    else {
      Object *ship = object_find(OBJECT_ENTERPRISE);
      if (ship != 0) {
        viewAnimation = ship->anim;
        if (viewAnimation == -1) {
          int system;
          astro_origin_kind(&system, &palette);
          if (system == -1) {
            viewAnimation = VIEW_OPEN_SPACE;
          }
          else {
            viewAnimation = 0;
          }
        }
      }
    }
    if (g_bridge_viewscreen_frame == 0) {
      g_bridge_right_door->hide_sprite();
      g_bridge_left_door->hide_sprite();
      g_bridge_viewscreen_frame = new ("..\\bridge\\bridge.cpp", 0x1a8) Sprite("viewscr.spr", 0);
      g_bridge_viewscreen_frame->set_layer(LAYER_VIEWSCREEN);
      g_bridge_viewscreen_frame->show_sprite();
      g_bridge_viewscan_sprite = new ("..\\bridge\\bridge.cpp", 0x1ac) Sprite("viewscan.spr", 0);
      g_bridge_viewscan_sprite->set_layer(LAYER_VIEWSCREEN - 1);
      g_bridge_viewscan_sprite->show_sprite();
    }
    if (viewAnimation != g_bridge_view_animation) {
      if (g_bridge_viewscreen_image != 0) {
        delete g_bridge_viewscreen_image;
        g_bridge_viewscreen_image = 0x0;
      }
      if (viewAnimation == 0) {
        // Build the view palette from two randomly chosen triplets in the current system palette.
        int animation = (rand() >> 3 & 1) + VIEW_PLANET;
        g_bridge_viewscreen_image = new ("..\\bridge\\bridge.cpp", 0x1bb) Sprite(g_sprite_table.file_name(animation, 0), 0);
        byte *colors = (byte *)g_bridge_viewscreen_image->get_data();
        colors += VIEW_COLORS_OFFSET;
        int divisor = 2;
        int index = 0;
        int entries[2];
        entries[0] = (rand() >> 3 & 0x7f) * 3;
        entries[1] = (rand() >> 3 & 0x7f) * 3;
        if (palette[entries[0]] + palette[entries[0] + 1] + palette[entries[0] + 2] <
            palette[entries[1]] + palette[entries[1] + 1] + palette[entries[1] + 2]) {
          int first = entries[0];
          entries[0] = entries[1];
          entries[1] = first;
        }
        for (int i = 0; i < VIEW_COLORS; ++i) {
          *colors++ = palette[entries[index]] / divisor;
          *colors++ = palette[entries[index] + 1] / divisor;
          *colors++ = palette[entries[index] + 2] / divisor;
          divisor++;
          index = (index + 1) % 2;
        }
      }
      else {
        g_bridge_viewscreen_image = new ("..\\bridge\\bridge.cpp", 0x1dd) Sprite(g_sprite_table.file_name(viewAnimation, 0), 0);
      }
      g_bridge_viewscreen_image->set_layer(LAYER_VIEWSCREEN - 1);
      g_bridge_view_animation = viewAnimation;
    }
    else {
      g_bridge_viewscreen_image->clear_field();
      g_bridge_viewscreen_image->set_animation(0);
    }
    bridge_cleanup_sprites(2);
    g_bridge_right_door->hide_sprite();
    g_bridge_left_door->hide_sprite();
    g_bridge_advice_sprite->show_sprite();
    releasedImage = g_bridge_panel_resources->entry(PIC_BRIDGE);
    pressedImage = g_bridge_panel_resources->entry(PIC_BRIDGE_PRESSED);
    viewButton->swap_images(&releasedImage,&pressedImage,0);
    bridge_enable_hotspots(1);
    g_bridge_viewscreen_frame->show_sprite();
    g_bridge_viewscan_sprite->show_sprite();
    g_bridge_viewscreen_image->show_sprite();
    cpputils_show_palette();
  }
  if (transition != 0) {
    newwins_run_window_events(g_bridge_viewscreen_frame,RUN_ONCE);
  }
  sounds_set_master_volume(FULL_VOLUME);
  return EVENT_DROP_PRESSES;
}

/** @brief Refresh the viewscreen image after the Enterprise sprite changes.
 *  @note [dec] DOS STTNG.OVL 0x5fcf2.
 *  @note Mac TrekGame.ppc reference 0x177ae4.
 */
void bridge_refresh_viewscreen_ship(void)
{
  int animation;
  Object *object;

  if (g_bridge_viewscreen_frame != 0 && (g_bridge_viewscreen_frame->get_flags() & SPRITE_SHOWN)) {
    object = object_find(OBJECT_ENTERPRISE);
    if (!object) {
      return;
    }
    animation = object->anim;
    if (animation == -1) {
      animation = VIEW_OPEN_SPACE;
    }
    if (animation != g_bridge_view_animation) {
      if (g_bridge_viewscreen_image != 0) {
        delete g_bridge_viewscreen_image;
        g_bridge_viewscreen_image = 0;
      }
      g_bridge_viewscreen_image = new("..\\bridge\\bridge.cpp",0x215) Sprite(g_sprite_table.file_name(animation,0),0);
      g_bridge_viewscreen_image->set_layer(LAYER_VIEWSCREEN - 1);
      g_bridge_viewscreen_image->set_animation(0);
      g_bridge_view_animation = animation;
    }
  }
  return;
}


/** @brief Select a hail target from the objects in a room.
 *  @note [dec] DOS STTNG.OVL 0x5fe31.
 *  @note Mac TrekGame.ppc reference 0x177c04.
 *  The Mac selector calls the world-table loader and builds the same ten-entry menu.
 */
int bridge_choose_occupant(int world, int room, int action, char *emptyMessage, int x, int y, int filter, int voiceGroup, int voiceSubgroup, int voiceLine)
{
  // Declaration order preserves the original Watcom stack offsets.
  Object *unload[10];
  int selectable;
  int i;
  WorldScreen *roomData;
  signed char loaded;
  int count;
  PopupMenuRow items[10];
  Object *object;
  ListNode *rooms;
  ListNode *node;
  int result;

  count = 0;
  rooms = screen_load_world_tables(world);
  for (node = rooms; node != 0; node = node->next) {
    roomData = (WorldScreen *)node->data;
    if (roomData->screen == room) {
      for (i = 0; i < roomData->count; i++) {
        object = object_find_loaded(roomData->objects[i]);
        if (object != 0) {
          loaded = 0;
        }
        else {
          loaded = 1;
          object = object_load(roomData->objects[i]);
        }
        if (object->flags.packed & OBJ_ACTIVE) {
          selectable = 1;
        }
        else {
          selectable = 0;
        }
        if (selectable) {
          if (filter == 0 || object->spriteId != -1 || object->spriteId == SPRITE_FROM_ANIM) {
            if (count < MOST_OCCUPANTS) {
              items[count].label = object->name;
              items[count].command = object->id;
              unload[count] = loaded ? object : 0;
              count++;
            }
            else if (loaded) {
              object->unload();
            }
          }
          else if (loaded) {
            object->unload();
          }
        }
        else if (loaded) {
          object->unload();
        }
      }
      if (count == 0) {
        talk_dispatch_line(WORLD_ENTERPRISE, 0, CREW_WORF, emptyMessage, voiceGroup, (short)voiceSubgroup, voiceLine);
        result = EVENT_DONE;
      }
      else {
        PopupMenuWindow *menu;
        int choice;
        // Give this object priority when it appears in the hail menu.
        char found = 0;
        for (i = 0; i < count; ++i) {
          if (items[i].command == OBJECT_TBAK) {
            found = 1;
            break;
          }
        }
        if (found) {
          PopupMenuRow first;
          first = items[0];
          items[0] = items[i];
          items[i] = first;
        }
        menu = new ("..\\bridge\\bridge.cpp", 0x268) PopupMenuWindow(x, y, items, count);
        choice = newwins_run_window_events(menu, RUN_LOOP_RESTING);
        delete menu;
        for (i = 0; i < count; ++i) {
          if (unload[i] != 0) {
            unload[i]->unload();
          }
        }
        if (choice != EVENT_CLOSE) {
          g_hail_target = choice;
          result = action;
        }
        else {
          result = EVENT_DONE;
        }
      }
      break;
    }
  }
  if (rooms != 0) {
    lists_free(rooms, (ListRelease)mem_free);
  }
  return result;
}


/** Picard talks to `object` on the bridge. */
#define TALK_TO_PERSON() \
  g_vmstate->world = WORLD_ENTERPRISE; \
  g_vmstate->selectedId = 0; \
  g_vmstate->selected = object_find(0); \
  object_perform_action(object, ACTION_TALK_BATTLE, 0, -1, -1, -1)

/** Opens a door with its sound and loads the sound of its closing. */
#define PLAY_DOOR_OPENING(door) \
  AudioSample *openSound = sound_load_sample("dooropen.rac", 0, 0); \
  if (openSound != 0) { \
    sound_play(openSound, sound_get_volume()); \
  } \
  AudioSample *closeSound = sound_load_sample("doorclos.mac", 0, 0); \
  door->set_animation(DOOR_OPENS); \
  g_sprite_table.wait_animation(door)

/** Plays the sound of a closing door until it has closed, then frees both door sounds.  Both doors wait for the right one, as in the original. */
#define WAIT_FOR_DOOR_SOUND() \
  if (closeSound != 0) { \
    sound_play(closeSound, sound_get_volume()); \
    do { \
      newwins_run_window_events(&g_main_window, RUN_ONCE); \
      screen_update_frame(); \
    } while (sound_is_playing(closeSound) || !(g_bridge_right_door->get_flags() & SPRITE_STOPPED)); \
  } \
  else { \
    do { \
      newwins_run_window_events(&g_main_window, RUN_ONCE); \
      screen_update_frame(); \
    } while (!(g_bridge_right_door->get_flags() & SPRITE_STOPPED)); \
  } \
  if (openSound != 0) { \
    sound_free_sample(openSound); \
  } \
  if (closeSound != 0) { \
    sound_free_sample(closeSound); \
  }

/** @brief Dispatch bridge hotspot actions, including hailing and turbolift menus.
 *  @note [dec] DOS STTNG.OVL 0x601a9.
 *  @note Mac TrekGame.ppc reference 0x177f7c.
 */
int bridge_room_empty(NewwinsWindow *unusedWindow, WinHandler *event)
{
  BridgeHotspot *hotspot;
  int result;

  hotspot = (BridgeHotspot *)event->arg;
  result = hotspot->action;
  switch (hotspot->action) {
    case SCREEN_TACTICAL:
      sound_play(g_bridge_sounds[SOUND_TACTICAL], sound_get_volume());
      break;
    case SCREEN_ASTRO:
      sound_play(g_bridge_sounds[SOUND_SELECT], sound_get_volume());
      break;
    case SCREEN_COMPUTER:
      sound_play(g_bridge_sounds[SOUND_SELECT], sound_get_volume());
      break;
    case SCREEN_VIEWSCREEN:
      sound_play(g_bridge_sounds[SOUND_SELECT], sound_get_volume());
      result = bridge_choose_occupant(WORLD_ENTERPRISE, 1, 2, "There is no response to our hail", 300, 150, 1, VOICE_NO_ANSWER);
      object_save_all_diffs();
      break;
    case HOTSPOT_READY_ROOM_DOOR: {
      PLAY_DOOR_OPENING(g_bridge_left_door);
      result = bridge_choose_occupant(WORLD_ENTERPRISE, 4, HOTSPOT_READY_ROOM_DOOR, "The room is empty.", 10, 100, 0, VOICE_ROOM_EMPTY);
      if (result == HOTSPOT_READY_ROOM_DOOR) {
        Object *object = object_find(g_hail_target);
        if (object != 0) {
          TALK_TO_PERSON();
        }
      }
      g_bridge_left_door->set_animation(DOOR_CLOSES);
      WAIT_FOR_DOOR_SOUND();
      result = EVENT_DONE;
      object_save_all_diffs();
      break;
    }
    case HOTSPOT_CREW_1:
    case HOTSPOT_CREW_2:
    case HOTSPOT_CREW_3:
    case HOTSPOT_CREW_4: {
      Object *object = object_find(hotspot->objectId);
      if (object != 0) {
        TALK_TO_PERSON();
        object_save_all_diffs();
      }
      result = EVENT_DONE;
      break;
    }
    case HOTSPOT_ADVICE: {
      AudioSample *sample = sound_load_sample("advice.mac", 0, 0);
      if (sample != 0) {
        sound_play(sample, sound_get_volume());
      }
      bridge_previous_conversation();
      if (sample != 0) {
        sound_free_sample(sample);
      }
      result = EVENT_DONE;
      break;
    }
    case HOTSPOT_TURBOLIFT_DOOR: {
      PLAY_DOOR_OPENING(g_bridge_right_door);
      PopupMenuWindow *menu = new ("..\\bridge\\bridge.cpp", 0x312) PopupMenuWindow(DOOR_MENU, g_bridge_door_menu, DOOR_MENU_ITEMS);
      result = newwins_run_window_events(menu, RUN_LOOP_RESTING);
      delete menu;
      if (result == EVENT_CLOSE) {
        result = EVENT_DONE;
      }
      g_bridge_right_door->set_animation(DOOR_CLOSES);
      WAIT_FOR_DOOR_SOUND();
      break;
    }
    default:
      result = EVENT_DONE;
      break;
  }
  return result;
}

/** @brief Open the administration menu when the current bridge state permits it.
 *  @note [dec] DOS STTNG.OVL 0x60725.
 *  @note Mac TrekGame.ppc reference 0x178500.
 */
uint bridge_admin_pressed(void)
{
  uint nextScreen;

  if (g_course_pending == 0) {
    nextScreen = adminmnu_run(1);
    if (nextScreen == 0) {
      nextScreen = EVENT_DONE;
    }
  }
  else {
    nextScreen = EVENT_PASS_ON;
  }
  return nextScreen;
}

/** @brief Scroll the bridge course list up by one row.
 *  @note [dec] DOS STTNG.OVL 0x6076d.
 *  @note Mac TrekGame.ppc reference 0x17855c.
 */
int bridge_course_scroll_up(void)
{
  int row;

  sound_play(g_bridge_sounds[SOUND_BUTTON],sound_get_volume());
  g_travel_cursor = g_travel_cursor + -1;
  for (row = 0; row < BRIDGE_NAVIGATION; row = row + 1) {
    g_bridge_course_windows[row]->flags |= WIN_REDRAW;
  }
  return EVENT_DONE;
}

/** @brief Scroll the bridge course list down by one row.
 *  @note [dec] DOS STTNG.OVL 0x607c8.
 *  @note Mac TrekGame.ppc reference 0x1785e0.
 */
int bridge_course_scroll_down(void)
{
  int row;

  sound_play(g_bridge_sounds[SOUND_BUTTON],sound_get_volume());
  g_travel_cursor = g_travel_cursor + 1;
  for (row = 0; row < BRIDGE_NAVIGATION; row = row + 1) {
    g_bridge_course_windows[row]->flags |= WIN_REDRAW;
  }
  return EVENT_DONE;
}

/** @brief Copy the selected destination into the pending course record.
 *  @note [dec] DOS STTNG.OVL 0x60823.
 *  @note Mac TrekGame.ppc reference 0x178664.
 */
int bridge_course_select(NewwinsWindow *unusedWindow,WinHandler *event)
{
  ListNode *entry;

  sound_play(g_bridge_sounds[SOUND_SELECT],sound_get_volume());
  if ((event->arg + g_travel_cursor) < lists_count(g_travel_history)) {
    entry = lists_nth(g_travel_history,event->arg + g_travel_cursor);
    TravelEntry *destination = (TravelEntry *)entry->data;
    if (g_course_pending == 0) {
      g_course_place.sector = destination->sector;
      g_course_place.system = destination->system;
      g_course_place.planet = destination->planet;
      g_course_place.kind = destination->flags;
      g_course_place.index = destination->body;
    }
    return SCREEN_WITH_ARG(SCREEN_ASTRO, 1);
  }
  return EVENT_DONE;
}

/** @brief Draw one course-list row and refresh the scroll buttons.
 *  @note [dec] DOS STTNG.OVL 0x608f1.
 *  @note Mac TrekGame.ppc reference 0x178754.
 */
int bridge_draw_course_row(NewwinsWindow *rowWindow,WinHandler *event)
{
  char displayText [256];
  ListNode *entry;

  if (g_travel_history != 0) {
    cpputils_fill_rect(rowWindow->rect.left,rowWindow->rect.top, rowWindow->rect.right,rowWindow->rect.bottom,COLOR_BLACK);
    screen_save_text_state();
    screen_select_font(FONT_BLUE);
    switch (event->arg) {
    case COURSE_ROW_TOP:
      if (g_travel_cursor == 0) {
        DISABLE_BUTTON(g_bridge_course_up_button);
      }
      else {
        g_bridge_course_up_button->flags |= WIN_REDRAW;
        g_bridge_course_up_button->flags &= ~WIN_DISABLED;
      }
      break;
    case COURSE_ROW_MIDDLE:
      break;
    case COURSE_ROW_BOTTOM:
      if (lists_nth(g_travel_history,g_travel_cursor + (COURSE_ROW_BOTTOM + 1)) == 0) {
        DISABLE_BUTTON(g_bridge_course_down_button);
      }
      else {
        g_bridge_course_down_button->flags |= WIN_REDRAW;
        g_bridge_course_down_button->flags &= ~WIN_DISABLED;
      }
      break;
    }
    entry = lists_nth(g_travel_history,g_travel_cursor + event->arg);
    if (entry != 0x0) {
      TravelEntry *destination = (TravelEntry *)entry->data;
      strcpy(displayText,destination->name);
      string_fit_width(displayText,0x122);
      screen_draw_text(rowWindow->rect.left,rowWindow->rect.top, displayText);
    }
    screen_mark_dirty (rowWindow->rect.left,rowWindow->rect.top, rowWindow->rect.right,rowWindow->rect.bottom);
    screen_restore_text_state();
  }
  else {
    DISABLE_BUTTON(g_bridge_course_up_button);
    DISABLE_BUTTON(g_bridge_course_down_button);
  }
  return EVENT_PASS_ON;
}

/** @brief Draw the sector, speed or distance, and destination readouts.
 *  @note [dec] DOS STTNG.OVL 0x60ac3.
 *  @note Mac TrekGame.ppc reference 0x17892c.
 */
int bridge_draw_navigation(NewwinsWindow *statusWindow)
{
  char statusText [64];

  if ((!g_bridge_status_shown) && (g_ast_stat->moving != (signed char)'\0')) {
    g_bridge_status_shown = '\x01';
  }
  screen_save_text_state();
  screen_select_font(FONT_BLUE);
  cpputils_fill_rect(SECTOR_FIELD,COLOR_BLACK);
  cpputils_fill_rect(WARP_FIELD,COLOR_BLACK);
  cpputils_fill_rect(DESTINATION_FIELD,COLOR_BLACK);
  strcpy(statusText,"SECTOR: ");
  strcat(statusText,astro_sector_name(g_bridge_current_sector));
  screen_draw_text(SECTOR_TEXT,statusText);
  if (g_bridge_course_blink != (unsigned short)0) {
    sprintf(statusText,"LY:%5.1f", g_ast_stat->journey_distance * (1.0 - g_ast_stat->journey_progress));
  }
  else {
    if (g_ast_stat->impulse == 0) {
      sprintf(statusText,"WARP: %.1f",g_ast_stat->speed / BRIDGE_WARP_DIVISOR);
    }
    else {
      sprintf(statusText,"IMPL: %.1f",g_ast_stat->speed / BRIDGE_IMPULSE_DIVISOR);
    }
  }
  screen_draw_text(WARP_TEXT,statusText);
  if (!!g_bridge_status_shown) {
    if (g_ast_stat->moving != (signed char)'\0') {
      strcpy(statusText,"DEST: ");
    }
    else {
      strcpy(statusText,"ARR: ");
    }
    strcat(statusText,g_ast_stat->destination_name);
    string_fit_width(statusText,0xd0);
    if (g_ast_stat->destination_name[0] != '\0') {
      screen_draw_text(DESTINATION_TEXT,statusText);
    }
  }
  screen_mark_dirty (statusWindow->rect.left,statusWindow->rect.top, statusWindow->rect.right,statusWindow->rect.bottom);
  screen_restore_text_state();
  return EVENT_PASS_ON;
}


/** @brief Choose a recorded conversation and display its transcript.
 *  @note [dec] DOS STTNG.OVL 0x60d19.
 *  @note Mac TrekGame.ppc reference 0x178c18.
 */
void bridge_previous_conversation(void)
{
  int count = lists_count(g_replay_list);
  if (count != 0) {
    char text[10][30];
    PopupMenuRow items[10];
    PopupMenuWindow *menu;
    int index;
    int choice;
    items[0].label = text[0];
    items[0].command = 0;
    strcpy(text[0], "Previous conversation");
    for (index = 1; index < count; ++index) {
      sprintf(text[index], "Conversation %d", index);
      items[index].label = text[index];
      items[index].command = index;
    }
    menu = new ("..\\bridge\\bridge.cpp", 0x447) PopupMenuWindow(10, 10, items, count);
    choice = newwins_run_window_events(menu, RUN_LOOP_RESTING);
    delete menu;
    if (choice >= 0) {
      char *transcript = converse_replay_text(choice);
      if (transcript != 0) {
        char *lines[2];
        lines[0] = transcript;
        lines[1] = 0;
        ScrollTextWindow *window = new ("..\\bridge\\bridge.cpp", 0x455) ScrollTextWindow(320, 200, lines, 1);
        newwins_run_window_events(window, RUN_LOOP_RESTING);
        delete window;
        mem_free(transcript, "..\\bridge\\bridge.cpp", 0x459);
      }
    }
  }
  else {
    speeches_say_line("No records", UNUSED_PLACE, CREW_WORF);
  }
}

/** @brief Handle the bridge keyboard shortcuts for replay and administration.
 *  @note [dec] DOS STTNG.OVL 0x60fac.
 *  @note Mac TrekGame.ppc reference 0x178df4.
 */
uint bridge_key_pressed(NewwinsWindow *unusedWindow,WinHandler *event,WinInput *eventKey)
{
  int code;
  uint result = EVENT_DONE;

  if (event->event == WIN_KEY) {
    WinInput *key = eventKey;
    code = key->key;
    if (code == CHAR_BACKSPACE) {
      converse_replay_last_voices();
    } else if (code == CHAR_ESC) {
      result = adminmnu_run(1);
      if (result == 0) {
        result = EVENT_DONE;
      }
    }
  }
  return result;
}

/** @brief Create the bridge hotspots, buttons, and status windows.
 *  @note [dec] DOS STTNG.OVL 0x61012.
 *  @note Mac TrekGame.ppc reference 0x178e88.
 */
void bridge_create_controls(NewwinsWindow *bridgeWindow)
{
  unsigned hotspotIndex;
  WinHandler handler;
  NewwinsWindow *window;

  ADD_HANDLER(bridgeWindow, handler, WIN_KEY, 0x0, bridge_key_pressed);
  for (hotspotIndex = 0; hotspotIndex < BRIDGE_HOTSPOTS; ++hotspotIndex) {
    window = new ("..\\bridge\\bridge.cpp", 0x48e) NewwinsWindow(
        bridgeWindow,
        g_bridge_hotspots[hotspotIndex].x,
        g_bridge_hotspots[hotspotIndex].y,
        g_bridge_hotspots[hotspotIndex].x + g_bridge_hotspots[hotspotIndex].width - 1,
        g_bridge_hotspots[hotspotIndex].y + g_bridge_hotspots[hotspotIndex].height - 1,
        0);
    g_bridge_hotspots[hotspotIndex].window = window;
    g_bridge_hotspots[hotspotIndex].window->set_layer(g_bridge_hotspots[hotspotIndex].priority);
    ADD_HANDLER(window, handler, WIN_ENTER, &g_bridge_hotspots[hotspotIndex], bridge_update_hover_label);
    ADD_HANDLER(window, handler, WIN_PRESS, &g_bridge_hotspots[hotspotIndex], bridge_room_empty);
    ADD_HANDLER(window, handler, WIN_LEAVE, 0x0, bridge_update_hover_label);
  }
  window = new ("..\\bridge\\bridge.cpp", 0x497) NewwinsButton(bridgeWindow, ADMIN_BUTTON,
      g_bridge_transporter_resources->entry(PIC_ADMIN), g_bridge_transporter_resources->entry(PIC_ADMIN_PRESSED), 0, (void *)bridge_admin_pressed);
  g_bridge_view_button = new ("..\\bridge\\bridge.cpp", 0x4a2) NewwinsButton(bridgeWindow, VIEWSCREEN_BUTTON,
      g_bridge_panel_resources->entry(PIC_VIEWSCREEN), g_bridge_panel_resources->entry(PIC_VIEWSCREEN_PRESSED), 0, (void *)bridge_toggle_viewscreen);
  g_bridge_course_up_button = new ("..\\bridge\\bridge.cpp", 0x4ad) NewwinsButton(bridgeWindow, COURSE_UP_BUTTON,
      g_bridge_transporter_resources->entry(PIC_COURSE_UP), g_bridge_transporter_resources->entry(PIC_COURSE_UP_PRESSED), g_bridge_transporter_resources->entry(PIC_COURSE_UP_DISABLED), (void *)bridge_course_scroll_up);
  g_bridge_course_down_button = new ("..\\bridge\\bridge.cpp", 0x4b8) NewwinsButton(bridgeWindow, COURSE_DOWN_BUTTON,
      g_bridge_transporter_resources->entry(PIC_COURSE_DOWN), g_bridge_transporter_resources->entry(PIC_COURSE_DOWN_PRESSED), g_bridge_transporter_resources->entry(PIC_COURSE_DOWN_DISABLED), (void *)bridge_course_scroll_down);
  if (g_bridge_advice_sprite == 0) {
    g_bridge_advice_sprite = new("..\\bridge\\bridge.cpp",0x4c3) Sprite("advice.spr",1);
  }
  else {
    g_bridge_advice_sprite->show_sprite();
  }
  g_bridge_advice_sprite->set_layer(LAYER_CONTACT);
  g_bridge_course_windows[0] = new("..\\bridge\\bridge.cpp",0x4c9) NewwinsWindow(bridgeWindow,COURSE_ROW_1,0);
  ADD_HANDLER(g_bridge_course_windows[0], handler, WIN_DRAW, 0x0, bridge_draw_course_row);
  ADD_HANDLER(g_bridge_course_windows[0], handler, WIN_PRESS, 0x0, bridge_course_select);
  g_bridge_course_windows[1] = new("..\\bridge\\bridge.cpp",0x4cd) NewwinsWindow(bridgeWindow,COURSE_ROW_2,0);
  ADD_HANDLER(g_bridge_course_windows[1], handler, WIN_DRAW, 0x1, bridge_draw_course_row);
  ADD_HANDLER(g_bridge_course_windows[1], handler, WIN_PRESS, 0x1, bridge_course_select);
  g_bridge_course_windows[2] = new("..\\bridge\\bridge.cpp",0x4d1) NewwinsWindow(bridgeWindow,COURSE_ROW_3,0);
  ADD_HANDLER(g_bridge_course_windows[2], handler, WIN_DRAW, 0x2, bridge_draw_course_row);
  ADD_HANDLER(g_bridge_course_windows[2], handler, WIN_PRESS, 0x2, bridge_course_select);
  g_bridge_course_windows[BRIDGE_NAVIGATION] = new("..\\bridge\\bridge.cpp",0x4d5) NewwinsWindow(bridgeWindow,NAVIGATION_LINE,0);
  ADD_HANDLER(g_bridge_course_windows[BRIDGE_NAVIGATION], handler, WIN_DRAW, 0x3, bridge_draw_navigation);
  return;
}

/** The cases of a pending hail about a battle or a trigger, the same with and without the viewscreen. */
#define TAKE_BATTLE_HAIL_CASES() \
  case HAIL_TO_TACTICAL: \
  case HAIL_SHIPS_WARP_OUT: \
    g_viewscr_trigger_arg = g_pending_hail.conversation; \
    g_pending_hail.type = -1; \
    g_pending_hail.conversation = -1; \
    return SCREEN_TACTICAL; \
  case HAIL_NEXT_BATTLE: \
  case HAIL_SET_TRIGGER: \
    g_viewscr_trigger_arg = g_pending_hail.conversation; \
    g_pending_hail.type = -1; \
    g_pending_hail.conversation = -1; \
    break

/** @brief Dispatch queued conversations and bridge screen transitions.
 *  @note [dec] DOS STTNG.OVL 0x616d9.
 *  @note Mac TrekGame.ppc reference 0x17951c.
 *  The Mac idle handler calls 0x17951c, where the dispatcher checks the same event byte and pending conversation ID.
 */
int bridge_dispatch_pending(void)
{
  WinHandler event;
  char message[20];
  Object *speaker;

  if (g_pending_hail.conversation != -1) {
    switch (g_pending_hail.type) {
      case HAIL_BRIDGE_SCREEN_OFF:
        if (g_bridge_window == 0) {
          return SCREEN_BRIDGE;
        }
        event.event = WIN_POLL;
        if (g_bridge_viewscreen_frame != 0 && (g_bridge_viewscreen_frame->get_flags() & SPRITE_SHOWN)) {
          bridge_toggle_viewscreen(g_bridge_view_button, &event, 0);
        }
        SPEAK_PENDING_HAIL();
        break;
      case HAIL_BRIDGE_SCREEN_ON:
        if (g_bridge_window == 0) {
          return SCREEN_BRIDGE;
        }
        event.event = WIN_POLL;
        if (g_bridge_viewscreen_frame == 0 || !(g_bridge_viewscreen_frame->get_flags() & SPRITE_SHOWN)) {
          bridge_toggle_viewscreen(g_bridge_view_button, &event, 0);
        }
        SPEAK_PENDING_HAIL();
        break;
      case HAIL_ON_VIEWSCREEN:
        if (g_pending_hail.conversation == HAIL_CONVERSATION_NONE) {
          g_pending_hail.conversation = -1;
          g_hail_target = g_pending_hail.object_id;
          return SCREEN_VIEWSCREEN;
        }
        return SCREEN_WITH_ARG(SCREEN_VIEWSCREEN, 1);
      case HAIL_BRIDGE_LINE:
        if (g_vmstate->world == -1) {
          g_vmstate->world = WORLD_ENTERPRISE;
        }
        SPEAK_PENDING_HAIL();
        break;
      case HAIL_SKIP:
        g_pending_hail.type = -1;
        g_pending_hail.conversation = -1;
        return SCREEN_TRANSPORTER;
      TAKE_BATTLE_HAIL_CASES();
    }
  }
  else {
    switch (g_pending_hail.type) {
      TAKE_BATTLE_HAIL_CASES();
    }
  }
  if (g_player_systems != 0) {
    g_player_systems->update_power();
  }
  return EVENT_PASS_ON;
}

/** @brief Advance bridge time and dispatch pending screen changes.
 *  @note [dec] DOS STTNG.OVL 0x61ae7.
 *  @note Mac TrekGame.ppc reference 0x1798bc.
 */
uint bridge_tick(NewwinsWindow *unusedWindow,WinHandler *unusedEvent,WinInput *idleMode)
{
  uint result;
  int mode = idleMode->key;
  dbgmenu_tools_memory_sanity_check();
  result = bridge_dispatch_pending();
  if (result != EVENT_PASS_ON) {
    return result;
  }
  if (g_bridge_tick_busy == 0) {
    g_bridge_tick_busy = 1;
    if (g_bridge_panels_shown != g_bridge_panels_wanted) {
      for (int i = 0; i < COURSE_WINDOWS; ++i) {
        g_bridge_course_windows[i]->flags |= WIN_REDRAW;
      }
      g_bridge_panels_shown = g_bridge_panels_wanted;
    }
    if (mode != 1) {
      bridge_on_arrival(&g_bridge_tick_count);
      viewscr_refresh();
    }
    ++g_bridge_tick_count;
    // Galaxy movement and trigger polling run every 25 bridge ticks.
    if (g_bridge_tick_count % 0x19 == 0) {
      if (mode != 1) {
        object_move_in_galaxy();
      }
      if (g_course_pending != 0) {
        result = SCREEN_WITH_ARG(SCREEN_ASTRO, 1);
      }
      else {
        if (g_bridge_tick_count == 0) {
          trigger_tick(0);
        }
        trigger_tick(0);
        if (g_vmstate->screen == SCREEN_ENDING) {
          result = SCREEN_WITH_ARG(SCREEN_ENDING, g_vmstate->nextEntrance);
        }
        else {
          result = EVENT_PASS_ON;
        }
      }
    }
    g_bridge_tick_busy = 0;
  }
  return result;
}

struct BridgeCrewSprite {
  unsigned objectId;
  char *filename;
  int unused_x, unused_y;     /**< where it stands on the bridge, 355,220 for the first; the pictures bring their own place */
  int layer;
  Sprite *sprite;
};

/** Global bridge crew sprites. [inf] (DOS 0x160c20) */
extern BridgeCrewSprite g_bridge_crew_sprites[];  /**< DOS 0x160c20 */

/** @brief Create or restart the five bridge crew sprites.
 *  @note [dec] DOS STTNG.OVL 0x61c20.
 *  @note Mac TrekGame.ppc reference 0x179aa8.
 */
void bridge_create_crew_sprites(void)
{
  unsigned i;
  BridgeCrewSprite *crew;
  Sprite *sprite;
  Object *object;
  for (i = 0; i < BRIDGE_CREW; ++i) {
    crew = &g_bridge_crew_sprites[i];
    if (crew->sprite == 0) {
      crew->sprite = new ("..\\bridge\\bridge.cpp", 0x598) Sprite(crew->filename, 1);
      crew->sprite->set_object(object_find(crew->objectId));
      crew->sprite->get_object()->spriteKind = GAME_SPRITE;
    }
    sprite = crew->sprite;
    sprite->set_animation(0);
    if ((rand() & 3) == 3 && i == 1) {
      sprite->set_animation(ANIM_FIDGET);
    }
    sprite->set_layer(crew->layer);
    sprite->show_sprite();
    object = object_find(crew->objectId);
    if (object != 0) {
      object->sprite = sprite;
    }
  }
  newwins_run_window_events(&g_main_window, RUN_ONCE_NO_UPDATE);
}

/** @brief Run the bridge screen and return the next screen code.
 *  @note [dec] DOS STTNG.OVL 0x61d75.
 *  @note Mac TrekGame.ppc reference 0x179c04.
 */
uint bridge_loop(int toggleViewOnEntry, Object *initialObject)
{
  // Watcom places both locals and constructor temporaries according to declaration order.
  uint result;

  result = EVENT_DONE;
  g_bridge_journey_tick_deadline = 0;
  util_heap_check_stub();
  int handlerId;
  g_bridge_window = new ("..\\bridge\\bridge.cpp", 0x5c1) NewwinsWindow(&g_main_window, 0, 0, 1, 1, 0);
  g_bridge_transporter_resources = new ("..\\bridge\\bridge.cpp", 0x5c4) MrgFile("transp.mrg");
  g_bridge_panel_resources = new ("..\\bridge\\bridge.cpp", 0x5c5) MrgFile("sensor.mrg");
  cpputils_show_picture("bridge.rm", PICTURE_PALETTE | PICTURE_128_COLOURS | PICTURE_RESET_PALETTE);
  screen_mark_dirty(0, 0, g_screen_width - 1, g_screen_height - 1);
  g_bridge_right_door = new ("..\\bridge\\bridge.cpp", 0x5cb) Sprite("brdgdoor.spr", 0);
  g_bridge_left_door = new ("..\\bridge\\bridge.cpp", 0x5cc) Sprite("brdgldor.spr", 0);
  int navigationResult;
  blit_set_transparent_color(TRANSPARENT_COLOR);
  bridge_create_controls(g_bridge_window);
  newwins_talk_set_position(0x53, 0x1da, g_bridge_advice_sprite);
  bridge_create_crew_sprites();
  sounds_load_ambient_track("bridgamb.rac", 1, 0, AMBIENT_VOLUME);
  WinHandler handler;
  bridge_on_arrival(&navigationResult);
  astro_journey_tick();
  g_vmstate->screen = -1;
  handlerId = ADD_HANDLER(g_bridge_window, handler, WIN_POLL, 0, bridge_tick);
  if (g_bridge_title_sprite != 0) {
    if (sounds_savegame_exists("savegame.idx")) {
      newwins_run_window_events(g_bridge_window, RUN_ONCE);
      newwins_run_window_events(g_bridge_window, RUN_ONCE);
      result = adminmnu_run(1);
      if (result == 0) {
        result = EVENT_DONE;
      }
    }
  }
  if (initialObject != 0) {
    object_perform_action(initialObject, ENT_USE, 0, -1, -1, -1);
  }
  if (toggleViewOnEntry != 0) {
    g_bridge_view_button->flags |= WIN_REDRAW;
    bridge_toggle_viewscreen(g_bridge_view_button, &handler, 0);
  }
  if ((int)result < 0) {
    handler.event = WIN_DRAW;
    result = newwins_run_window_events(g_bridge_window, RUN_LOOP);
  }
  g_bridge_window->remove_item(handlerId);
  // The main window stays open until any viewscreen session returns.
  delete g_bridge_right_door;
  delete g_bridge_left_door;
  if (g_bridge_title_sprite != 0) {
    delete g_bridge_title_sprite;
    g_bridge_title_sprite = 0;
  }
  do {
  } while (awaycurs_cursor_stack(0) != 0);
  awaycurs_select_cursor(-1, 0);
  if (result == SCREEN_VIEWSCREEN || result == SCREEN_WITH_ARG(SCREEN_VIEWSCREEN, 1)) {
    bridge_cleanup_sprites(0);
    for (;;) {
      NewwinsWindow *window = g_bridge_window->get_child();
      if (window == 0) {
        break;
      }
      delete window;
    }
    if (g_bridge_advice_sprite != 0) {
      g_bridge_advice_sprite->hide_sprite();
    }
    result = bridge_viewscreen_session(result == SCREEN_VIEWSCREEN ? (signed char)0 : (signed char)1, g_hail_target);
  }
  sounds_enable_ambient(0);
  delete g_bridge_transporter_resources;
  delete g_bridge_panel_resources;
  bridge_cleanup_sprites(0);
  newwins_talk_set_position(-1, -1, 0);
  do {
  } while (awaycurs_cursor_stack(0) != 0);
  awaycurs_select_cursor(-1, 0);
  delete g_bridge_window;
  g_bridge_window = 0;
  util_heap_check_stub();
  return result;
}

/** @brief Hide or destroy bridge sprites according to the cleanup mode.
 *  @note [dec] DOS STTNG.OVL 0x6231d.
 *  @note Mac TrekGame.ppc reference 0x17a088.
 */
void bridge_cleanup_sprites(short cleanupMode)
{
  Object *crewObject;
  uint crewIndex;

  // Mode 1 releases the objects. Mode 0 also clears the root window when hiding them.
  if (cleanupMode == 1) {
    for (crewIndex = 0; crewIndex < BRIDGE_CREW; crewIndex = crewIndex + 1) {
      if (g_bridge_crew_sprites[crewIndex].sprite != 0) {
        crewObject = object_find(g_bridge_crew_sprites[crewIndex].objectId);
        if ((crewObject != 0x0) && (crewObject->sprite == g_bridge_crew_sprites[crewIndex].sprite)) {
          crewObject->sprite = 0;
          crewObject->spriteKind = NO_SPRITE;
        }
        delete (Sprite *)g_bridge_crew_sprites[crewIndex].sprite;
        g_bridge_crew_sprites[crewIndex].sprite = 0;
      }
    }
    if (g_bridge_viewscreen_frame != 0) {
      delete g_bridge_viewscreen_frame;
      g_bridge_viewscreen_frame = 0;
    }
    if (g_bridge_viewscan_sprite != 0) {
      delete g_bridge_viewscan_sprite;
      g_bridge_viewscan_sprite = 0;
    }
    if (g_bridge_viewscreen_image != 0) {
      delete g_bridge_viewscreen_image;
      g_bridge_viewscreen_image = 0;
    }
    if (g_bridge_advice_sprite != 0) {
      delete g_bridge_advice_sprite;
      g_bridge_advice_sprite = 0;
    }
    g_bridge_view_animation = -1;
  }
  else {
    for (crewIndex = 0; crewIndex < BRIDGE_CREW; crewIndex = crewIndex + 1) {
      if (g_bridge_crew_sprites[crewIndex].sprite != 0) {
        g_bridge_crew_sprites[crewIndex].sprite->hide_sprite();
      }
    }
    if (g_bridge_viewscreen_frame != 0) {
      g_bridge_viewscreen_frame->hide_sprite();
      g_bridge_viewscan_sprite->hide_sprite();
      g_bridge_viewscreen_image->hide_sprite();
    }
    if (g_bridge_advice_sprite != 0) {
      g_bridge_advice_sprite->hide_sprite();
    }
    if (cleanupMode == 0) {
      newwins_discard_backgrounds(&g_main_window);
    }
  }
  if (g_bridge_sector_cue != 0) {
    sound_free_sample(g_bridge_sector_cue);
    g_bridge_sector_cue = 0x0;
  }
  return;
}

/** @brief Refresh navigation state, sector audio, and the viewscreen on arrival.
 *  @note [dec] DOS STTNG.OVL 0x625c7.
 *  @note Mac TrekGame.ppc reference 0x17a2c4.
 */
void bridge_on_arrival(int *nextEvent)
{
  int speedSetting;
  int sector;
  WinHandler event;

  sector = g_ast_stat->current_space.x / SECTOR_UNITS + g_ast_stat->current_space.y / SECTOR_UNITS * 8 + g_ast_stat->current_space.z / SECTOR_UNITS * 64;
  if (sector != g_bridge_current_sector) {
    g_bridge_current_sector = sector;
    universe_mark_sector(g_bridge_current_sector);
    g_bridge_course_windows[BRIDGE_NAVIGATION]->flags |= WIN_REDRAW;
    short allegiance = universe_sector_allegiance(sector);
    if (allegiance != g_bridge_allegiance || allegiance == ALLEGIANCE_ROMULAN) {
      astro_pick_remark(allegiance, g_bridge_allegiance);
    }
    if (allegiance != g_bridge_allegiance) {
      g_bridge_allegiance = allegiance;
      if (g_bridge_sector_cue != 0) {
        sound_free_sample(g_bridge_sector_cue);
        g_bridge_sector_cue = 0;
      }
      if ((signed char)g_ast_stat->flags[0] == (signed char)'\0') {
        g_bridge_sector_cue = sound_open_stream(0, g_voice_sector_alignment_lines[allegiance], 0, 0, g_sound_volume);
        if (g_bridge_sector_cue != 0) {
          while (sound_is_playing(g_bridge_sector_cue)) {
            newwins_run_window_events(&g_main_window, RUN_ONCE);
            screen_update_frame();
          }
          sound_free_sample(g_bridge_sector_cue);
          g_bridge_sector_cue = 0;
        }
      }
    }
    if ((signed char)g_ast_stat->flags[0] != (signed char)'\0') {
      g_ast_stat->flags[0] = 0;
    }
  }
  speedSetting = g_ast_stat->speed;
  if (g_bridge_speed_shown != speedSetting) {
    g_bridge_speed_shown = speedSetting;
    g_bridge_course_windows[BRIDGE_NAVIGATION]->flags |= WIN_REDRAW;
  }
  if (g_ast_stat->moving != (signed char)'\0') {
    if (g_bridge_journey_started == 0) {
      Object *ship = object_find(OBJECT_ENTERPRISE);
      if (ship != 0) {
        ship->anim = -1;
      }
      g_viewscr_trigger_arg = -1;
    }
    g_bridge_journey_started = 1;
    if (g_bridge_journey_tick_deadline < g_game_clock) {
      g_bridge_course_windows[BRIDGE_NAVIGATION]->flags |= WIN_REDRAW;
      g_bridge_journey_tick_deadline = g_game_clock + SECONDS(2);
      g_bridge_course_blink = g_bridge_course_blink == (unsigned short)0;
      astro_journey_tick();
    }
  }
  else if (g_bridge_journey_started != 0) {
    g_bridge_journey_started = 0;
    g_bridge_course_blink = 0;
    for (int i = 0; i < COURSE_ROWS; i++) {
      g_bridge_course_windows[i]->flags |= WIN_REDRAW;
    }
    if (g_bridge_pending_log_text != 0) {
      mem_free(g_bridge_pending_log_text, "..\\bridge\\bridge.cpp", 0x6e2);
      g_bridge_pending_log_text = 0;
    }
    if (g_bridge_viewscreen_frame != 0 && (g_bridge_viewscreen_frame->get_flags() & SPRITE_SHOWN) != 0) {
      event.event = WIN_PRESS;
      bridge_toggle_viewscreen(g_bridge_view_button, &event, 0);
      *nextEvent = -1;
    }
  }
}

/** @brief Wait for a time interval while pumping window and sprite updates.
 *  @note [dec] DOS STTNG.OVL 0x628e0.
 *  @note Mac TrekGame.ppc reference 0x17a674.
 */
void bridge_wait_ticks(int seconds)
{
  int ticks;
  int deadline;

  ticks = SECONDS(seconds);
  deadline = g_game_clock + ticks;
  while (g_game_clock < deadline) {
    newwins_run_window_events(&g_main_window,RUN_ONCE);
    screen_update_frame();
  }
  return;
}

/** @brief Read the sprite data pointer stored at offset 0x40.
 *  @note [dec] DOS STTNG.OVL 0x62b7c.
 *  @note Looks out of place in this file: probably an inline function of a header, of which the compiler left one copy in the first module that used it. [inf] */
char *Sprite::get_data()
{
  return this->file;
}

/** @brief Attach an object to the sprite at offset 0xa4.
 *  @note [dec] DOS STTNG.OVL 0x62b9c.
 *  @note Looks out of place in this file: probably an inline function of a header, of which the compiler left one copy in the first module that used it. [inf] */
void Sprite::set_object(Object *object)
{
  this->object = object;
  return;
}

/** @brief Reset the sprite field at offset 0x8c to the engine sentinel.
 *  @note [dec] DOS STTNG.OVL 0x62bbc.
 *  @note Looks out of place in this file: probably an inline function of a header, of which the compiler left one copy in the first module that used it. [inf] */
void Sprite::clear_field()
{
  this->animation = -1;
  return;
}

/* ---- the globals that this module owns ---- */
char *g_voice_sector_alignment_lines[6] = {"fe090078.vac", "fe090079.vac", "fe09007a.vac", "fe0900ad.vac", "fe09007b.vac",
    "fe010367.vac"};
int g_bridge_tick_count = -1;
int g_bridge_panels_shown = -1;
BridgeHotspot g_bridge_hotspots[BRIDGE_HOTSPOTS] = {{"Conf. Lounge", 0, 0, 70, 50, 140, 48, 0, 0xffffff9c}, {"Turbolift", 0, 568, 56,
    72, 119, 49, 0, 0xffffff9c}, {"Comms", 0, 231, 141, 64, 50, 2, 0, 0xffffff9c}, {"Tactical", 0, 315, 141, 117, 50, 7, 0, 0xffffff9c},
    {"Astrogation", 0, 165, 212, 195, 34, 4, 0, 0xffffff9c}, {"Computer", 0, 424, 212, 191, 34, 5, 0, 0xffffff9c}, {"Talk to Riker",
    6227200, 90, 100, 98, 68, 51, 0, 0xffffff74}, {"Talk to Troi", 0x5f0502, 368, 181, 25, 30, 52, 0, 0xffffff74}, {"Talk to Data",
    0x5f0501, 433, 145, 48, 57, 54, 0, 0xffffff74}, {"Talk to Worf", 0x5f0504, 332, 98, 60, 35, 53, 0, 0xffffff74}, {"Replay Conv", 0,
    58, 423, 52, 48, 50, 0, 0xffffff9c}};
BridgeCrewSprite g_bridge_crew_sprites[5] = {{4, "brdgworf.spr", 355, 220, -10}, {1, "brdgrikr.spr", 135, 354, -10}, {0, "brdgpica.spr",
    265, 365}, {3, "brdgtroi.spr", 380, 235, -90}, {2, "brdgdata.spr", 472, 191, -99}};
PopupMenuRow g_bridge_door_menu[3] = {{"Transporter", 1}, {"Engineering", 9}, {"Holodeck", 10}};
int g_bridge_view_animation = -1;
int g_bridge_tick_busy;
int g_bridge_journey_started;
int g_bridge_current_sector;
short g_bridge_speed_shown;
ushort g_bridge_course_blink;
int g_bridge_journey_tick_deadline;
NewwinsWindow *g_bridge_course_windows[COURSE_ROWS];
NewwinsButton *g_bridge_course_up_button;
NewwinsButton *g_bridge_course_down_button;
NewwinsButton *g_bridge_view_button;
AudioSample *g_bridge_sounds[BRIDGE_SOUND_COUNT];
Sprite *g_bridge_right_door;
Sprite *g_bridge_left_door;
Sprite *g_bridge_advice_sprite;
MrgFile *g_bridge_transporter_resources;
MrgFile *g_bridge_panel_resources;
Sprite *g_bridge_viewscreen_frame;
Sprite *g_bridge_viewscan_sprite;
Sprite *g_bridge_viewscreen_image;
Sprite *g_bridge_title_sprite;
short g_bridge_allegiance;
byte g_bridge_status_shown;
AudioSample *g_bridge_sector_cue;
NewwinsWindow *g_bridge_window;
int g_hail_target;
ListNode *g_travel_history;
int g_travel_cursor;
int g_bridge_panels_wanted;
