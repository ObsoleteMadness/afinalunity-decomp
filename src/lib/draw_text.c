/** @file draw_text.c
 *  @brief Draws text in the frame buffer: the font, its colours and shadow, and the width of a text.
 *
 *  The original's routines are assembly; the other platforms use the C next to each.
 *  @cflags -5s -s */
#include "draw_text.h"

extern char *g_current_font;                /**< DOS 0x1052f8 */
extern char *g_font_table[];                /**< DOS 0x1052fc */

#if !defined(PLATFORM_DOS) || defined(TREK_MODERN)
#include "frame_pixels.h"

/** Offsets in the font header; the characters follow, each a width byte and its picture. */
enum FontHeader {
    FONT_ROW_BYTES = 0, FONT_HEIGHT = 1, FONT_FIRST_CHAR = 2, FONT_LAST_CHAR = 3, FONT_CHAR_BYTES = 4, FONT_FIXED_WIDTH = 6, FONT_FLAGS = 7,
    FONT_COLOR_STRIDE = 8, FONT_CHARS = 9
};
#endif

#if defined(PLATFORM_DOS)

char *g_font_saved = 0;                     /**< screen_save_text_state */
int g_text_char_x = 0;                      /**< left edge of the character that is drawn */
unsigned char g_text_color = 0;
unsigned char g_text_shadow_color = 0;
unsigned char g_text_style_flags = 0;       /**< high byte of the font number: 0xc0 shadow, 0x40 one row lower */
unsigned char g_text_draw_color = 0;        /**< colour of the current pass */
unsigned char g_text_saved_style_flags = 0;
unsigned char g_text_saved_color = 0;
short g_text_saved_shadow_color = 0;
unsigned char g_font_char_stride = 0;       /**< pixels of a row of a character in the font */
unsigned char g_text_char_width = 0;
short g_text_char_width_raw = 0;            /**< width byte of the font */
/* the header of the font that is drawn */
unsigned char g_font_header = 0;
unsigned char g_font_height = 0;
short g_font_first_char = 0;
short g_font_char_size = 0;
short g_font_max_width = 0;

#include "../platform/dos/draw_text_asm.h"

#else

enum TextStyle { TEXT_SHADOW_RIGHT = 0x80, TEXT_SHADOW_BELOW = 0x40 };
enum { FONT_IN_COLOR = 1, TEXT_SKIPPED_CHAR = 0xff, FONT_NUMBER_BITS = 0x3fff };

/** Text settings: screen_select_font and screen_set_text_colors. */
struct TextState {
    char *font;
    unsigned char style, color, shadow;
};
static struct TextState text_state, text_state_saved;

/** One pass over a text, in one colour (a font in colours has its own). */
static void draw_text(int x, int y, const unsigned char *string, unsigned char color)
{
    const unsigned char *font = (const unsigned char *)g_current_font, *picture;
    int in_color = font[FONT_FLAGS] & FONT_IN_COLOR, char_bytes = READ_16(font + FONT_CHAR_BYTES);
    int index, width, stride, row, i, k, at, bit;
    for (; *string; string++) {
        if (*string == TEXT_SKIPPED_CHAR) continue;
        index = *string - font[FONT_FIRST_CHAR];
        if (in_color ? index < 0 : (signed char)index < 0) {
            if (!in_color) x -= (signed char)index;
            continue;
        }
        if (*string > font[FONT_LAST_CHAR] + 1) continue;      /* as in text_pixel_width; the original draws what lies behind the font */
        picture = font + FONT_CHARS + index * char_bytes;
        width = font[FONT_FIXED_WIDTH] ? font[FONT_FIXED_WIDTH] : *picture;
        stride = font[FONT_COLOR_STRIDE] > width ? font[FONT_COLOR_STRIDE] : width;
        picture++;
        for (row = 0; row < font[FONT_HEIGHT]; row++) {
            at = x;
            for (i = 0; i < font[FONT_ROW_BYTES]; i++) {
                if (in_color) {
                    for (k = 0; k < stride; k++, at++, picture++) if (k < width) put_pixel(at, y + row, *picture);
                } else {
                    for (bit = 0x80; bit; bit >>= 1, at++) if (*picture & bit) put_pixel(at, y + row, color);
                    picture++;
                }
            }
        }
        x += width;
    }
}

