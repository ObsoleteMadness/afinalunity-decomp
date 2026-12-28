/** @file test_platform.cpp
 *  @brief The platform layer of the tests in place of platform/sdl's video, audio, timer and main, and of the shared screen and mixer: no window, no sound card and no
 *  threads.  The clock moves only when the game looks at the sound, so that a test does the same on every computer, however slow. */
#include "../platform/sdl/sdl_platform.h"
#include "../platform/shared/sos_driver.h"
#include "test_platform.h"
#include "classes.h"
#include "globals.h"
#include "config.h"
#include "lowlevel.h"
#include "palette.h"
#include "screen_size.h"
#include "resmgr.h"
#include "sounds.h"
#include "awaycurs.h"
#include "fvfaudio.h"
#include "sprite.h"
#include "movie.h"
#include "astro.h"
#include "newwins.h"
#include "mech.h"
#include "space.h"
#include "gl.h"
#include "fx.h"
#include "trigger.h"
#include "computer.h"
#include "bridge.h"
#include "codes.h"
#include "object_codes.h"
#include "../platform/sdl/crash.h"
#include "sttng.h"
#include "draw_image.h"
#include "colors.h"

extern void *g_frame_buffer;
extern unsigned char *g_screen_row_table[];
extern int g_screen_width, g_screen_height;
static int game_clock;
extern "C" int *clock_now(void) { return &game_clock; }
extern SpcEnv *g_space_env;
extern char g_cd_path[];
extern EngEnv *g_engineering_env;
extern SHIPUNIT *g_player_systems;
extern Computer *g_computer_screen;
extern int g_volume_fade, g_palette_fade;

namespace {
enum { MOVIE_PIXELS = 320 * 200, VOICES = 32, BYTES_PER_LOOK = 512, SAMPLE_RATE = 22050 };

struct Voice { bool active, continued; _SOS_START_SAMPLE block; unsigned at, played; };
Voice voices[VOICES];
Digest *picture_digest, *heard;
int pictures_left, pictures_shown;

void press_escape(void) {
    SDL_Event event = {};
    event.type = SDL_EVENT_KEY_DOWN;
    event.key.scancode = SDL_SCANCODE_ESCAPE;
    input_event(event);
}

/** Plays some bytes of a voice, as the sound card would. */
void advance(int number, unsigned bytes) {
    Voice &voice = voices[number];
    for (int turns = 0; bytes > 0 && voice.active && turns < 8;) {
        unsigned some = std::min(bytes, (unsigned)voice.block.dwSampleSize - voice.at);
        if (some > 0) {
            if (heard) heard->fields(voice.block.lpSamplePtr + voice.at, "h", some / 2);
            voice.at += some;
            voice.played += some;
            bytes -= some;
            continue;
        }
        turns++;
        voice.continued = false;
        if (voice.block.lpCallback) voice.block.lpCallback(0, _SAMPLE_PROCESSED, number);
        if (voice.continued) continue;
        voice.active = false;
        if (voice.block.lpCallback) voice.block.lpCallback(0, _SAMPLE_DONE, number);
    }
}

/** The game waits for the clock while it fades sound and screen, and only then: this thread ends every fade at once, 1000 clock units
 *  later, so that the time after it is the same everywhere. */
std::atomic<bool> fading_ends(true);
int SDLCALL end_fades(void *) {
    enum { FADE_CLOCK_UNITS = 1000 };
    while (fading_ends) {
        if (__atomic_load_n(&g_volume_fade, __ATOMIC_SEQ_CST) || __atomic_load_n(&g_palette_fade, __ATOMIC_SEQ_CST)) {
            __atomic_store_n(&g_volume_fade, 0, __ATOMIC_SEQ_CST);
            __atomic_store_n(&g_palette_fade, 0, __ATOMIC_SEQ_CST);
            __atomic_fetch_add(&g_game_clock, FADE_CLOCK_UNITS, __ATOMIC_SEQ_CST);
        }
        SDL_Delay(1);
    }
    return 0;
}
void no_progress(int) {}

const char OPTIONS[] =
    "Audio=SB16\nPort=0x220\nIRQ=0x7\nDMA=0x5\nVideo=HI16\nSound=ON\nMusic=ON\nVoices=ON\nMovies=ON\nAdvice=0x0\nVolMusic=0x7fff\n"
    "VolSound=0x7fff\nDialogs=OFF\nScale=ON\nDPixel=ON\nPath=C:\\STTNG\\\nCD=D:\\\nUniVESA=OFF\n";
}  // namespace

/* ---- video ---- */
const char *video_open(void) { return 0; }
void video_run(void) {}
/** The game ends itself: with an error, for a test never asks it to. */
void platform_leave(int) {
    fprintf(stderr, "the game ended itself: %s\n", crt_error_text().c_str());
    fflush(0);
    _Exit(1);
}
void video_show_film(const unsigned char *pixels) {
    static unsigned picture[MOVIE_PIXELS];
    if (!pixels || !picture_digest || pictures_left <= 0) return;
    for (int i = 0; i < MOVIE_PIXELS; i++, pixels += 3) picture[i] = pixels[2] << 16 | pixels[1] << 8 | pixels[0];
    picture_digest->fields(picture, "i", MOVIE_PIXELS);
    pictures_shown++;
    if (--pictures_left == 0) press_escape();
}

