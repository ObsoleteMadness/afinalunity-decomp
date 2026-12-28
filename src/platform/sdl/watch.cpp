/** @file watch.cpp
 *  @brief The script command `watch DIR [MS]`: what the player sees and hears goes to files, to be compared with another version of the game.
 *
 *  DIR/watch.txt has a line for each picture, sound and film, its fields separated by tabs:
 *      P number time command text screen mode world room said mouse-x mouse-y pointer       S time name volume(%)       F time name
 *  (pointer: arrow, wait, item, or the number of a picture in cursor.dat)
 *  DIR/pictures.bin has the pictures: 256 colours of 4 bytes (blue, green, red, 0) and 640 x 480 numbers of colours, with the mouse pointer drawn.
 *  Each is written as its difference to the one before: a count of lines, then for each its number (480: the colours), the first and the last
 *  byte that changed, and the new bytes from one to the other.  The numbers have two bytes, the low one first.
 *  The C# version writes the same (tests/FinalUnity.Engine.Tests/WatchRecorder.cs of afinalunity-godot), and its tools/compare_watch.py compares them. */
#include "sdl_platform.h"
#include "platform/shared/script/script.h"
#include "screen_size.h"

extern int g_mouse_x, g_mouse_y;            /**< DOS 0x158384 */
extern unsigned char *g_cursor_shape;       /**< DOS 0x1583b8: the picture of the pointer */
extern void *g_cursor_bitmaps;              /**< DOS 0x20fe9c: the pictures of cursor.dat, then those of waitcurs.dat */
extern unsigned short g_cursor_default_image[256];  /**< DOS 0x1583e8 */

namespace {

enum { USUAL_MS = 250, BATTLE_MS = 5000, MOST_TEXT = 4096, COLOR_BYTES = SCREEN_COLORS * 4, PICTURE_BYTES = COLOR_BYTES + SCREEN_WIDTH * SCREEN_HEIGHT };

FILE *lines, *pictures;
std::mutex lines_lock;                      /**< a sound can start from another thread */
std::vector<unsigned char> last(PICTURE_BYTES), now(PICTURE_BYTES);
int interval, count;
unsigned next_time;
std::string last_place;

void put_number(int number) {
    fputc(number & 0xff, pictures);
    fputc(number >> 8, pictures);
}

/** Finds what has changed in a line; false for nothing. */
bool find_change(int from, int length, int *first, int *end) {
    for (*first = 0; *first < length && now[from + *first] == last[from + *first]; ++*first) {}
    for (*end = length; *end > *first && now[from + *end - 1] == last[from + *end - 1]; --*end) {}
    return *first < *end;
}

void write_picture(void) {
    enum { LINES = SCREEN_HEIGHT + 1 };
    int first[LINES], end[LINES], changed = 0;
    for (int line = 0; line < LINES; line++) {
        bool colors = line == SCREEN_HEIGHT;
        if (find_change(colors ? 0 : COLOR_BYTES + line * SCREEN_WIDTH, colors ? (int)COLOR_BYTES : (int)SCREEN_WIDTH, &first[line], &end[line])) changed++;
    }
    put_number(changed);
    for (int line = 0; line < LINES; line++) {
        if (first[line] >= end[line]) continue;
        put_number(line);
        put_number(first[line]);
        put_number(end[line] - 1);
        fwrite(&now[(line == SCREEN_HEIGHT ? 0 : COLOR_BYTES + line * SCREEN_WIDTH) + first[line]], 1, end[line] - first[line], pictures);
    }
    last = now;
}

std::string pointer_name(void) {
    enum { POINTERS = 12, POINTER_BYTES = 23 * 37 * 2, ALL_BYTES = POINTERS * POINTER_BYTES + 15 * 32 * 32 * 2 };
    if (g_cursor_shape == (unsigned char *)g_cursor_default_image) return "arrow";
    std::ptrdiff_t at = g_cursor_shape - (unsigned char *)g_cursor_bitmaps;
    if (at < 0 || at >= ALL_BYTES) return "item";
    return at < POINTERS * POINTER_BYTES ? std::to_string(at / POINTER_BYTES) : "wait";
}

}  // namespace

bool watch_begin(const char *text) {
    char directory[512];
    interval = USUAL_MS;
    if (sscanf(text, "%511s %d", directory, &interval) < 1) return false;
    lines = fopen((std::string(directory) + "/watch.txt").c_str(), "w");
    pictures = fopen((std::string(directory) + "/pictures.bin").c_str(), "wb");
    return lines && pictures;
}

/** Takes a picture when it is time, and whenever the script, the room or what is said has changed. */
void watch_step(void) {
    if (!lines) return;
    char place[MOST_TEXT];
    script_describe(place, sizeof place);
    unsigned time = script_milliseconds();
    if (time < next_time && last_place == place) return;
    last_place = place;
    next_time = time + (strstr(place, "\ttactical\t") ? (unsigned)BATTLE_MS : (unsigned)interval);
    video_indexed_picture(&now[COLOR_BYTES]);
    memcpy(&now[0], screen_colors, COLOR_BYTES);
    for (int i = 3; i < COLOR_BYTES; i += 4) now[i] = 0;
    write_picture();
    std::lock_guard<std::mutex> hold(lines_lock);
    fprintf(lines, "P\t%d\t%u\t%s\t%d\t%d\t%s\n", count++, time, place, g_mouse_x, g_mouse_y, pointer_name().c_str());
}

/** For the game: the start of a sound or a film (include/platform.h). */
void watch_sound(const char *name, int volume) {
    enum { FULL_VOLUME = 0x7fff };
    std::lock_guard<std::mutex> hold(lines_lock);
    if (lines) fprintf(lines, "S\t%u\t%s\t%d\n", script_milliseconds(), name, (volume * 100 + FULL_VOLUME / 2) / FULL_VOLUME);
}
void watch_film(const char *name) {
    std::lock_guard<std::mutex> hold(lines_lock);
    if (lines) fprintf(lines, "F\t%u\t%s\n", script_milliseconds(), name);
}
