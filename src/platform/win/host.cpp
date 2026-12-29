/** @file host.cpp
 *  @brief Windows: the window, its messages, the picture through GDI, the sound card and the program's start.
 *
 *  The picture is drawn in bands of less than 64 KB, which is what Windows 3.1 can take at once from a 32-bit program, and only the bands
 *  that have changed.  On a screen of 256 colours the game's palette is the window's own. */
#undef exit
#undef open
#undef read
#undef lseek
#undef close
#define INCLUDE_MMSYSTEM_H
#include <windows.h>
#if !defined(__WINDOWS_386__)
#include <mmsystem.h>
#endif
#include <direct.h>
#undef _dos_findfirst
#undef _dos_findnext
#include <dos.h>
#include <io.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "platform/shared/one_thread/host.h"
#include "platform/shared/cd.h"
#include "platform/shared/options.h"
#include "platform/shared/version.h"
#include "platform/shared/script/script.h"
#include "platform/shared/script/recorder.h"

#if defined(__WINDOWS_386__)
#define WINDOW_PROC long _export far pascal
#define FAR_ADDRESS(pointer) AllocAlias16(pointer)
#else
#define WINDOW_PROC long CALLBACK
#endif

extern void trek_main(int argc, int argv);
extern "C" void trek_exit(int code);

enum { COLORS = 256, BAND_ROWS = 80, FILM_BAND_ROWS = 40, SCAN_LEFT_SHIFT = 0x2a, SCAN_RIGHT_SHIFT = 0x36 };
static const char TITLE[] = "Star Trek: The Next Generation - A Final Unity";

struct Picture8 { BITMAPINFOHEADER header; union { RGBQUAD color[COLORS]; WORD index[COLORS]; } table; };

static HWND window;
static HPALETTE palette;
static PALETTEENTRY entries[COLORS];
static int own_palette;                         /**< the screen has a palette itself */
static Picture8 picture_info;
static BITMAPINFOHEADER film_info;
static unsigned char previous[PICTURE_WIDTH * PICTURE_HEIGHT], band[PICTURE_WIDTH * BAND_ROWS];
static int previous_valid, closing;
static int view_x, view_y, view_width, view_height;     /**< the picture's place in the window */

/* ---- window ---- */

unsigned host_milliseconds(void) { return timeGetTime(); }

void host_rest(void)
{
#if defined(__WINDOWS_386__)
    host_read_messages();                       /* PeekMessage lets the other programs run */
#else
    Sleep(1);
#endif
}

static void place_picture(void)
{
    RECT area;
    GetClientRect(window, &area);
    int width = area.right, height = area.bottom;
    view_width = width;
    view_height = width * 3 / 4;
    if (view_height > height) { view_height = height; view_width = height * 4 / 3; }
    if (view_width < 1) view_width = 1;
    if (view_height < 1) view_height = 1;
    view_x = (width - view_width) / 2;
    view_y = (height - view_height) / 2;
    previous_valid = 0;
}

static int picture_x(long place) { return ((int)(short)LOWORD(place) - view_x) * PICTURE_WIDTH / view_width; }
static int picture_y(long place) { return ((int)(short)HIWORD(place) - view_y) * PICTURE_HEIGHT / view_height; }

static void key_message(WPARAM key, long details, int down)
{
    int code = (int)(details >> 16 & 0xff);
    if (key == VK_SHIFT) input_shift(code == SCAN_RIGHT_SHIFT ? SHIFT_RIGHT : SHIFT_LEFT, down);
    else if (key == VK_CONTROL) input_shift(SHIFT_CONTROL, down);
    else if (key == VK_MENU) input_shift(SHIFT_ALT, down);
    else input_key(code, down);
}

