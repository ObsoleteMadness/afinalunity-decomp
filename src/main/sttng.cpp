/** @file sttng.cpp
 *  @brief main\sttng.cpp: start-up and shut-down of the game (called from boot_main in shiploop.cpp).
 *
 *  DOS STTNG.OVL 0x13c99-0x142e7.  `startup_init` brings up the debug monitor, config, the resource archive STTNG.ZIP, the timer, the VESA
 *  driver and the mouse, shows the legal screen, creates the engineering, space-combat and ship-unit environments and the VM state, and
 *  loads the trigger table.  `sttng_shutdown` undoes it in reverse.  The DOS/VESA/mouse/timer work happens inside the callees (the
 *  awayteam_* platform layer), so no `#if` is needed here: the call sequence is identical on Mac.  Compiled with Watcom 10.0a
 *  `-3s -od -d2 -s` and compared by tools/src/verify_trek.py. */

#include "platform.h"
#include "types.h"
#include <stdio.h>
#include "classes.h"
#include "globals.h"
#include "sprite.h"
#include "uvbelib.h"
#define NOPROTO_lists_free_pools   /* declared below with its real (void) signature */
#define NOPROTO_sttng_shutdown
#define NOPROTO_awayteam_35498
#define NOPROTO_awayteam_354b3
#define NOPROTO_awayteam_330a9
#include "protos_loose.h"

/** Screen-doubling option flag; the target pointer of g_options[13] in the INI table. [dec] Was Ghidra DAT_00158398 (DOS 0x158398). */
#define g_screen_double_flag (DAT_00158398)

/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] Was Ghidra DAT_001896a4 (DOS 0x1896a4). */
#define g_space_env_ptr (DAT_001896a4)

/** Engineering environment record (freed by mech_engineering_destroyed); +0xac is a toggled byte flag here. [asm] Was Ghidra DAT_001896a0 (DOS 0x1896a0). */
#define g_engineering_env (DAT_001896a0)

/** Current ship object compared against in the damage_* routines. [asm] Was Ghidra DAT_001896a8 (DOS 0x1896a8). */
#define g_player_ship (DAT_001896a8)

/** Data directory prefix prepended to sttng.zip, MISC\ and VOICE\ resource paths. [dec] Was Ghidra DAT_001895f0 (DOS 0x1895f0). */
#define g_data_dir_prefix (DAT_001895f0)

/** Phaser/beam animation state block initialised by phasanim_41f14 at start-up. [inf] Was Ghidra DAT_002101c0 (DOS 0x2101c0). */
#define g_phasanim_state (DAT_002101c0)

/** C runtime stderr stream passed to runtime_b1af5 (fprintf) for the fatal 'could not find resource file' message. [inf] Was Ghidra DAT_00168838 (DOS 0x168838). */
#define g_crt_stderr (DAT_00168838)

/** Non-zero when the UNIVBE video driver must be installed at start (UV_install) and removed at exit (UV_exit). [inf] Was Ghidra DAT_00189681 (DOS 0x189681). */
#define g_univbe_install (DAT_00189681)

/** Framebuffer width in pixels (used for the clip span in result_general/result_ship). [asm] Was Ghidra DAT_00105340 (DOS 0x105340). */
#define g_screen_width  (*(unsigned short *)&DAT_00105340)
/** Framebuffer height in pixels. [asm] Was Ghidra DAT_00105344 (DOS 0x105344). */
#define g_screen_height (*(unsigned short *)&DAT_00105344)

void sttng_shutdown(void);
void sttng_fatal_error(undefined4 code, char *message, undefined4 unused);
undefined4 sttng_142a8(int rec);
undefined4 sttng_142c8(int rec);
void lists_free_pools();
void awayteam_330a9(unsigned char mode);
void awayteam_35498(unsigned short min_x, unsigned short max_x);
void awayteam_354b3(unsigned short min_y, unsigned short max_y);
int config_12517(...);
int gl_70513(...);
int lists_02b9e4(...);
int mech_6a934(...);
int mech_6ab91(...);
int movie_19998(...);
int phasanim_41f14(...);
int resmgr_20fb9(...);
int resmgr_21880(...);
int runtime_b0b03(...);
int runtime_b1595(...);
int runtime_b1af5(...);
int runtime_b1bbd(...);
int space_8117b(...);
int space_812a6(...);
int sprite_23bcc(...);
int timer(...);

/** @brief Start-up: debug monitor, config, STTNG.ZIP, timer, VESA, mouse, legal screen, engineering/space/ship environments, VM state,
 *  trigger table.
 *  @note [asm] DOS VA 0x13c99, 1247 bytes. */
