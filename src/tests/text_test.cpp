/** @file text_test.cpp
 *  @brief The fonts: how wide texts are, where they wrap and what they look like. */
#include "../platform/sdl/sdl_platform.h"
#include "test_platform.h"
#include "text_test.h"
#include "draw_text.h"
#include "univrtns.h"
#include "colors.h"

extern void *g_frame_buffer;
extern int g_screen_width, g_screen_height;

namespace {
enum { FONTS = 10, WIDTHS = 3 };
const char *const TEXTS[] = {
    "I can't do that.", "Captain, the Garidian ship is hailing us. They say that they have come for one of their own, and that we are to hand her over at once.",
    "Use tricorder on door", "  Two spaces first, then\r\na new line.\r\n\r\nAnd one after an empty line. ", "Incomprehensibilities_without_a_single_space_in_them_go_on_and_on_and_on",
    "", " ", "0123456789 !\"#$%&'()*+,-./:;<=>?@ ABCDEFGHIJKLMNOPQRSTUVWXYZ [\\]^_` abcdefghijklmnopqrstuvwxyz ", "\ttab"};
const int WRAP_AT[WIDTHS] = {320, 100, 80};
}  // namespace

void text_test(void) {
    for (int font = 0; font < FONTS; font++) {
        Digest digest;
        for (std::string copy : TEXTS) {
            if (font == FONT_TINY) for (char &c : copy) c = (char)toupper(c);   /* its file ends after 'a', whatever its header says */
            const char *text = copy.c_str();
            screen_select_font(font);
            digest.number(text_pixel_width(text, (int)strlen(text)));
            for (int width : WRAP_AT) {
                char **lines = univrtns_wrap_text((char *)text, 0, (short)width);
                int count = 0;
                for (; lines[count] != 0; count++) digest.text(lines[count]);
                digest.number(count);
                univrtns_free_lines(lines);
            }
            for (int style = 0; style < 4; style++) {
                memset(g_frame_buffer, 0, (size_t)(g_screen_width * g_screen_height));
                screen_select_font(font | style << 14);
                screen_set_text_colors(0x55, 0x66);
                screen_draw_text(7, 11 + style, text);
                digest.pixels(g_frame_buffer, (size_t)(g_screen_width * 60));
            }
        }
        report("text_font" + std::to_string(font), digest);
    }
}
