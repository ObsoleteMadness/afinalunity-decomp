/** @file host.cpp
 *  @brief The program's start in dos-modern, and what a script (platform/shared/script/script.h) needs of MS-DOS.
 *
 *  dos-original has none of this.  In dos-modern the game's files are compiled with other names for four functions (tools/src/link_trek.py): its
 *  `main` is `game_main`, and it asks this file for the mouse's buttons and the keyboard.  That is where the script takes its turns, in place of an
 *  interrupt or a thread.  Without a script the questions go on to lowlevel.asm.
 *  @cflags -5s -ot -s */
#undef main
#undef mouse_press_info
#undef mouse_release_info
#undef bios_kbd_access
#include <conio.h>
#include <direct.h>
#include <dos.h>
#include <i86.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "platform.h"
#include "lowlevel.h"
#include "sttng.h"
#include "platform/shared/layer.h"
#include "platform/shared/version.h"
#include "platform/shared/script/script.h"
#include "platform/shared/script/recorder.h"

extern "C" int g_mouse_x, g_mouse_y, g_mouse_buttons, g_mouse_driver_x, g_mouse_driver_y, g_cursor_moved;
extern "C" unsigned char *g_frame_buffer;
extern "C" unsigned short g_keyboard_map_plain[];       /**< by scan code: the scan code and the letter in one word */
extern "C" int g_game_clock;
extern void game_main(int argc, int argv);

enum { WIDTH = 640, HEIGHT = 480, CLOCK_UNITS_A_SECOND = 0x123, LONGEST_STEP = CLOCK_UNITS_A_SECOND * 60 };

/* ---- the time ---- */

static unsigned clock_units;            /**< of the game's clock since the start; the game sets its clock back after a battle, this one goes on */
static int clock_seen;
static int inside;                      /**< the script is at work */
static int records;                     /**< --record */

unsigned script_milliseconds(void)
{
    int now = g_game_clock, passed = now - clock_seen;
    clock_seen = now;
    if (passed > 0 && passed < LONGEST_STEP) clock_units += passed;
    return clock_units / CLOCK_UNITS_A_SECOND * 1000 + clock_units % CLOCK_UNITS_A_SECOND * 1000 / CLOCK_UNITS_A_SECOND;
}
/** Gives the script its turn, once in each tick of the timer. */
static void script_turn(void)
{
    static int turn_at;
    if (!(script_running() || records) || inside || g_game_clock == turn_at) return;
    turn_at = g_game_clock;
    inside = 1;
    script_step();
    inside = 0;
}
void script_sleep(int milliseconds) { delay(milliseconds); }
void script_hold_time(int) {}
/** Only the computer can be faster: DOSBox has a turbo mode (tools/playthrough.py). */
void script_set_speed(int) {}
void script_seed(int seed) { srand(seed); }
void script_quit(int code)
{
    sttng_shutdown();
    exit(code);
}

/* ---- the mouse ---- */

struct Button { int count, x, y, time; };
static Button pressed[2], released[2];
static int last_pressed, last_released;

static int within(int value, int size) { return value < 0 ? 0 : value >= size ? size - 1 : value; }

/** Moves the mouse as its interrupt does while the display is busy: display_update draws the cursor there. */
void script_mouse(int x, int y)
{
    enum { MOUSE_INTERRUPT = 0x33, SET_POSITION = 4, DRIVER_SCALE = 8 };
    union REGS registers;
    x = within(x, WIDTH);
    y = within(y, HEIGHT);
    memset(&registers, 0, sizeof registers);
    registers.x.eax = SET_POSITION;
    registers.x.ecx = x * DRIVER_SCALE;
    registers.x.edx = y * DRIVER_SCALE;
    int386(MOUSE_INTERRUPT, &registers, &registers);
    g_mouse_x = g_mouse_driver_x = x;
    g_mouse_y = g_mouse_driver_y = y;
    g_cursor_moved = 1;
}
void script_button(int button, int down, int x, int y)
{
    Button *event = down ? &pressed[button] : &released[button];
    script_mouse(x, y);
    event->count++;
    event->x = g_mouse_x;
    event->y = g_mouse_y;
    event->time = g_game_clock;
    if (down) { last_pressed = button; g_mouse_buttons |= 1 << button; }
    else { last_released = button; g_mouse_buttons &= ~(1 << button); }
}
/** Takes the events of the buttons in `mask`; the place and time are those of the last one. */
static ushort take(Button *events, int last, int mask, ushort *x, ushort *y, int *time)
{
    int count = 0, button = mask & 1 ? LEFT_BUTTON : RIGHT_BUTTON;
    if ((mask & 3) == 0) return 0;
    if ((mask & 3) == 3) button = last;
    if (mask & 1) { count += events[LEFT_BUTTON].count; events[LEFT_BUTTON].count = 0; }
    if (mask & 2) { count += events[RIGHT_BUTTON].count; events[RIGHT_BUTTON].count = 0; }
    *x = (ushort)events[button].x;
    *y = (ushort)events[button].y;
    *time = events[button].time;
    return (ushort)count;
}

/* ---- the keyboard ---- */

