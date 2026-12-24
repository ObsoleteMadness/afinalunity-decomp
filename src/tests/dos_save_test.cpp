/** @file dos_save_test.cpp
 *  @brief The DOS side of the saved games' tests: `SAVETEST save` or `SAVETEST resave`, the same steps as save_test.cpp.  It takes the place
 *  of the game's main; tools/test_trek.py links it with the game's own DOS code, runs it in DOSBox and compares its saved games with the
 *  SDL version's.  tools/src/original_test.py puts the same code into a copy of the original program, where it calls the original's
 *  functions: so it uses only runtime functions that the original has too. */
#include <dos.h>
#include <stdio.h>
#include <string.h>
#include "platform.h"
#include "types.h"
#include "codes.h"
#include "colors.h"
#include "classes.h"
#include "globals.h"
#include "adminmnu.h"
#include "astro.h"
#include "awaycurs.h"
#include "bridge.h"
#include "computer.h"
#include "config.h"
#include "crt.h"
#include "fvfaudio.h"
#include "fx.h"
#include "gl.h"
#include "lowlevel.h"
#include "mech.h"
#include "movie.h"
#include "newwins.h"
#include "object_codes.h"
#include "resmgr.h"
#include "sounds.h"
#include "space.h"
#include "sprite.h"
#include "trigger.h"
#include "util.h"
#include "save_changes.h"

extern int g_game_clock;
extern int g_volume_fade;
extern "C" int g_palette_fade;
extern SpcEnv *g_space_env;
extern EngEnv *g_engineering_env;
extern SHIPUNIT *g_player_systems;
extern Computer *g_computer_screen;

enum { START_CLOCK = 0x123 * 60, FADE_CLOCK_UNITS = 1000, TIMER_INTERRUPT = 8 };

static int checks, failures;
static void (__interrupt __far *old_timer)();

/** Adds a line to LOG.TXT. */
static void log_line(const char *format, const char *text, int number)
{
    FILE *file = crt_fopen("LOG.TXT", "a");

    if (file == 0) return;
    if (text != 0) crt_fprintf(file, format, text);
    else crt_fprintf(file, format, checks, number);
    crt_fclose(file);
}

static void check(int passed, char *what)
{
    checks++;
    if (!passed) {
        failures++;
        log_line("FAILED %s\n", what, 0);
    }
}

/** The game waits for the clock only while it fades: every fade ends at once, as in test_platform.cpp. */
static void __interrupt __far end_fades()
{
    if (g_volume_fade != 0 || g_palette_fade != 0) {
        g_volume_fade = 0;
        g_palette_fade = 0;
        g_game_clock += FADE_CLOCK_UNITS;
    }
    _chain_intr(old_timer);
}

static void no_progress(int) {}

/** COMPSTAT is shorter than what the computer copies of it: on DOS the rest is whatever was in memory, elsewhere 0. */
static void clear_unread_readings(void)
{
    int size = 0;
    void *state = resmgr_load("COMPSTAT", &size);

    check(state != 0, "COMPSTAT");
    if (size < COMPUTER_SAVED_BYTES) memset((char *)&g_computer_screen->hidden + size, 0, COMPUTER_SAVED_BYTES - size);
    resmgr_free(state);
}

/** startup_init (main/sttng.cpp) without the title, as game_start in test_platform.cpp. */
static void start_game(void)
{
    config_read();
    check(display_init() >= 0, "display_init");
    check(mouse_init() >= 0, "mouse_init");
    resmgr_init(no_progress);
    crt_srand(1);
    g_game_clock = START_CLOCK;
    sounds_init();
    awaycurs_load_cursors();
    fonts_load();
    sprite_load_names();
    movie_table_load();
    blit_set_transparent_color(TRANSPARENT_COLOR);
    astro_load_state();
    newwins_icon_map();
    g_engineering_env = mech_engineering_create();
    g_space_env = space_environment_create();
    g_player_systems = gl_ship_create(0);
    fx_set_alert_level_quiet(ALERT_SHIELDS_UP);
    vmstate_create();
    trigger_load_dat();
    bridge_load_sounds();
    g_computer_screen = new("test", 0) Computer();
    clear_unread_readings();
    astro_reset_status();
    g_vmstate->world = WORLD_ENTERPRISE;
    save_name_slots();
}

/** Loads the game in slot @p slot and saves it in the next one. */
static void load_and_save(int slot)
{
    char what[32];

    sprintf(what, "loading savegame.%d", slot + 1);
    check(load_savegame(slot) != -1, what);
    write_savegame(slot + 1);
}

int main(int argc, char **argv)
{
    int slot;

    if (argc != 2) return 2;
    old_timer = _dos_getvect(TIMER_INTERRUPT);
    _dos_setvect(TIMER_INTERRUPT, end_fades);
    start_game();
    if (strcmp(argv[1], "save") == 0) {
        write_savegame(0);
        check(save_change_the_world(), "loading the worlds");
        write_savegame(1);
    }
    for (slot = 1; slot < 4; slot++) load_and_save(slot);
    sounds_shutdown();          /* as sttng_shutdown: no driver may call back into a program that has ended */
    mouse_hide();
    mouse_reset();
    display_shutdown();
    _dos_setvect(TIMER_INTERRUPT, old_timer);
    log_line("checks %d failures %d\n", 0, failures);
    return failures != 0;
}