extern "C" {
int display_init(void) {
    g_screen_width = SCREEN_WIDTH;
    g_screen_height = SCREEN_HEIGHT;
    for (int y = 0; y < SCREEN_HEIGHT; y++) g_screen_row_table[y] = (unsigned char *)g_frame_buffer + y * SCREEN_WIDTH;
    return 0;
}
int display_shutdown(void) { return 0; }
void display_restore_mode(void) {}
int display_set_movie_mode(int) { return SCREEN_WIDTH * 2; }
void display_update(void) {}
void screen_mark_dirty(int, int, int, int) {}
void screen_xor_frame(int, int, int, int) {}
void palette_write(void *, int, int) {}
void palette_write_queue(char *) {}
void dac_put(unsigned char *, unsigned char *, unsigned char *) {}
void dac_get(unsigned char *r, unsigned char *g, unsigned char *b) { memset(r, 0, 256); memset(g, 0, 256); memset(b, 0, 256); }
void dac_load(void) {}
int movie_double_init(int, int, int, void *) { return 1; }
int movie_double_present(void) { return 0; }
int movie_double_close(void) { return 0; }
void movie_double_page_address(void) {}

/* ---- the clock ---- */
int timer_install(void) { return 0; }
void timer_remove(void) {}
void timer_set_callback(void (*)(void)) {}
void timer_set_rate(int) {}
void delay(unsigned) {}
}
void timer_stop_thread(void) {}
void clock_beat(void) {}
void clock_look(void) {}
void clock_wait(unsigned milliseconds) { SDL_Delay(milliseconds); }
uint64_t clock_ns(void) { return SDL_GetTicksNS(); }
void clock_set_speed(int) {}
void clock_hold(void) {}
void clock_release(void) {}
void video_picture(unsigned *) {}
void video_indexed_picture(unsigned char *) {}
unsigned screen_colors[SCREEN_COLORS];

/* ---- sound ---- */
void audio_lock(void) {}
void audio_unlock(void) {}
WORD sosDIGIInitSystem(LPSTR, WORD) { return 0; }
WORD sosDIGIUnInitSystem(void) { return 0; }
WORD sosDIGIInitDriver(WORD, _SOS_HARDWARE *, _SOS_INIT_DRIVER *, LPWORD driver) { *driver = 0; return 0; }
WORD sosDIGIUnInitDriver(WORD, WORD, WORD) { return 0; }
WORD sosDIGIGetDeviceCaps(WORD, LPSOSDEVICECAPS caps) {
    memset(caps, 0, sizeof *caps);
    caps->wBitsPerSample = 16;
    caps->wChannels = 2;
    return 0;
}
WORD sosDIGILockMemory(void) { return 0; }
WORD sosDIGIUnLockMemory(void) { return 0; }
WORD sosDIGIStartSample(WORD, _SOS_START_SAMPLE *sample) {
    for (int i = 0; i < VOICES; i++)
        if (!voices[i].active) { voices[i] = Voice{true, false, *sample, 0, 0}; return i; }
    return (WORD)-1;
}
WORD sosDIGIContinueSample(WORD, WORD handle, _SOS_START_SAMPLE *sample) {
    voices[handle].block = *sample;
    voices[handle].at = 0;
    voices[handle].continued = true;
    return 0;
}
WORD sosDIGIStopSample(WORD, WORD handle) { if (handle < VOICES) voices[handle].active = false; return 0; }
WORD sosDIGISampleDone(WORD, WORD handle) { return handle >= VOICES || !voices[handle].active; }
WORD sosDIGIGetBytesProcessed(WORD, WORD handle) {
    if (handle >= VOICES) return 0;
    advance(handle, BYTES_PER_LOOK);
    return voices[handle].played;
}
WORD sosDIGISetMasterVolume(WORD, WORD) { return 0; }
WORD sosDIGISetPanLocation(WORD, WORD, WORD) { return 0; }

/* ---- the game ---- */
void archive_open(const std::string &game, const std::string &work) {
    SDL_CreateDirectory(work.c_str());
    files_set_directories(work, game);
    if (FILE *file = fopen((work + "/sttng.ini").c_str(), "w")) { fputs(OPTIONS, file); fclose(file); }
    config_read();
    display_init();
    mouse_init();
    resmgr_init(no_progress);
}

/** startup_init (main/sttng.cpp) without the title and the interrupts. */
void game_start(const std::string &game, const std::string &work) {
    enum { START_CLOCK = 0x123 * 60 };
    archive_open(game, work);
    SDL_CreateThread(end_fades, "fades", 0);
    srand(1);
    g_game_clock = START_CLOCK;
    sounds_init();
    awaycurs_load_cursors();
    fonts_load();
    sprite_load_names();
    movie_table_load();
    blit_set_transparent_color((char)TRANSPARENT_COLOR);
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
    astro_reset_status();
    g_vmstate->world = WORLD_ENTERPRISE;
}

int movie_digest(const char *name, int frames, Digest *pictures, Digest *sound) {
    char file[64];
    snprintf(file, sizeof file, "%s", name);
    picture_digest = pictures;
    heard = sound;
    pictures_left = frames;
    pictures_shown = 0;
    movie_play(file);
    picture_digest = heard = 0;
    return pictures_shown;
}

void sound_digest(char *name, Digest *sound) {
    enum { MOST_LOOKS = 100000 };
    heard = sound;
    AudioSample *sample = sound_load_sample(name, 0, 0);
    if (CHECK(sample != 0)) {
        int looks = 0;
        sound_play(sample, 0x7fff);
        do {
            for (int i = 0; i < VOICES; i++) advance(i, BYTES_PER_LOOK);
            sounds_service();
        } while (sound_is_playing(sample) && ++looks < MOST_LOOKS);
        CHECK(looks < MOST_LOOKS);
        sound->number(looks);
        sound_free_sample(sample);
    }
    heard = 0;
}