void startup_init(void)
{
  char path_buf[100];
  char stat_buf[72];
  Sprite *legal_sprite;
  void *legal_res;
  int stream_bytes;

  mono_debug_init();
  config_12517();
  runtime_b0b03(path_buf, "%ssttng.zip", &g_data_dir_prefix);
  if (runtime_b1595(path_buf, stat_buf) < 0) {
    runtime_b1af5(&g_crt_stderr,
                 "Fatal error.  Could not find resource file - Check CDPath in sttng.ini.\n");
    mono_debug_shutdown();
    runtime_b1bbd(0);
  }
#if defined(PLATFORM_DOS)
  if (*(char *)&g_univbe_install != '\0') {
    if (UV_install(".\\", 1) == 0) {
      sttng_fatal_error(1, "Error installing UNIVBE.DRV", config_error_exit_code());
    }
  }
#endif
  awayteam_36a54();
  if (awayteam_357ae() < 0) {
    puts("Timer initialization failure\n");
    sttng_fatal_error(1, "Timer initialization failure", config_error_exit_code());
  }
  if ((int)awayteam_34240() < 0) {
    sttng_fatal_error(1, "Error initializing VESA driver.  Check VESA driver.", config_error_exit_code());
  }
  if ((int)mouse_init() < 0) {
    sttng_fatal_error(1, "Couldn\'t initialize mouse.  Check mouse driver.", config_error_exit_code());
  }
  awayteam_358be(0x4000);
  awayteam_35498(0, g_screen_width - 1);
  mouse_hide();
  if (g_screen_double_flag != 0) {
    awayteam_354b3(0, g_screen_height - 1);
  }
  else {
    awayteam_354b3(0, g_screen_height * 2 - 1);
  }
  newwins_register_resource("legaleze.spr");
  legal_sprite = 0;
  runtime_b0b03(path_buf, "%slegaleze.spr", &g_data_dir_prefix);
  if (runtime_b1595(path_buf, stat_buf) < 0) {
    legal_res = 0;
  }
  else {
    legal_res = resmgr_2175d("legaleze.spr");
  }
  if (legal_res != 0) {
    do {
      resmgr_21880(100, &stream_bytes);
    } while (stream_bytes < 64000);
    legal_sprite = new("..\\main\\sttng.cpp", 0x176) Sprite(0, 0);
    sprite_set_file(legal_sprite, legal_res);
    sprite_set_animation(legal_sprite, 0);
  }
  resmgr_20fb9(boot_legal_pump);
  sounds_init();
  if (legal_res != 0) {
    int i;
    for (i = 0; i < 10; ++i) {
      resmgr_21880(200, &stream_bytes);
    }
    sprite_set_animation(legal_sprite, 1);
    do {
      do {
        resmgr_21880(200, &stream_bytes);
      } while (sttng_142a8((int)legal_sprite) > (unsigned int)legal_res + stream_bytes);
      if (key_read() == 0x1b) break;
      boot_legal_pump(0);
    } while (!(bool)(sttng_142c8((int)legal_sprite) & 4));
    sprite_free(legal_res, "..\\main\\sttng.cpp", 0x18d);
    delete legal_sprite;
    resmgr_21a7a();
  }
  awaycurs_load_cursors();
  fvfaudio_1673c();
  sprite_23bcc();
  movie_19998();
  awayteam_330a9(0xd);
  astro_load_state();
  newwins_icon_map();
  phasanim_41f14(&g_phasanim_state);
  g_engineering_env = mech_6a934();
  if (g_engineering_env == 0) {
    mono_print("%s\n", "Couldn\'t create engineering.");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\main\\sttng.cpp", 0x1a6);
    sttng_fatal_error(0, "Couldn\'t create engineering.", config_error_exit_code());
  }
  g_space_env_ptr = space_8117b();
  if (g_space_env_ptr == 0) {
    mono_print("%s\n", "Couldn\'t create space combat.");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\main\\sttng.cpp", 0x1ab);
    sttng_fatal_error(0, "Couldn\'t create space combat.", config_error_exit_code());
  }
  g_player_ship = gl_70513(0);
  if (g_player_ship == 0) {
    mono_print("%s\n", "Couldn\'t create the enterprise engineering systems.\n");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\main\\sttng.cpp", 0x1b0);
    sttng_fatal_error(0, "Couldn\'t create the enterprise engineering systems.\n", config_error_exit_code());
  }
  fx_7a2cc(4);
  vmstate_create();
  trigger_load_dat();
  bridge_5f33c();
  mouse_show();
  awayteam_36248();
}

/** @brief Shut-down, the reverse of startup_init.  [dec] 0x14178
 *  @note NEAR (179 against 180 bytes): the original pushes the constant 0 of the first call as `xor eax,eax; push eax`. */
void sttng_shutdown(void)

{
  bridge_6231d('\0');
  space_812a6();
  mech_6ab91();
  bridge_5f3fc();
  trigger_free_all();
  vmstate_free();
  if (g_player_ship != 0) {
    gl_70a3c(g_player_ship);
  }
  object_free_diffs();
  newwins_free_images();
  movie_19ccd();
  sprite_free_names();
  sounds_shutdown();
  fvfaudio_167a1();
  awaycurs_3d61a();
  resmgr_21595();
  mouse_hide();
  awayteam_35490();
  awayteam_342db();
  awayteam_362a4();
  mono_debug_shutdown();
  lists_free_pools();
  awayteam_358be(0);
  awayteam_3585e();
  awayteam_36aff();
#if defined(PLATFORM_DOS)
  if (*(char *)&g_univbe_install != '\0') {
    UV_exit();
  }
#endif
  return;
}

/** @brief Fatal start-up/run-time error: shut the game down, print @p message and exit with @p code.
 *  @note [asm] DOS VA 0x1422c, 46 bytes. */
void sttng_fatal_error(undefined4 code, char *message, undefined4 unused)
{
  sttng_shutdown();
  puts(message);
  runtime_b1bbd(code);
}

/** @brief Returns the field at +0x44 of a sprite record (its stored end time).
 *  @note [asm] DOS VA 0x142a8, 31 bytes. */
undefined4 sttng_142a8(int rec)
{
  return *(undefined4 *)(rec + 0x44);
}

/** @brief Returns the field at +0x38 of a sprite record (its flag word).
 *  @note [asm] DOS VA 0x142c8, 31 bytes. */
undefined4 sttng_142c8(int rec)
{
  return *(undefined4 *)(rec + 0x38);
}