WINDOW_PROC window_proc(HWND to, UINT message, WPARAM wide, LPARAM details)
{
    switch (message) {
    case WM_ERASEBKGND: {
        RECT area;
        GetClientRect(to, &area);
        FillRect((HDC)wide, &area, (HBRUSH)GetStockObject(BLACK_BRUSH));
        return 1;
    }
    case WM_PAINT: {
        PAINTSTRUCT paint;
        BeginPaint(to, &paint);
        EndPaint(to, &paint);
        previous_valid = 0;
        video_repaint();
        return 0;
    }
    case WM_SIZE:
        window = to;
        place_picture();
        video_repaint();
        return 0;
    case WM_QUERYNEWPALETTE:
    case WM_PALETTECHANGED:
        if (own_palette && (message == WM_QUERYNEWPALETTE || (HWND)wide != to)) {
            previous_valid = 0;
            video_repaint();
        }
        return 0;
    case WM_SETCURSOR:
        if (LOWORD(details) != HTCLIENT) break;
        SetCursor(0);
        return 1;
    case WM_MOUSEMOVE: input_mouse_move(picture_x(details), picture_y(details)); return 0;
    case WM_LBUTTONDOWN: input_mouse_button(0, 1, picture_x(details), picture_y(details)); return 0;
    case WM_LBUTTONUP: input_mouse_button(0, 0, picture_x(details), picture_y(details)); return 0;
    case WM_RBUTTONDOWN: input_mouse_button(1, 1, picture_x(details), picture_y(details)); return 0;
    case WM_RBUTTONUP: input_mouse_button(1, 0, picture_x(details), picture_y(details)); return 0;
    case WM_KEYDOWN: key_message(wide, details, 1); return 0;
    case WM_KEYUP: key_message(wide, details, 0); return 0;
    case WM_SYSKEYDOWN:
        key_message(wide, details, 1);
        if (wide == VK_F4) break;               /* Alt+F4 closes the window */
        return 0;
    case WM_SYSKEYUP: key_message(wide, details, 0); return 0;
    case WM_KILLFOCUS: input_forget_keys(); return 0;
    case WM_CLOSE: closing = 1; return 0;
    }
    return DefWindowProc(to, message, wide, details);
}

void host_read_messages(void)
{
    MSG message;
    while (PeekMessage(&message, 0, 0, 0, PM_REMOVE)) {
        TranslateMessage(&message);
        DispatchMessage(&message);
    }
    if (closing) trek_exit(0);
}

static int open_window(HINSTANCE program, HINSTANCE earlier, int show)
{
    WNDCLASS kind;
    RECT area;
    LOGPALETTE *log;
    char title[120];
    HDC screen;
    int width = GetSystemMetrics(SM_CXSCREEN), height = GetSystemMetrics(SM_CYSCREEN), times = 1, i;
    DWORD style = WS_OVERLAPPEDWINDOW;
#if defined(__WINDOWS_386__)
    earlier = 0;
#endif
    if (!earlier) {
        memset(&kind, 0, sizeof kind);
        kind.lpfnWndProc = (WNDPROC)window_proc;
        kind.hInstance = program;
        kind.hIcon = LoadIcon(0, IDI_APPLICATION);
        kind.lpszClassName = "TrekFinalUnity";
        if (!RegisterClass(&kind)) return 0;
    }
    while (PICTURE_WIDTH * (times + 1) <= width * 9 / 10 && PICTURE_HEIGHT * (times + 1) <= height * 9 / 10) times++;
    SetRect(&area, 0, 0, PICTURE_WIDTH * times, PICTURE_HEIGHT * times);
    if (width <= PICTURE_WIDTH) style = WS_POPUP;               /* the picture is as large as the screen */
    else AdjustWindowRect(&area, style, FALSE);
    int outer_width = area.right - area.left, outer_height = area.bottom - area.top;
    sprintf(title, "%s %s", TITLE, trek_version);
    window = CreateWindow("TrekFinalUnity", title, style, (width - outer_width) / 2, (height - outer_height) / 2, outer_width, outer_height,
                          0, 0, program, 0);
    if (!window) return 0;
    picture_info.header.biSize = sizeof(BITMAPINFOHEADER);
    picture_info.header.biWidth = PICTURE_WIDTH;
    picture_info.header.biHeight = BAND_ROWS;
    picture_info.header.biPlanes = 1;
    picture_info.header.biBitCount = 8;
    film_info = picture_info.header;
    film_info.biWidth = FILM_WIDTH;
    film_info.biHeight = FILM_BAND_ROWS;
    film_info.biBitCount = 24;
    screen = GetDC(window);
    own_palette = (GetDeviceCaps(screen, RASTERCAPS) & RC_PALETTE) != 0;
    ReleaseDC(window, screen);
    if (own_palette) {
        log = (LOGPALETTE *)malloc(sizeof(LOGPALETTE) + COLORS * sizeof(PALETTEENTRY));
        if (!log) return 0;
        log->palVersion = 0x300;
        log->palNumEntries = COLORS;
        for (i = 0; i < COLORS; i++) {
            log->palPalEntry[i] = entries[i];
            picture_info.table.index[i] = (WORD)i;
        }
        palette = CreatePalette(log);
        free(log);
    }
    ShowWindow(window, show);
    place_picture();
    host_read_messages();
    return 1;
}

