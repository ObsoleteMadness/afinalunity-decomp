/** @file shiploop.cpp
 *  @brief Program entry and the top-level mode loop of A Final Unity (original source "..\main\shiploop.cpp").
 *
 *  `boot_main` is the C `main` (called straight from the runtime start-up, no arguments are read).  After start-up it plays the
 *  teaser and title movies and enters `main_loop`, which calls one "mode" function after another.  Every mode returns a code:
 *  low byte = next screen, byte 1 = entrance or argument.
 *
 *  Game logic is identical on DOS and Mac (DOS 0x1319a..0x13c98 / Mac `shiploop`), so there is a single body.
 *  Compiled with Watcom 10.0a `-5s -od -d2 -s`; tools/src/verify_trek.py compares the bytes with STTNG.OVL. */

#include "course_place.h"
#include "codes.h"
#include "object_codes.h"
#include "astro_codes.h"
#include "platform.h"
#include "types.h"
#include <stdio.h>
#include <time.h>
#include "lists.h"
#include "object.h"
#include "sprite.h"
#include "computer.h"
#include "adminmnu.h"
#include "astro.h"
#include "awaycurs.h"
#include "awayteam.h"
#include "bridge.h"
#include "config.h"
#include "converse.h"
#include "cpputils.h"
#include "crt.h"
#include "diff.h"
#include "holodeck.h"
#include "mech.h"
#include "movie.h"
#include "newwins.h"
#include "resmgr.h"
#include "screen.h"
#include "shiploop.h"
#include "sounds.h"
#include "space.h"
#include "sttng.h"
#include "transprm.h"
#include "units.h"
#include "viewscr.h"

/** Sound volume setting (read by sound_get_volume / shiploop_get_sound_volume). Lives in the INI/options data area. [asm] (DOS 0x102ac4) */
extern int g_sound_volume;  /**< DOS 0x102ac4 */

/** Window record pumped while legaleze.spr is on screen (boot_legal_pump). [inf] (DOS 0x18aa44) */
extern NewwinsWindow g_main_window;  /**< DOS 0x18aa44 */


/** Second empty string literal (sounds_load_ambient_track after the transporter room). [inf] (DOS 0xf0873) */
extern NewwinsWindow g_main_window;  /**< DOS 0x18aa44 */
extern byte g_transporter_empty_title;  /**< DOS 0xf0873 */


void  seed_random(unsigned int);                               /**< DOS 0xb1b79 (runtime: srand) */
class NewwinsWindow;

extern Computer *g_computer_screen;
extern Sprite *g_bridge_title_sprite;          /**< 0x210960 */
extern int g_space_mode;             /**< 0x210ae8 */
extern int g_reactor_warning_active;             /**< 0x210df8 */


/** @brief The game's top-level mode dispatch loop.
 *  @note [asm] DOS VA 0x1319a, 1824 bytes. */
