/** @file shiploop.cpp
 *  @brief Program entry and the top-level mode loop of A Final Unity (original source "..\main\shiploop.cpp").
 *
 *  `boot_main` is the C `main` (called straight from the runtime start-up, no arguments are read).  After start-up it plays the
 *  teaser and title movies and enters `main_loop`, which calls one "mode" function after another.  Every mode returns a code:
 *  low byte = next screen, byte 1 = entrance or argument.
 *
 *  Game logic is identical on DOS and Mac (DOS 0x1319a..0x13c98 / Mac `shiploop`), so there is a single body.
 *  Compiled with Watcom 10.0a `-5s -od -d2 -s`; tools/src/verify_trek.py compares the bytes with STTNG.OVL. */

#include "platform.h"
#include "types.h"
#include <stdio.h>
#include <time.h>
#include "lists.h"
#include "object.h"
#include "sprite.h"

/** Sound volume setting (read by sound_get_volume / shiploop_get_sound_volume). Lives in the INI/options data area. [asm] (DOS 0x102ac4) */
extern undefined4 g_sound_volume;  /**< DOS 0x102ac4 */

/** Window record pumped while legaleze.spr is on screen (boot_legal_pump). [inf] (DOS 0x18aa44) */
extern undefined1 g_main_window;  /**< DOS 0x18aa44 */

/** Empty string literal passed as the first argument of ui_reset in main_loop. [inf] (DOS 0xf0872) */
extern undefined1 g_shiploop_empty_title;  /**< DOS 0xf0872 */

/** Second empty string literal (ui_reset after the transporter room). [inf] (DOS 0xf0873) */
extern undefined1 g_main_window, g_shiploop_empty_title, g_transporter_empty_title;  /**< DOS 0xf0873 */

extern "C" {
}

class Computer {
public:
    Computer();                                           /**< DOS 0x54d35 */
    void *operator new(size_t size, const char *file, int line) { return util_alloc_zeroed(size, file, line); }
    byte data[0x358];
};

void  seed_random(unsigned int);                               /**< DOS 0xb1b79 (runtime: srand) */
void  astro_reset_status(void);
void  sprite_show(void *spr, int z);                           /**< DOS 0x124b8 */
unsigned char file_exists(const char *name);                   /**< DOS 0x21bab */
void  write_savegame(int slot);
void  ui_reset(void *tag, unsigned char a, int b, int c);      /**< DOS 0x22828 */
void  ui_set_mask(int mask);                                   /**< DOS 0x237a0 */
int   input_pending(int arg);                                  /**< DOS 0x3d791 */
unsigned bridge_loop(int arg, Object *lead);
unsigned transporter_room_loop(void);
unsigned bridge_viewscreen_session(int mode, int arg);
short astro_updating_records_per(short a, short b, short c, short d, short e, short f);
short computer_run(Computer *comp, int a, int b);
unsigned space_run_combat(void);
unsigned mech_engineering_frame(void);
short mech_check_game_over(short code);
void  units_control_audio(int a, int b, int c, unsigned char d, undefined4 e);
unsigned holodeck_run(void);
unsigned cpputils_run_ending(int arg);
void  converse_replay_free_all(void);
void  sounds_fade(int ch, int mode);
void  bridge_cleanup_sprites(unsigned char flag);
char  load_world(int world, char reload);
void  load_screen(int screen, unsigned char flag);
void  away_ui_build(void);
void  screen_place_away_team(void *rec, unsigned char a, unsigned char b, int d);
unsigned away_mission_loop(int flag);
void  config_return_to_ship(int world);

extern Computer *g_computer_screen;
extern short g_course_sector;                 /**< 0x210344 */
extern short g_course_system;                 /**< 0x210346 */
extern short g_course_planet;                 /**< 0x210348 */
extern short g_course_body;               /**< 0x21034c */
extern unsigned short g_astro_flags;    /**< 0x21034a */
extern Sprite *g_bridge_title_sprite;          /**< 0x210960 */
extern undefined4 g_space_mode;             /**< 0x210ae8 */
extern undefined4 g_reactor_warning_active;             /**< 0x210df8 */