void host_set_colors(const unsigned char *colors)
{
    int i;
    if (own_palette) {
        for (i = 0; i < COLORS; i++, colors += 3) {
            PALETTEENTRY *entry = &entries[i];
            if (entry->peRed != colors[0] || entry->peGreen != colors[1] || entry->peBlue != colors[2]) previous_valid = 0;
            entry->peRed = colors[0];
            entry->peGreen = colors[1];
            entry->peBlue = colors[2];
        }
        if (previous_valid) return;
        /* AnimatePalette would need PC_RESERVED for all colours, and Windows keeps 20 for itself: the picture stayed black there */
        SetPaletteEntries(palette, 0, COLORS, entries);
        UnrealizeObject(palette);
        return;
    }
    for (i = 0; i < COLORS; i++, colors += 3) {
        RGBQUAD *color = &picture_info.table.color[i];
        if (color->rgbRed != colors[0] || color->rgbGreen != colors[1] || color->rgbBlue != colors[2]) previous_valid = 0;
        color->rgbRed = colors[0];
        color->rgbGreen = colors[1];
        color->rgbBlue = colors[2];
    }
}

static int scaled_y(int y) { return view_y + y * view_height / PICTURE_HEIGHT; }

static HDC begin_drawing(void)
{
    HDC to = GetDC(window);
    SetStretchBltMode(to, COLORONCOLOR);
    if (own_palette) { SelectPalette(to, palette, FALSE); RealizePalette(to); }
    return to;
}
static void end_drawing(HDC to)
{
    if (own_palette) SelectPalette(to, (HPALETTE)GetStockObject(DEFAULT_PALETTE), FALSE);
    ReleaseDC(window, to);
}

void host_show(const unsigned char *picture)
{
    HDC to = 0;
    for (int top = 0; top < PICTURE_HEIGHT; top += BAND_ROWS) {
        const unsigned char *from = picture + top * PICTURE_WIDTH;
        unsigned char *old = previous + top * PICTURE_WIDTH;
        if (previous_valid && memcmp(old, from, sizeof band) == 0) continue;
        memcpy(old, from, sizeof band);
        for (int row = 0; row < BAND_ROWS; row++)               /* a bitmap begins at the bottom */
            memcpy(band + (BAND_ROWS - 1 - row) * PICTURE_WIDTH, from + row * PICTURE_WIDTH, PICTURE_WIDTH);
        if (!to) to = begin_drawing();
        int y = scaled_y(top);
        StretchDIBits(to, view_x, y, view_width, scaled_y(top + BAND_ROWS) - y, 0, 0, PICTURE_WIDTH, BAND_ROWS, (LPSTR)band,
                      (LPBITMAPINFO)&picture_info, own_palette ? DIB_PAL_COLORS : DIB_RGB_COLORS, SRCCOPY);
    }
    if (to) end_drawing(to);
    previous_valid = 1;
}