/** Puts a key where the BIOS keeps those that wait, as the game's keyboard interrupt does. */
void script_key(const char *name, int down)
{
    enum { BIOS_DATA = 0x400, KEYS_HEAD = 0x41a, KEYS_TAIL = 0x41c, KEYS_START = 0x1e, KEYS_END = 0x3e };
    volatile unsigned short *head = (volatile unsigned short *)KEYS_HEAD, *tail = (volatile unsigned short *)KEYS_TAIL;
    unsigned short next = (unsigned short)(*tail + 2), key;
    if (!down) return;
    key = g_keyboard_map_plain[script_scan_code(name)];
    if (next >= KEYS_END) next = KEYS_START;
    if (key == 0 || next == *head) return;
    *(volatile unsigned short *)(BIOS_DATA + *tail) = key;
    *tail = next;
}

/* ---- the picture ---- */

/** Writes the game's picture as a BMP file with the colours that the VGA card has now. */
static int save_picture(const char *name)
{
    enum { COLORS = 256, HEADERS = 54, DAC_READ = 0x3c7, DAC_DATA = 0x3c9 };
    unsigned char header[HEADERS + COLORS * 4];
    int i, k;
    FILE *file = fopen(name, "wb");
    if (!file) return 0;
    memset(header, 0, sizeof header);
    header[0] = 'B';
    header[1] = 'M';
    *(int *)(header + 2) = sizeof header + WIDTH * HEIGHT;
    *(int *)(header + 10) = sizeof header;
    *(int *)(header + 14) = 40;
    *(int *)(header + 18) = WIDTH;
    *(int *)(header + 22) = HEIGHT;
    header[26] = 1;
    header[28] = 8;
    outp(DAC_READ, 0);
    for (i = 0; i < COLORS; i++) for (k = 2; k >= 0; k--) header[HEADERS + i * 4 + k] = (unsigned char)(inp(DAC_DATA) << 2);
    fwrite(header, sizeof header, 1, file);
    for (i = HEIGHT - 1; i >= 0; i--) fwrite(g_frame_buffer + i * WIDTH, WIDTH, 1, file);
    return fclose(file) == 0;
}
int script_platform_command(const char *name, const char *text, int, int)
{
    if (strcmp(name, "shot") != 0) return SCRIPT_UNKNOWN;
    if (!save_picture(text)) script_print("script: %s cannot be written\n", text);
    return SCRIPT_DONE;
}

/* ---- what the game asks ---- */

extern "C" {
ushort script_mouse_presses(char buttons, ushort *x, ushort *y, int *time)
{
    script_turn();
    ushort count = script_running() ? take(pressed, last_pressed, buttons, x, y, time) : mouse_press_info(buttons, x, y, time);
    if (records && count && (buttons & 3) != 3) recorder_button(buttons & 1 ? LEFT_BUTTON : RIGHT_BUTTON, 1, *x, *y);     /* it asks for both only to forget them */
    return count;
}
ushort script_mouse_releases(char buttons, ushort *x, ushort *y, int *time)
{
    ushort count = script_running() ? take(released, last_released, buttons, x, y, time) : mouse_release_info(buttons, x, y, time);
    if (records && count && (buttons & 3) != 3) recorder_button(buttons & 1 ? LEFT_BUTTON : RIGHT_BUTTON, 0, *x, *y);
    return count;
}
uint script_kbd_access(uint function)
{
    script_turn();
    if ((function & 0xff) == 0) while (!bios_kbd_access(1)) script_turn();      /* the game waits for a key */
    uint result = bios_kbd_access(function);
    if (records && (function & 0xff) == 0) recorder_key(result);
    return result;
}
}

/* ---- the start ---- */

static const char USAGE[] =
    "  TREK [--script FILE [--log FILE]] [--record FILE] [--version]\n"
    "--script FILE plays the game from a file (docs/playthrough.md) and writes what happens to SCRIPT.LOG, or to the --log file.\n"
    "--record FILE writes such a file from what you play.\n";

int main(int argc, char **argv)
{
    const char *script = 0, *log = "SCRIPT.LOG", *record = 0;
    int i;
    printf("A Final Unity %s (dos-modern)\n", trek_version);
    for (i = 1; i < argc; i++) {
        if (stricmp(argv[i], "--script") == 0 && i + 1 < argc) script = argv[++i];
        else if (stricmp(argv[i], "--log") == 0 && i + 1 < argc) log = argv[++i];
        else if (stricmp(argv[i], "--record") == 0 && i + 1 < argc) record = argv[++i];
        else if (stricmp(argv[i], "--version") == 0) return 0;
        else { printf(USAGE); return 2; }
    }
    if (script) {
        if (!script_print_to(log)) { printf("%s cannot be written\n", log); return 1; }
        if (!script_load(script)) { printf("%s cannot be read\n", script); return 1; }
    }
    if (record) {
        if (!recorder_open(record)) { printf("%s cannot be written\n", record); return 1; }
        records = 1;
    }
    mkdir("SAVEGAME");          /* the installer of 1995 made it; without it the game saves nothing and does not say so */
    game_main(0, 0);
    return 0;
}