void  main_loop(void);
void  boot_sequence(void);
void  movie_play(...);
void  movie_mark_seen(...);
void  cpputils_show_palette(...);
void  newwins_run_window_events(...);
void  screen_update_frame(...);
void  startup_init(...);
void  sttng_shutdown(void);
void  crt_exit(...);

undefined4 shiploop_default_body(void);
undefined4 shiploop_default_station(void);
undefined4 shiploop_default_moon(void);
undefined4 shiploop_default_planet(void);
undefined4 shiploop_default_system(void);
undefined4 shiploop_default_sector(void);
undefined4 shiploop_get_sound_volume(void);
undefined4 shiploop_default_subtopic(void);
undefined4 shiploop_default_topic(void);

/** Screen (mode) codes returned by the mode functions and kept in `g_vmstate->screen`.  [dec] shiploop 0x1319a. */
enum Screen {
    SCREEN_BRIDGE = 0,           /**< bridge_loop 0x61d75 */
    SCREEN_TRANSPORTER = 1,      /**< transporter_room_loop 0x696db; result 0x0b = beam down */
    SCREEN_VIEWSCREEN = 2,       /**< bridge_viewscreen_session 0x63278 */
    SCREEN_ASTRO = 4,            /**< astro 0x4828f */
    SCREEN_COMPUTER = 5,         /**< computer 0x55723 */
    SCREEN_ENGINEERING_A = 7,    /**< space_run_combat then mech_check_game_over */
    SCREEN_ENGINEERING_B = 9,    /**< mech_engineering_frame then mech_check_game_over */
    SCREEN_HOLODECK = 10,        /**< holodeck_run */
    SCREEN_ENDING = 0xfe,        /**< game ended; entrance = ending code (cpputils_run_ending) */
    SCREEN_QUIT = 0xff,
    SCREEN_AWAY_RESUME = 0xff00  /**< re-enter the away mission */
};

/** @brief The game's top-level mode dispatch loop.
 *  @note [asm] DOS VA 0x1319a, 1824 bytes. */