/** A screen of 256 colours shows a movie with 6 shades of each colour, scattered over 4 x 4 pixels. */
static void show_film_dithered(const unsigned char *pixels)
{
    static const unsigned char order[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
    static unsigned char picture[PICTURE_WIDTH * PICTURE_HEIGHT], colors[COLORS * 3];
    int x, y, i;
    for (i = 0; i < 216; i++) {
        colors[i * 3 + 30] = (unsigned char)(i / 36 * 51);
        colors[i * 3 + 31] = (unsigned char)(i / 6 % 6 * 51);
        colors[i * 3 + 32] = (unsigned char)(i % 6 * 51);
    }
    memset(picture, 10, sizeof picture);
    for (y = 0; y < FILM_HEIGHT * 2; y++) {
        unsigned char *to = picture + (y + FILM_TOP) * PICTURE_WIDTH;
        const unsigned char *from = pixels + y / 2 * FILM_WIDTH * 3;
        for (x = 0; x < PICTURE_WIDTH; x++) {
            int add = order[y & 3][x & 3] * 3 + 1;              /* less than one shade of 51 */
            *to++ = (unsigned char)(10 + (from[2] + add) / 51 * 36 + (from[1] + add) / 51 * 6 + (from[0] + add) / 51);
            if (x & 1) from += 3;
        }
    }
    host_set_colors(colors);
    host_show(picture);
}

void host_show_film(const unsigned char *pixels)
{
    if (own_palette) { show_film_dithered(pixels); return; }
    HDC to = begin_drawing();
    for (int top = 0; top < FILM_HEIGHT; top += FILM_BAND_ROWS) {
        for (int row = 0; row < FILM_BAND_ROWS; row++)
            memcpy(band + (FILM_BAND_ROWS - 1 - row) * FILM_WIDTH * 3, pixels + (top + row) * FILM_WIDTH * 3, FILM_WIDTH * 3);
        int y = scaled_y(FILM_TOP + top * 2);
        StretchDIBits(to, view_x, y, view_width, scaled_y(FILM_TOP + (top + FILM_BAND_ROWS) * 2) - y, 0, 0, FILM_WIDTH, FILM_BAND_ROWS,
                      (LPSTR)band, (LPBITMAPINFO)&film_info, DIB_RGB_COLORS, SRCCOPY);
    }
    end_drawing(to);
    previous_valid = 0;
}

void host_move_mouse(int x, int y)
{
    POINT place;
    if (!window || GetFocus() != window) return;
    place.x = view_x + (x * 2 + 1) * view_width / (PICTURE_WIDTH * 2);
    place.y = view_y + (y * 2 + 1) * view_height / (PICTURE_HEIGHT * 2);
    ClientToScreen(window, &place);
    SetCursorPos(place.x, place.y);
}

void host_beat(void) { script_step(); }

/** A bitmap has its last row first, as the file has. */
int host_save_picture(const char *name)
{
    BITMAPFILEHEADER header;
    BITMAPINFOHEADER info = picture_info.header;
    RGBQUAD colors[COLORS];
    int i;
    FILE *file = fopen(name, "wb");
    if (!file) return 0;
    memset(&header, 0, sizeof header);
    header.bfType = 0x4d42;
    header.bfOffBits = sizeof header + sizeof info + sizeof colors;
    header.bfSize = header.bfOffBits + sizeof previous;
    info.biHeight = PICTURE_HEIGHT;
    for (i = 0; i < COLORS; i++) {
        if (!own_palette) { colors[i] = picture_info.table.color[i]; continue; }
        colors[i].rgbRed = entries[i].peRed;
        colors[i].rgbGreen = entries[i].peGreen;
        colors[i].rgbBlue = entries[i].peBlue;
        colors[i].rgbReserved = 0;
    }
    fwrite(&header, sizeof header, 1, file);
    fwrite(&info, sizeof info, 1, file);
    fwrite(colors, sizeof colors, 1, file);
    for (i = PICTURE_HEIGHT - 1; i >= 0; i--) fwrite(previous + i * PICTURE_WIDTH, PICTURE_WIDTH, 1, file);
    return fclose(file) == 0;
}

void host_message(const char *text)
{
    host_sound_close();
    if (script_running()) { script_print("%s\n", text); script_flush(); return; }
    MessageBox(window, (LPSTR)text, (LPSTR)TITLE, MB_OK | MB_ICONSTOP);
}

/* ---- sound ---- */

static HWAVEOUT card;
static WAVEHDR headers[SOUND_BLOCKS];
static short samples[SOUND_BLOCKS][SOUND_FRAMES * 2];
static int next_block, eight_bits;
#if defined(__WINDOWS_386__)
static DWORD header_address[SOUND_BLOCKS];
#endif

static int open_card(int channels, int bits)
{
    PCMWAVEFORMAT format;
    memset(&format, 0, sizeof format);
    format.wf.wFormatTag = WAVE_FORMAT_PCM;
    format.wf.nChannels = (WORD)channels;
    format.wf.nSamplesPerSec = SOUND_RATE;
    format.wf.nBlockAlign = (WORD)(channels * bits / 8);
    format.wf.nAvgBytesPerSec = SOUND_RATE * format.wf.nBlockAlign;
    format.wBitsPerSample = (WORD)bits;
    return waveOutOpen(&card, (UINT)WAVE_MAPPER, (LPWAVEFORMAT)&format, 0, 0, CALLBACK_NULL) == 0;
}

int host_sound_open(void)
{
    if (waveOutGetNumDevs() == 0) return 0;
    eight_bits = 0;
    if (!open_card(2, 16)) {
        eight_bits = 1;
        if (!open_card(1, 8)) { card = 0; return 0; }
    }
    for (int i = 0; i < SOUND_BLOCKS; i++) {
        memset(&headers[i], 0, sizeof headers[i]);
        headers[i].dwBufferLength = eight_bits ? SOUND_FRAMES : SOUND_FRAMES * 4;
#if defined(__WINDOWS_386__)
        headers[i].lpData = (LPSTR)AllocAlias16(samples[i]);
        header_address[i] = AllocAlias16(&headers[i]);
        _16waveOutPrepareHeader(card, header_address[i], sizeof(WAVEHDR));
#else
        headers[i].lpData = (LPSTR)samples[i];
        waveOutPrepareHeader(card, &headers[i], sizeof(WAVEHDR));
#endif
        headers[i].dwFlags |= WHDR_DONE;
    }
    next_block = 0;
    return 1;
}
int host_sound_wants_block(void) { return card != 0 && (((volatile WAVEHDR *)&headers[next_block])->dwFlags & WHDR_DONE) != 0; }
void host_sound_play(const short *from)
{
    WAVEHDR *header = &headers[next_block];
    short *to = samples[next_block];
    if (eight_bits)
        for (int i = 0; i < SOUND_FRAMES; i++) ((unsigned char *)to)[i] = (unsigned char)(((from[i * 2] + from[i * 2 + 1]) >> 9) + 128);
    else memcpy(to, from, SOUND_FRAMES * 4);
    header->dwFlags &= ~WHDR_DONE;
#if defined(__WINDOWS_386__)
    _16waveOutWrite(card, header_address[next_block], sizeof(WAVEHDR));
#else
    waveOutWrite(card, header, sizeof(WAVEHDR));
#endif
    next_block = (next_block + 1) % SOUND_BLOCKS;
}
void host_sound_close(void)
{
    if (!card) return;
    waveOutReset(card);
    for (int i = 0; i < SOUND_BLOCKS; i++) {
#if defined(__WINDOWS_386__)
        _16waveOutUnprepareHeader(card, header_address[i], sizeof(WAVEHDR));
        FreeAlias16(header_address[i]);
        FreeAlias16((DWORD)headers[i].lpData);
#else
        waveOutUnprepareHeader(card, &headers[i], sizeof(WAVEHDR));
#endif
    }
    waveOutClose(card);
    card = 0;
}

void host_close(void)
{
    host_sound_close();
    if (window) DestroyWindow(window);
    window = 0;
    if (palette) DeleteObject(palette);
    palette = 0;
    timeEndPeriod(1);
}

/* ---- start ---- */

/** The options of a first start: saved games are kept in the current directory, the game is read from its own. */
static void write_options(const char *game)
{
    char here[_MAX_PATH];
    FILE *file;
    if (access("sttng.ini", 0) == 0 || !getcwd(here, sizeof here)) return;
    file = fopen("sttng.ini", "w");
    if (!file) return;
    fprintf(file, FIRST_OPTIONS, here, game);
    fclose(file);
}

#define LONGEST_GAME_PATH 120       /**< the game puts names behind it, in buffers of 144 */

/** Whether the game is here: in a directory, in an image of the CD, or in an image that lies in the directory, whose name is then added. */
static int find_game(char *game)
{
    char name[_MAX_PATH + 16];
    struct find_t found;
    unsigned result;
    sprintf(name, "%s\\sttng.zip", game);
    if (access(name, 0) == 0 || image_open(game)) return 1;
    sprintf(name, "%s\\*.iso", game);
    for (result = _dos_findfirst(name, _A_NORMAL, &found); result == 0; result = _dos_findnext(&found)) {
        sprintf(name, "%s\\%.120s", game, found.name);
        if (strlen(name) < _MAX_PATH && image_open(name)) {
            strcpy(game, name);
            return 1;
        }
    }
    return 0;
}

/** trekwin [GAME DIRECTORY or CD IMAGE] [--speed N] [--script FILE] [--record FILE]; a script writes what happens to script.log */
int PASCAL WinMain(HINSTANCE program, HINSTANCE earlier, LPSTR options, int show)
{
    char line[256], game[_MAX_PATH], *word;
    int length;
    strncpy(line, options, sizeof line - 1);
    line[sizeof line - 1] = 0;
    if (!getcwd(game, sizeof game)) return 1;
    for (word = strtok(line, " \t"); word; word = strtok(0, " \t")) {
        if (strcmp(word, "--speed") == 0) { word = strtok(0, " \t"); if (word) clock_set_speed(atoi(word)); }
        else if (strcmp(word, "--script") == 0) {
            word = strtok(0, " \t");
            if (!word || !script_print_to("script.log") || !script_load(word)) {
                MessageBox(0, "The script cannot be read, or script.log cannot be written.", (LPSTR)TITLE, MB_OK | MB_ICONSTOP);
                return 1;
            }
            show = SW_HIDE;
        }
        else if (strcmp(word, "--record") == 0) {
            word = strtok(0, " \t");
            if (!word || !recorder_open(word)) {
                MessageBox(0, "The file for the recording cannot be written.", (LPSTR)TITLE, MB_OK | MB_ICONSTOP);
                return 1;
            }
        }
        else { strncpy(game, word, sizeof game - 1); game[sizeof game - 1] = 0; }
    }
    length = strlen(game);
    if (length > 0 && game[length - 1] == '\\') game[length - 1] = 0;
    if (length > LONGEST_GAME_PATH) {
        MessageBox(0, "The path of the game's directory is too long.", (LPSTR)TITLE, MB_OK | MB_ICONSTOP);
        return 1;
    }
    if (!find_game(game)) {
        MessageBox(0, "sttng.zip was not found.\nStart the program in your copy of the game's CD, or with its directory or an image of it: trekwin D:", (LPSTR)TITLE, MB_OK | MB_ICONSTOP);
        return 1;
    }
    if (strlen(game) > LONGEST_GAME_PATH) {
        MessageBox(0, "The path of the CD image is too long.", (LPSTR)TITLE, MB_OK | MB_ICONSTOP);
        return 1;
    }
    write_options(game);
    mkdir("savegame");          /* the 1995 installer made it; the game writes no saved game without it */
    timeBeginPeriod(1);
    if (!open_window(program, earlier, show)) return 1;
    trek_main(0, 0);
    trek_exit(0);
    return 0;
}
