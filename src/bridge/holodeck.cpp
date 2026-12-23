/** @file holodeck.cpp
 *  @brief bridge\holodeck.cpp: the holodeck program menu on the bridge / ship (the "holodeck.rm" screen).
 *
 *  DOS STTNG.OVL 0x64c60-0x65400.  holodeck_run builds a menu of the programs found by the movie module (limit 0x28 entries, ids of the
 *  .fvf programs), plays the door, on and off sounds around each program, and plays the chosen movie.  It needs 0x50 power from the
 *  holodeck damage system, else Data says the holodeck is offline (fe090098.vac).  Compiled with Watcom 10.0a `-3s -od -d2 -s`,
 *  compared by tools/src/verify_trek.py.  Logic identical on DOS and Mac. */

#include "platform.h"
#include "types.h"
#include "choice_window.h"
#include "newwins.h"
#include "resmgr.h"
#include "trace.h"

class SHIPUNIT;
int   damage_best_computer_core(SHIPUNIT *systemId);
void  voice_play(const char *name, int mode);
struct DosSample;
DosSample *sound_open_stream(int cue, char *name, signed char loop, int loop_offset, int volume);
DosSample *sound_load_sample(char *filename, char decode, signed char loop);
char  sound_is_playing(void *sample);
void  sounds_service(void);
void  sound_free_sample(void *sample);
int   sound_get_volume(void);
void  sound_play(void *sample, int volume);
void  sounds_fade(int channel, int mode);
void  cpputils_show_picture(const char *name, int mode);
void  cpputils_delay(char mode);
void  cpputils_show_palette(void);
void  screen_mark_dirty(int left, int top, int right, int bottom);
struct HoloProgram {
    char *title;
    int movieId;
};
struct ChoicePosition {
    short x;
    short y;
};
void  movie_list_seen(int *count, HoloProgram *programs, int maxCount);
void  movie_filename_by_id(int movieId, char *name);
char  movie_play_cinematic_sequence(char *name);
void  movie_play(char *name);
int   resmgr_stream_open(char *name, char *info);
void  resmgr_stream_close(int handle);
int   resmgr_entry_ptr(MrgFile *archive, unsigned char index);
class NewwinsWindow;
int   newwins_run_window_events(NewwinsWindow *window, int mode);
extern NewwinsWindow g_main_window;           /**< DOS 0x18aa44 */
/** Chosen instead of a program (a movie number): leave the holodeck. */
#define HOLODECK_LEAVE 0x7fff

extern int  g_sound_volume;            /**< DOS 0x102ac4 */
extern int  g_screen_width;            /**< DOS 0x105340 */
extern int  g_screen_height;           /**< DOS 0x105344 */
extern MrgFile *g_sensor_mrg;          /**< DOS 0x21099c */
extern ChoicePosition g_choice_position;    /**< DOS 0x102f14 */

#define HOLODECK_FILE "..\\bridge\\holodeck.cpp"

int holodeck_menu_cancel(void);

/** @brief Menu callback returning the cancel result code HOLODECK_LEAVE.
 *  @note [asm] DOS VA 0x64c60. */
int holodeck_menu_cancel(void)
{
    return HOLODECK_LEAVE;
}

/** @brief Creates the exit button below @p parent using sensor.mrg icons.
 *  @note [asm] DOS VA 0x64c7d. */
void holodeck_create_exit_button(NewwinsWindow *parent)
{
    NewwinsButton *button = new (HOLODECK_FILE, 0x37) NewwinsButton(
        parent, 0x1e4, 0x1aa, 0x25c, 0x1d3,
        resmgr_entry_ptr(g_sensor_mrg, 1),
        resmgr_entry_ptr(g_sensor_mrg, 0),
        0, holodeck_menu_cancel);
}

/** @brief Runs the holodeck screen: displays available programs and plays chosen movies until cancelled.
 *  @note [asm] DOS VA 0x64d14. */
int holodeck_run(void)
{
    if (damage_best_computer_core(0) < 0x50) {
        voice_play("fe090098.vac", 1);
        return 0;
    }

    HoloProgram programs[40];
    char *titles[40];
    void *soundOn;
    void *soundOff;
    void *soundAck;
    ChoicePosition savedPos;
    NewwinsWindow *window;
    void *doorSample;

    window = new (HOLODECK_FILE, 0x59) NewwinsWindow(&g_main_window, 0, 0, 1, 1, 0);
    doorSample = sound_open_stream(0x15, "holodoor.mac", 0, 0, g_sound_volume);
    soundOff = sound_load_sample("holooff.mac", 0, 0);
    soundOn = sound_load_sample("holoon.mac", 0, 0);
    soundAck = sound_load_sample("baknwlgd.mac", 0, 0);
    g_sensor_mrg = new (HOLODECK_FILE, 0x61) MrgFile("sensor.mrg");
    holodeck_create_exit_button(window);
    while (sound_is_playing(doorSample)) {
        sounds_service();
    }
    sound_play(soundOn, sound_get_volume());
    cpputils_show_picture("holodeck.rm", 3);
    screen_mark_dirty(0, 0, g_screen_width - 1, g_screen_height - 1);
    savedPos = g_choice_position;
    g_choice_position.x = 0x32;
    g_choice_position.y = 0x32;

    int count;
    movie_list_seen(&count, programs, 0x28);
    int index;
    for (index = 0; index < count; ++index) {
        titles[index] = programs[index].title;
    }
    ChoiceWindow *menu = new (HOLODECK_FILE, 0x78) ChoiceWindow(0x78, 0x28, titles, count);
    ((FramedWindow *)menu)->line_gap = 0;
    ((FramedWindow *)menu)->flags &= ~0x800;

    for (;;) {
        int choice = newwins_run_window_events((NewwinsWindow *)menu, 1);
        if (choice != HOLODECK_LEAVE) {
            choice = programs[choice].movieId;
        }
        if (choice == HOLODECK_LEAVE) {
            sound_play(doorSample, sound_get_volume());
            while (sound_is_playing(doorSample)) {
                sounds_service();
            }
            break;
        }
        sound_play(soundAck, sound_get_volume());
        while (sound_is_playing(soundAck)) {
            sounds_service();
        }
        char movieName[128];
        movie_filename_by_id(choice, movieName);
        char resourceInfo[4];
        int handle = resmgr_stream_open(movieName, resourceInfo);
        if (handle >= 0) {
            resmgr_stream_close(handle);
        } else {
            delete menu;
            menu = 0;
        }
        if (movie_play_cinematic_sequence(movieName)) {
            sound_play(soundOn, sound_get_volume());
            sounds_fade(2, 2);
            while (sound_is_playing(soundOn)) {
                sounds_service();
            }
            movie_play(movieName);
            sound_play(soundOff, sound_get_volume());
            cpputils_delay(3);
            cpputils_show_palette();
            screen_mark_dirty(0, 0, g_screen_width - 1, g_screen_height - 1);
        }
        if (menu == 0) {
            menu = new (HOLODECK_FILE, 0xb3) ChoiceWindow(0x78, 0x28, titles, count);
            ((FramedWindow *)menu)->line_gap = 0;
            ((FramedWindow *)menu)->flags &= ~0x800;
        }
    }

    g_choice_position = savedPos;
    if (doorSample != 0) sound_free_sample(doorSample);
    if (soundOff != 0) sound_free_sample(soundOff);
    if (soundOn != 0) sound_free_sample(soundOn);
    if (soundAck != 0) sound_free_sample(soundAck);
    delete g_sensor_mrg;
    delete menu;
    delete window;
    return 0;
}