void main_loop(void)
{
  undefined4 savedEngineering;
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
  g_vmstate->world = 0x5f;
  if (next == 0) {
    static char title_resource[] = "brdgtitl.spr";
    g_bridge_title_sprite = new("..\\main\\shiploop.cpp", 0xd3) Sprite(title_resource, 0);
    sprite_show(g_bridge_title_sprite, -100);
  }
  if (!file_exists("savegame.0")) {
    write_savegame(-1);
  }

  while (!done) {
    ui_reset(&g_shiploop_empty_title, 0, 0, 0);
    ui_set_mask(0x7fff);
    while (input_pending(0) > 0) { }
    screen = next & 0xff;
    arg = (short)((int)(next & 0xff00) >> 8);
    if (arg == 0xff) {
      arg = 0;
      switch (screen) {
      case 0:
      case 0x5f:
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
    switch ((int)screen) {
    case -1:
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
      lastMode = 4;
      if (arg == 0) {
        next = astro_updating_records_per((short)shiploop_default_sector(), (short)shiploop_default_system(), (short)shiploop_default_planet(),
                                          (short)shiploop_default_moon(), (short)shiploop_default_station(), (short)shiploop_default_body());
      } else if ((short)(g_astro_flags & 0xf0) == (short)0x40) {
        next = astro_updating_records_per(g_course_sector, g_course_system, g_course_planet, -1, -1, g_course_body);
      } else {
        next = astro_updating_records_per(g_course_sector, g_course_system, g_course_planet, -1, g_course_body, -1);
      }
      break;
    case SCREEN_COMPUTER:
      lastMode = 0;
      if (arg == 0) {
        next = computer_run(g_computer_screen, shiploop_default_topic(), shiploop_default_subtopic());
      } else {
        next = computer_run(g_computer_screen, 1, arg - 1);
      }
      break;
    case SCREEN_ENGINEERING_A:
      savedEngineering = (*(undefined4 *)&g_game_clock);
      g_vmstate->teamLead = 0;
      lastMode = 7;
      g_space_mode = (short)lastMode;
      g_reactor_warning_active = 0;
      next = space_run_combat();
      next = mech_check_game_over((short)next);
      if (g_vmstate->teamLead != 0) lead = g_vmstate->teamLead;
      units_control_audio(0, 3, 8, 0, shiploop_get_sound_volume());
      (*(undefined4 *)&g_game_clock) = savedEngineering;
      break;
    case SCREEN_ENGINEERING_B:
      savedEngineering = (*(undefined4 *)&g_game_clock);
      g_vmstate->teamLead = 0;
      lastMode = 9;
      g_space_mode = (short)lastMode;
      g_reactor_warning_active = 0;
      next = mech_engineering_frame();
      next = mech_check_game_over((short)next);
      if (g_vmstate->teamLead != 0) lead = g_vmstate->teamLead;
      units_control_audio(0, 3, 8, 0, shiploop_get_sound_volume());
      (*(undefined4 *)&g_game_clock) = savedEngineering;
      break;
    case SCREEN_HOLODECK:
      lastMode = 0;
      next = holodeck_run();
      break;
    case SCREEN_TRANSPORTER:
      lastMode = SCREEN_TRANSPORTER;
      next = transporter_room_loop();
      ui_reset(&g_transporter_empty_title, 0, 0, 0);
      screen = next & 0xff;
      arg = (int)(next & 0xff00) >> 8;
      if (screen == 0xb) {
        lastMode = 0;
        bridge_cleanup_sprites(1);
        sounds_fade(2, 3);
        converse_replay_free_all();
        load_world(g_vmstate->beamWorld != 8 ? g_vmstate->beamWorld : 5, 0);
        g_vmstate->nextEntrance = g_vmstate->beamEntrance;
        load_screen(g_vmstate->beamScreen, 0);
        away_ui_build();
        undefined4 *member;
        for (member = (undefined4 *)g_vmstate->awayTeam; member != 0; member = (undefined4 *)member[2]) {
          undefined4 recE = *member;
          undefined4 recD = member[1];
          undefined4 recC = 0;
          undefined4 recA[2];
          recA[0] = *member;
          recA[1] = 0;
          screen_place_away_team(recA, 0, 1, recD);
        }
        int prevWorld = g_vmstate->world;
        next = away_mission_loop(g_vmstate->world != 6 ? (signed char)1 : (signed char)0);
        if (next != 0xff) {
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
      if (next != 0xff) {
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
undefined4 shiploop_default_body(void) { return 0xffffffff; }
/** @brief Returns default astrogation station argument (-1). @note [asm] DOS VA 0x13ad4, 29 bytes. */
undefined4 shiploop_default_station(void) { return 0xffffffff; }
/** @brief Returns default astrogation moon argument (-1). @note [asm] DOS VA 0x13af4, 29 bytes. */
undefined4 shiploop_default_moon(void) { return 0xffffffff; }
/** @brief Returns default astrogation planet argument (-1). @note [asm] DOS VA 0x13b14, 29 bytes. */
undefined4 shiploop_default_planet(void) { return 0xffffffff; }
/** @brief Returns default astrogation system argument (-1). @note [asm] DOS VA 0x13b34, 29 bytes. */
undefined4 shiploop_default_system(void) { return 0xffffffff; }
/** @brief Returns default astrogation sector argument (-1). @note [asm] DOS VA 0x13b54, 29 bytes. */
undefined4 shiploop_default_sector(void) { return 0xffffffff; }
/** @brief UI sound parameter passed to the engineering mode's 0x74bb4 call. @note [asm] DOS VA 0x13b74, 30 bytes. */
undefined4 shiploop_get_sound_volume(void) { return g_sound_volume; }
/** @brief Returns default computer sub-topic (0). @note [asm] DOS VA 0x13b94, 29 bytes. */
undefined4 shiploop_default_subtopic(void) { return 0; }
/** @brief Returns default computer topic (0). @note [asm] DOS VA 0x13bb4, 29 bytes. */
undefined4 shiploop_default_topic(void) { return 0; }
/** @} */

/** @brief The program's `main`: banner, start-up, intro, game, shut-down.
 *  @note [asm] DOS VA 0x13bd4, 90 bytes. */
void boot_main(undefined4 argc, undefined4 argv)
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
void boot_legal_pump(undefined4 unused)
{
  newwins_run_window_events(&g_main_window, 0);
  screen_update_frame();
}