void main_loop(void)
{
  int savedEngineering;
  unsigned next;
  unsigned screen;
  int arg;
  int lastMode;
  Object *lead;
  char done;

  next = 0;
  done = 0;
  lead = 0;
  g_computer_screen = new("..\\main\\shiploop.cpp", 0xc4) Computer();
  seed_random(time(0));
  astro_reset_status();
  lastMode = 0;
  g_vmstate->world = WORLD_ENTERPRISE;
  if (next == 0) {
    static char title_resource[] = "brdgtitl.spr";
    g_bridge_title_sprite = new("..\\main\\shiploop.cpp", 0xd3) Sprite(title_resource, 0);
    g_bridge_title_sprite->set_layer(LAYER_TITLE);
  }
  if (!sounds_savegame_exists("savegame.0")) {
    write_savegame(-1);
  }

  while (!done) {
    sounds_load_ambient_track("", 0, 0, 0);
    sounds_set_master_volume(FULL_VOLUME);
    while (awaycurs_cursor_stack(0) > 0) { }
    screen = SCREEN_CODE(next);
    arg = (short)((int)SCREEN_ARG_BITS(next) >> 8);
    if (arg == SCREEN_ARG_RESUME) {
      arg = 0;
      switch (screen) {
      case SCREEN_BRIDGE:
      case WORLD_ENTERPRISE:
        screen = g_vmstate->screen;
        break;
      default:
        screen = SCREEN_AWAY_RESUME;
        break;
      }
    }
    if (screen != SCREEN_AWAY_RESUME) {
      g_vmstate->screen = screen;
    }
    switch (screen) {
    case SCREEN_NONE:
    case SCREEN_BRIDGE:
      lastMode = 0;
      next = bridge_loop((short)arg, lead);
      lead = 0;
      break;
    case SCREEN_VIEWSCREEN:
      next = bridge_viewscreen_session(1, 0);
      if (next == 0) {
        next = (short)(lastMode ? lastMode : 0);
      }
      break;
    case SCREEN_ASTRO:
      lastMode = SCREEN_ASTRO;
      if (arg == 0) {
        next = astro_run(shiploop_default_sector(), shiploop_default_system(), shiploop_default_planet(),
                                          shiploop_default_moon(), shiploop_default_station(), shiploop_default_body());
      } else if ((short)(g_course_place.kind & KIND_GROUP) == (short)KIND_GROUP_BODY) {
        next = astro_run(g_course_place.sector, g_course_place.system, g_course_place.planet, -1, -1, g_course_place.index);
      } else {
        next = astro_run(g_course_place.sector, g_course_place.system, g_course_place.planet, -1, g_course_place.index, -1);
      }
      break;
    case SCREEN_COMPUTER:
      lastMode = 0;
      if (arg == 0) {
        next = g_computer_screen->run_screen(shiploop_default_topic(), shiploop_default_subtopic());
      } else {
        next = g_computer_screen->run_screen(1, arg - 1);
      }
      break;
    case SCREEN_TACTICAL:
      savedEngineering = g_game_clock;
      g_vmstate->teamLead = 0;
      lastMode = SCREEN_TACTICAL;
      g_space_mode = (short)lastMode;
      g_reactor_warning_active = 0;
      next = space_run_combat();
      next = (short)mech_check_game_over((short)next);
      if (g_vmstate->teamLead != 0) lead = g_vmstate->teamLead;
      units_control_audio(0, UNIT_AUDIO_STOP_ALL, SPEAKER_SOUND, 0, shiploop_get_sound_volume());
      g_game_clock = savedEngineering;
      break;
    case SCREEN_ENGINEERING:
      savedEngineering = g_game_clock;
      g_vmstate->teamLead = 0;
      lastMode = SCREEN_ENGINEERING;
      g_space_mode = (short)lastMode;
      g_reactor_warning_active = 0;
      next = mech_engineering_frame();
      next = (short)mech_check_game_over((short)next);
      if (g_vmstate->teamLead != 0) lead = g_vmstate->teamLead;
      units_control_audio(0, UNIT_AUDIO_STOP_ALL, SPEAKER_SOUND, 0, shiploop_get_sound_volume());
      g_game_clock = savedEngineering;
      break;
    case SCREEN_HOLODECK:
      lastMode = 0;
      next = holodeck_run();
      break;
    case SCREEN_TRANSPORTER:
      lastMode = SCREEN_TRANSPORTER;
      next = transporter_room_loop();
      sounds_load_ambient_track((char *)&g_transporter_empty_title, 0, 0, 0);
      screen = SCREEN_CODE(next);
      arg = (int)SCREEN_ARG_BITS(next) >> 8;
      if (screen == TRANSPORTER_BEAM_DOWN) {
        lastMode = 0;
        bridge_cleanup_sprites(1);
        sounds_fade(FADE_OUT, FADE_SOUND | FADE_SCREEN);
        converse_replay_free_all();
        load_world(g_vmstate->beamWorld != WORLD_FRIGIS_2 ? g_vmstate->beamWorld : WORLD_FRIGIS, 0);
        g_vmstate->nextEntrance = g_vmstate->beamEntrance;
        load_screen(g_vmstate->beamScreen, 0);
        away_ui_build();
        ListNode *node;
        for (node = g_vmstate->awayTeam; node != 0; node = node->next) {
          Object *member = (Object *)node->data;
          int slot = (int)node->extra;
          ListNode alone;                      /* a list of this member only */
          alone.next = 0;
          alone.data = node->data;
          alone.extra = 0;
          screen_place_away_team(&alone, 0, 1, slot);
        }
        int prevWorld = g_vmstate->world;
        next = away_mission_loop(g_vmstate->world != WORLD_UNITY_DEVICE ? (signed char)1 : (signed char)0);
        if (next != SCREEN_QUIT) {
          config_return_to_ship(prevWorld);
        } else {
          done = 1;
        }
      }
      break;
    case SCREEN_ENDING:
      next = cpputils_run_ending(arg);
      lead = 0;
      g_vmstate->flag0 = 0;
      break;
    case SCREEN_QUIT:
      done = 1;
      break;
    case SCREEN_AWAY_RESUME:
      lastMode = 0;
      int resumeWorld = g_vmstate->world;
      next = away_mission_loop(0);
      if (next != SCREEN_QUIT) {
        config_return_to_ship(resumeWorld);
      } else {
        done = 1;
      }
      lead = 0;
      g_vmstate->flag0 = 0;
      break;
    }
  }
  util_free(g_computer_screen);
}

