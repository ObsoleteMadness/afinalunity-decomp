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
#define NOPROTO_sttng_shutdown
#define NOPROTO_mouse_set_range_x
#define NOPROTO_mouse_set_range_y
#define NOPROTO_blit_set_transparent_color
#include "protos_loose.h"
#include "engineering_env.h"
#include "space_env.h"

/** Screen-doubling option flag; the target pointer of g_options[13] in the INI table. [dec] (DOS 0x158398) */
extern int g_screen_double_flag;  /**< DOS 0x158398 */

/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] (DOS 0x1896a4) */
extern SpcEnv *g_space_env;  /**< DOS 0x1896a4 */

/** Engineering environment record (freed by mech_engineering_destroy); +0xac is a toggled byte flag here. [asm] (DOS 0x1896a0) */
extern EngEnv *g_engineering_env;  /**< DOS 0x1896a0 */

/** Current ship object compared against in the damage_* routines. [asm] (DOS 0x1896a8) */
extern SHIPUNIT *g_player_systems;  /**< DOS 0x1896a8 */

/** Data directory prefix prepended to sttng.zip, MISC\ and VOICE\ resource paths. [dec] (DOS 0x1895f0) */
extern byte g_cd_path;  /**< DOS 0x1895f0 */

/** Phaser/beam animation state block initialised by phasanim_load_impact_images at start-up. [inf] (DOS 0x2101c0) */
extern byte g_phaser_beam;  /**< DOS 0x2101c0 */

/** C runtime stderr stream passed to crt_fprintf (fprintf) for the fatal 'could not find resource file' message. [inf] (DOS 0x168838) */
extern byte g_crt_stderr;  /**< DOS 0x168838 */

/** Non-zero when the UNIVBE video driver must be installed at start (UV_install) and removed at exit (UV_exit). [inf] (DOS 0x189681) */
extern byte g_univbe_install;  /**< DOS 0x189681 */

/** Framebuffer width in pixels (used for the clip span in result_general/result_ship). [asm] (DOS 0x105340) */
extern unsigned short g_screen_width;  /**< DOS 0x105340 */
/** Framebuffer height in pixels. [asm] (DOS 0x105344) */
extern unsigned short g_screen_height;  /**< DOS 0x105344 */

void sttng_shutdown(void);
void sttng_fatal_error(int code, char *message, int unused);
void lists_free_pools();
void blit_set_transparent_color(unsigned char mode);
void mouse_set_range_x(unsigned short min_x, unsigned short max_x);
void mouse_set_range_y(unsigned short min_y, unsigned short max_y);
void config_read(void);
int crt_sprintf(char *text, const char *format, ...);
int crt_stat(const char *path, void *info);
int crt_fprintf(void *file, const char *format, ...);
void crt_exit(int code);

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
  config_read();
  crt_sprintf(path_buf, "%ssttng.zip", &g_cd_path);
  if (crt_stat(path_buf, stat_buf) < 0) {
    crt_fprintf(&g_crt_stderr,
                 "Fatal error.  Could not find resource file - Check CDPath in sttng.ini.\n");
    mono_debug_shutdown();
    crt_exit(0);
  }
#if defined(PLATFORM_DOS)
  if (*(char *)&g_univbe_install != '\0') {
    if (UV_install(".\\", 1) == 0) {
      sttng_fatal_error(1, "Error installing UNIVBE.DRV", config_error_exit_code());
    }
  }