#endif

/** @brief Sets the colours of the text and of its shadow. */
void screen_set_text_colors(int color, int background)
{
#if defined(PLATFORM_DOS)
    screen_set_text_colors_asm();
#else
    text_state.color = (unsigned char)color;
    text_state.shadow = (unsigned char)background;
#endif
}

/** @brief The width in pixels of the first `length` characters of a text. */
int text_pixel_width(const char *text, int length)
{
#if defined(PLATFORM_DOS) && !defined(TREK_MODERN)
    return text_pixel_width_asm();
#else
    const unsigned char *font = (const unsigned char *)g_current_font, *s = (const unsigned char *)text;
    int width = 0;
    for (length &= 0xffff; length > 0 && *s; length--, s++) {
        /* The original reads far behind the font for a character that it lacks (a tab).  The fonts have one more than they say. */
        if (*s < font[FONT_FIRST_CHAR] || *s > font[FONT_LAST_CHAR] + 1) continue;
        width += font[FONT_CHARS + (unsigned char)(*s - font[FONT_FIRST_CHAR]) * READ_16(font + FONT_CHAR_BYTES)];
    }
    return width;
#endif
}

/** @brief Keeps the font and the colours for screen_restore_text_state. */
void screen_save_text_state(void)
{
#if defined(PLATFORM_DOS)
    screen_save_text_state_asm();
#else
    text_state_saved = text_state;
    text_state_saved.font = g_current_font;
#endif
}

/** @brief Sets the font and the colours that screen_save_text_state kept. */
void screen_restore_text_state(void)
{
#if defined(PLATFORM_DOS)
    screen_restore_text_state_asm();
#else
    text_state = text_state_saved;
    g_current_font = text_state_saved.font;
#endif
}

/** @brief Selects the font.  @param font its number, and in the high byte the kind of shadow (TextStyle) */
void screen_select_font(int font)
{
#if defined(PLATFORM_DOS)
    screen_select_font_asm();
#else
    text_state.style = (unsigned char)(font >> 8);
    g_current_font = g_font_table[font & FONT_NUMBER_BITS];
#endif
}

/** @brief screen_draw_text by its other name.
 *  On DOS it is a jump to the next function: Watcom runs on into screen_draw_text, so that one has to follow. */
void screen_draw_string(int x, int y, const char *text)
{
#if defined(PLATFORM_DOS)
    screen_draw_string_asm(); ((void (*)(void))screen_draw_text)();
#else
    screen_draw_text(x, y, text);
#endif
}

/** @brief Draws a text at (x, y), first its shadow if the style asks for one. */
void screen_draw_text(int x, int y, const char *text)
{
#if defined(PLATFORM_DOS)
    screen_draw_text_1(); screen_draw_text_2();
#else
    if (text_state.style & (TEXT_SHADOW_RIGHT | TEXT_SHADOW_BELOW))
        draw_text(x + 1, text_state.style & TEXT_SHADOW_BELOW ? y + 1 : y, (const unsigned char *)text, text_state.shadow);
    draw_text(x, y, (const unsigned char *)text, text_state.color);
#endif
}

#if defined(PLATFORM_DOS)
/** Draws a text whose font has one byte a pixel, and stops at the bottom of the screen; AL is not used for the pixels. In: EBX = x,
 *  EDI = y, ESI = text, EBP = font, AL = colour. */
void text_draw_clipped(void)
{
    text_draw_clipped_1(); text_draw_clipped_2(); text_draw_clipped_3(); text_draw_clipped_4(); text_draw_clipped_5();
}

/** Draws a text whose font has one bit a pixel. A character below the font's first one moves the text on by the difference. In: EBX = x, EDI
 *  = y, ESI = text, EBP = font, AL = colour. */
void text_draw_chars(void)
{
    text_draw_chars_1(); text_draw_chars_2(); text_draw_chars_3(); text_draw_chars_4();
}

#endif