/** @name Mode-parameter stubs
 *  Retail builds compile these away to constants; the call sites remain.  @{ */
/** @brief Returns default astrogation body argument (-1). @note [asm] DOS VA 0x13ab4, 29 bytes. */
int shiploop_default_body(void) { return -1; }
/** @brief Returns default astrogation station argument (-1). @note [asm] DOS VA 0x13ad4, 29 bytes. */
int shiploop_default_station(void) { return -1; }
/** @brief Returns default astrogation moon argument (-1). @note [asm] DOS VA 0x13af4, 29 bytes. */
int shiploop_default_moon(void) { return -1; }
/** @brief Returns default astrogation planet argument (-1). @note [asm] DOS VA 0x13b14, 29 bytes. */
int shiploop_default_planet(void) { return -1; }
/** @brief Returns default astrogation system argument (-1). @note [asm] DOS VA 0x13b34, 29 bytes. */
int shiploop_default_system(void) { return -1; }
/** @brief Returns default astrogation sector argument (-1). @note [asm] DOS VA 0x13b54, 29 bytes. */
int shiploop_default_sector(void) { return -1; }
/** @brief UI sound parameter passed to the engineering mode's 0x74bb4 call. @note [asm] DOS VA 0x13b74, 30 bytes. */
int shiploop_get_sound_volume(void) { return g_sound_volume; }
/** @brief Returns default computer sub-topic (0). @note [asm] DOS VA 0x13b94, 29 bytes. */
int shiploop_default_subtopic(void) { return 0; }
/** @brief Returns default computer topic (0). @note [asm] DOS VA 0x13bb4, 29 bytes. */
int shiploop_default_topic(void) { return 0; }
/** @} */

/** @brief The program's `main`: banner, start-up, intro, game, shut-down.
 *  @note [asm] DOS VA 0x13bd4, 90 bytes. */
void boot_main(int argc, int argv)
{
  char banner[] = "\nStar Trek: The Next Generation, \"A Final Unity\", IBM Version 1.01a";
  char *copyright = "  Copyright (c) 1995, Spectrum HoloByte, Inc.\n";
  puts(banner);
  puts(copyright);
  startup_init();
  boot_sequence();
  sttng_shutdown();
  crt_exit(0);
}

/** @brief Plays the intro movies and enters the main loop.
 *  @note [asm] DOS VA 0x13c2e, 69 bytes. */
void boot_sequence(void)
{
  movie_play("teaser.fvf");
  movie_play("title.fvf");
  movie_mark_seen("shiptour.fvf");
  cpputils_show_palette();
  main_loop();
}

/** @brief Per-frame refresh while legaleze.spr is on screen.
 *  @note [asm] DOS VA 0x13c73, 38 bytes. */
void boot_legal_pump(int unused)
{
  newwins_run_window_events(&g_main_window, RUN_ONCE);
  screen_update_frame();
}