#endif
  keyboard_install();
  if (timer_install() < 0) {
    puts("Timer initialization failure\n");
    sttng_fatal_error(1, "Timer initialization failure", config_error_exit_code());
  }
  if (display_init() < 0) {
    sttng_fatal_error(1, "Error initializing VESA driver.  Check VESA driver.", config_error_exit_code());
  }
  if (mouse_init() < 0) {
    sttng_fatal_error(1, "Couldn\'t initialize mouse.  Check mouse driver.", config_error_exit_code());
  }
  timer_set_rate(0x4000);
  mouse_set_range_x(0, g_screen_width - 1);
  mouse_hide();
  if (g_screen_double_flag != 0) {
    mouse_set_range_y(0, g_screen_height - 1);
  }
  else {
    mouse_set_range_y(0, g_screen_height * 2 - 1);
  }
  newwins_register_resource("legaleze.spr");
  legal_sprite = 0;
  crt_sprintf(path_buf, "%slegaleze.spr", &g_cd_path);
  if (crt_stat(path_buf, stat_buf) < 0) {
    legal_res = 0;
  }
  else {
    legal_res = resmgr_background_start("legaleze.spr");
  }
  if (legal_res != 0) {
    do {
      resmgr_background_read(100, &stream_bytes);
    } while (stream_bytes < 64000);
    legal_sprite = new("..\\main\\sttng.cpp", 0x176) Sprite(0, 0);
    legal_sprite->set_file((char *)legal_res);
    legal_sprite->set_animation(0);
  }
  resmgr_init(boot_legal_pump);
  sounds_init();
  if (legal_res != 0) {
    int i;
    for (i = 0; i < 10; ++i) {
      resmgr_background_read(200, &stream_bytes);
    }
    legal_sprite->set_animation(1);
    do {
      do {
        resmgr_background_read(200, &stream_bytes);
      } while (legal_sprite->get_script_position() > (unsigned int)legal_res + stream_bytes);
      if (key_read() == 0x1b) break;
      boot_legal_pump(0);
    } while (!(legal_sprite->get_flags() & 4));
    mem_free((int)legal_res, "..\\main\\sttng.cpp", 0x18d);
    delete legal_sprite;
    resmgr_background_finish();
  }
  awaycurs_load_cursors();
  fonts_load();
  sprite_load_names();
  movie_table_load();
  blit_set_transparent_color(0xd);
  astro_load_state();
  newwins_icon_map();
  phasanim_load_impact_images((PhaserBeam *)&g_phaser_beam);
  g_engineering_env = mech_engineering_create();
  if (g_engineering_env == 0) {
    mono_print("%s\n", "Couldn\'t create engineering.");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\main\\sttng.cpp", 0x1a6);
    sttng_fatal_error(0, "Couldn\'t create engineering.", config_error_exit_code());
  }
  g_space_env = space_environment_create();
  if (g_space_env == 0) {
    mono_print("%s\n", "Couldn\'t create space combat.");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\main\\sttng.cpp", 0x1ab);
    sttng_fatal_error(0, "Couldn\'t create space combat.", config_error_exit_code());
  }
  g_player_systems = gl_ship_create(0);
  if (g_player_systems == 0) {
    mono_print("%s\n", "Couldn\'t create the enterprise engineering systems.\n");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\main\\sttng.cpp", 0x1b0);
    sttng_fatal_error(0, "Couldn\'t create the enterprise engineering systems.\n", config_error_exit_code());
  }
  fx_set_alert_level_quiet(4);
  vmstate_create();
  trigger_load_dat();
  bridge_load_sounds();
  mouse_show();
  critical_error_install();
}

/** @brief Shut-down, the reverse of startup_init.  [dec] 0x14178
 *  @note NEAR (179 against 180 bytes): the original pushes the constant 0 of the first call as `xor eax,eax; push eax`. */
void sttng_shutdown(void)

{
  bridge_cleanup_sprites('\0');
  space_environment_destroy();
  mech_engineering_destroy();
  bridge_free_sounds();
  trigger_free_all();
  vmstate_free();
  if (g_player_systems != 0) {
    g_player_systems->free_systems();
  }
  object_free_diffs();
  newwins_free_images();
  movie_table_free();
  sprite_free_names();
  sounds_shutdown();
  fonts_free();
  awaycurs_free_cursors();
  resmgr_close_archive();
  mouse_hide();
  mouse_reset();
  display_shutdown();
  critical_error_remove();
  mono_debug_shutdown();
  lists_free_pools();
  timer_set_rate(0);
  timer_remove();
  keyboard_remove();
#if defined(PLATFORM_DOS)
  if (*(char *)&g_univbe_install != '\0') {
    UV_exit();
  }
#endif
  return;
}

/** @brief Fatal start-up/run-time error: shut the game down, print @p message and exit with @p code.
 *  @note [asm] DOS VA 0x1422c, 46 bytes. */
void sttng_fatal_error(int code, char *message, int unused)
{
  sttng_shutdown();
  puts(message);
  crt_exit(code);
}

/** @brief Returns where a sprite is in its script (+0x44, the next block).
 *  @note [asm] DOS VA 0x142a8, 31 bytes.
 *  @note Looks out of place in this file: probably an inline function of a header, of which the compiler left one copy in the first module that used it. [inf] */
int Sprite::get_script_position()
{
  return (int)this->cursor;
}

/** @brief Returns the field at +0x38 of a sprite record (its flag word).
 *  @note [asm] DOS VA 0x142c8, 31 bytes.
 *  @note Looks out of place in this file: probably an inline function of a header, of which the compiler left one copy in the first module that used it. [inf] */
int Sprite::get_flags()
{
  return this->state;
}
