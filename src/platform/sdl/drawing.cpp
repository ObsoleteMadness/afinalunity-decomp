/** @file drawing.cpp
 *  @brief Drawing in the 8-bit frame buffer: what platform/dos/lowlevel.asm does, in C++.  The DOS addresses are those of the
 *  assembly routine each function stands for. */
#if defined(PLATFORM_SDL)
#include "sdl_platform.h"
#include "clip_rect.h"
#include "colors.h"
#include "lowlevel.h"
#include "screen_size.h"

extern unsigned char *g_frame_buffer;       /**< DOS 0x10534c */
extern int g_screen_width, g_screen_height; /**< DOS 0x105340 */
extern unsigned char *g_current_font;       /**< DOS 0x105324 */
extern unsigned char *g_font_table[10];     /**< DOS 0x1052fc */

namespace {

typedef unsigned char Byte;

/** Clip rectangle of the pictures (all four edges are drawn). */
ClipRect blit_area = {0, 0, SCREEN_WIDTH - 1, SCREEN_HEIGHT - 1};
Byte blit_transparent = 0;
/** Clip rectangle of lines and pixels, set by screen_set_clip. */
ClipRect line_area = {0, 0, 0, 0};

/** Text settings: screen_select_font and screen_set_text_colors. */
struct TextState {
    Byte *font;
    Byte style, color, shadow;
} text, saved_text;
enum TextStyle { TEXT_SHADOW_RIGHT = 0x80, TEXT_SHADOW_BELOW = 0x40 };
/** Font header; the characters follow, each a width byte and its picture. */
enum FontHeader {
    FONT_ROW_BYTES = 0, FONT_HEIGHT = 1, FONT_FIRST_CHAR = 2, FONT_LAST_CHAR = 3, FONT_CHAR_BYTES = 4, FONT_FIXED_WIDTH = 6, FONT_FLAGS = 7,
    FONT_COLOR_STRIDE = 8, FONT_CHARS = 9
};
enum { FONT_IN_COLOR = 1, TEXT_SKIPPED_CHAR = 0xff };

unsigned read16(const Byte *p) { return p[0] | p[1] << 8; }
unsigned read32(const Byte *p) { return read16(p) | read16(p + 2) << 16; }

/** Writes one pixel.  As on DOS an x outside the screen lands in a neighbouring row; only writes outside the buffer are left out. */
inline void put(int x, int y, Byte color) {
    int at = y * g_screen_width + x;
    if (at >= 0 && at < g_screen_width * g_screen_height) g_frame_buffer[at] = color;
}
inline bool inside(const ClipRect &area, int x, int y) { return x >= area.left && x <= area.right && y >= area.top && y <= area.bottom; }

/** The bits of a packed picture, the highest first. */
class BitReader {
public:
    explicit BitReader(const Byte *from) : next(from), bits(0), count(0) {}
    unsigned peek(int n) {
        while (count < n) { bits = bits << 8 | *next++; count += 8; }
        return (unsigned)(bits >> (count - n)) & ((1u << n) - 1);
    }
    unsigned take(int n) { unsigned value = peek(n); count -= n; return value; }
private:
    const Byte *next;
    uint64_t bits;
    int count;
};

enum PackedKind { PACKED_DELTAS = 1, PACKED_RUNS = 2, PACKED_BEFORE = 3, PACKED_RAW = 4 };

/** Unpacks a picture as runs: calls run(color, count) until `pixels` are done. */
template <class Run> void unpack(const Byte *packed, int width, int pixels, Run run) {
    unsigned header = read32(packed);
    if (header >> 16 == PACKED_BEFORE) {    /* the same picture was stored earlier */
        packed -= read32(packed + 4);
        header = read32(packed);
    }
    Byte background = (Byte)header;
    BitReader bits(packed + 4);
    Byte color = 0xff;
    int count;
    while (pixels > 0) {
        count = 1;
        if (header >> 16 == PACKED_DELTAS) {
            if (bits.peek(1) == 0) {
                unsigned code = bits.take(4);
                color = code & 4 ? color - 1 - (code & 3) : color + 1 + (code & 3);
            } else if (bits.peek(2) == 2) {
                unsigned code = bits.take(7), delta = code >> 3 & 3;
                color = delta & 2 ? color - 1 - (delta & 1) : color + 1 + (delta & 1);
                count = (code & 7) + 1;
            } else if (bits.peek(3) == 6) {
                unsigned code = bits.take(11);
                color = (Byte)((code >> 1 & 0x7f) + 0x80);
                count = (code & 1) + 1;
            } else if (bits.peek(4) == 14) {
                color = background;
                count = (bits.take(9) & 0x1f) + 1;
            } else if (bits.peek(5) == 30) {
                unsigned code = bits.take(16);
                color = (Byte)((code >> 4 & 0x7f) + 0x80);
                count = (code & 15) + 1;
            } else if (bits.peek(6) == 62) {
                unsigned code = bits.take(22);
                color = (Byte)(code >> 8);
                count = (code & 0xff) + 1;
            } else {
                bits.take(7);
                color = background;
                count = width;
            }
        } else if (header >> 16 == PACKED_RUNS) {
            switch (bits.take(2)) {
            case 0: color = background; count = bits.take(8) + 1; break;
            case 1: color = (Byte)bits.take(8); break;
            case 2: color = (Byte)bits.take(8); count = bits.take(3) + 1; break;
            case 3: color = (Byte)bits.take(8); count = bits.take(8) + 1; break;
            }
        } else {
            return;
        }
        if (count > pixels) count = pixels;
        run(color, count);
        pixels -= count;
    }
}

/** For each of `count` pixels of an axis scaled from `from` to `to` pixels, the source pixel (0x32fb0). */
void scale_steps(std::vector<int> &steps, int from, int to, int skip, int count) {
    int error = to, at = 0;
    steps.clear();
    for (int i = 0; i < skip + count; i++) {
        if (i >= skip) steps.push_back(at);
        error -= from;
        while (error <= 0) { at++; error += to; }
    }
}

void draw_text(int x, int y, const Byte *string, Byte color) {
    const Byte *font = g_current_font, *chars = font + FONT_CHARS;
    bool in_color = (font[FONT_FLAGS] & FONT_IN_COLOR) != 0;
    int char_bytes = read16(font + FONT_CHAR_BYTES);
    for (; *string; string++) {
        if (*string == TEXT_SKIPPED_CHAR) continue;
        int index = *string - font[FONT_FIRST_CHAR];
        if (in_color ? index < 0 : (signed char)index < 0) {
            if (!in_color) x -= (signed char)index;
            continue;
        }
        const Byte *picture = chars + index * char_bytes;
        int width = font[FONT_FIXED_WIDTH] ? font[FONT_FIXED_WIDTH] : *picture;
        picture++;
        for (int row = 0; row < font[FONT_HEIGHT]; row++) {
            int at = x;
            for (int i = 0; i < font[FONT_ROW_BYTES]; i++) {
                if (in_color) {
                    int stride = std::max<int>(font[FONT_COLOR_STRIDE], width);
                    for (int k = 0; k < stride; k++, at++, picture++) if (k < width) put(at, y + row, *picture);
                } else {
                    for (int bit = 0x80; bit; bit >>= 1, at++) if (*picture & bit) put(at, y + row, color);
                    picture++;
                }
            }
        }
        x += width;
    }
}

}  // namespace

extern "C" {

void blit_set_transparent_color(char color) { blit_transparent = (Byte)color; }

/** 0x32b99: an opaque copy, without clipping. */
void screen_draw_image(int x, int y, void *image) {
    const Byte *from = (const Byte *)image;
    int width = read16(from), height = read16(from + 2);
    from += 4;
    for (int row = 0; row < height; row++)
        for (int column = 0; column < width; column++) put((short)x + column, (short)y + row, *from++);
}

/** The picture centred on (x, y), without its transparent pixels, clipped. */
void screen_draw_image_clipped(int x, int y, void *image) {
    const Byte *from = (const Byte *)image;
    int width = read16(from), height = read16(from + 2);
    int left = (short)x - width / 2, top = (short)y - height / 2;
    from += 4;
    for (int row = 0; row < height; row++)
        for (int column = 0; column < width; column++, from++)
            if (*from != blit_transparent && inside(blit_area, left + column, top + row)) put(left + column, top + row, *from);
}

void screen_draw_transparent(int x, int y, void *image) {
    const Byte *from = (const Byte *)image;
    int width = read16(from), height = read16(from + 2);
    from += 4;
    for (int row = 0; row < height; row++)
        for (int column = 0; column < width; column++, from++)
            if (*from != TRANSPARENT_COLOR) put((short)x + column, (short)y + row, *from);
}

/** 0x32c44: the picture at `scale` / 256 of its size (the original does not use `size`, its bytes).  (origin_x, origin_y) is the place of the picture's corner relative to (x, y), in
 *  pixels of the unscaled picture. */
void screen_draw_scaled(int x, int y, void *image, int, int scale, int origin_x, int origin_y) {
    const Byte *from = (const Byte *)image;
    int width = read16(from), height = read16(from + 2);
    int scaled_width = width * (short)scale / 256, scaled_height = height * (short)scale / 256;
    from += 4;
    if (width == 0 || height == 0 || scaled_width <= 0 || scaled_height <= 0) return;
    int left = (short)x + (short)origin_x * scaled_width / width, top = (short)y + (short)origin_y * scaled_height / height;
    int first_x = std::max(left, blit_area.left), last_x = std::min(left + scaled_width - 1, blit_area.right);
    int first_y = std::max(top, blit_area.top), last_y = std::min(top + scaled_height - 1, blit_area.bottom);
    if (first_x > last_x || first_y > last_y) return;
    static std::vector<int> columns, rows;
    scale_steps(columns, width, scaled_width, first_x - left, last_x - first_x + 1);
    scale_steps(rows, height, scaled_height, first_y - top, last_y - first_y + 1);
    for (int row = first_y; row <= last_y; row++) {
        const Byte *line = from + rows[row - first_y] * width;
        for (int column = first_x; column <= last_x; column++) {
            Byte color = line[columns[column - first_x]];
            if (color != TRANSPARENT_COLOR) put(column, row, color);
        }
    }
}

void screen_grab_rect(short x, short y, short width, short height, void *pixels, int page) {
    Byte *to = (Byte *)pixels;
    int size = g_screen_width * g_screen_height;
    for (int row = 0; row < height; row++)
        for (int column = 0; column < width; column++) {
            int at = page * size + (y + row) * g_screen_width + x + column;
            *to++ = at >= 0 && at < size ? g_frame_buffer[at] : 0;
        }
}

/** 0x337d0: a packed picture; the background is left out, and what is below the screen. */
void screen_draw_packed(int x, int y, int width, int height, void *packed) {
    Byte background = *(const Byte *)packed;
    int rows = std::min(height, g_screen_height - y), column = 0, row = 0;
    if (read32((const Byte *)packed) >> 16 == PACKED_BEFORE) {
        const Byte *here = (const Byte *)packed;
        background = *(here - read32(here + 4));
    }
    unpack((const Byte *)packed, width, width * rows, [&](Byte color, int count) {
        for (; count > 0; count--) {
            if (color != background) put(x + column, y + row, color);
            if (++column == width) { column = 0; row++; }
        }
    });
}

/** 0x333a0: unpacks a picture into one with a header. */
void image_unpack(int width, int height, void *packed, void *image) {
    const Byte *from = (const Byte *)packed;
    Byte *to = (Byte *)image;
    unsigned header = read32(from);
    if (header >> 16 == PACKED_BEFORE) { from -= read32(from + 4); header = read32(from); }
    to[0] = (Byte)width; to[1] = (Byte)(width >> 8);
    to[2] = (Byte)height; to[3] = (Byte)(height >> 8);
    to += 4;
    if (header >> 16 == PACKED_RAW) {
        from += 4;
        for (int i = 0; i < width * height; i++, to++, from++) if (*from != (Byte)header) *to = *from;
        return;
    }
    unpack(from, width, width * height, [&](Byte color, int count) { memset(to, color, count); to += count; });
}

/** Turns a cursor picture into words: the low byte is ANDed with the screen, the high byte ORed. */
void image_to_masked_words(void *image, void *masked) {
    const Byte *from = (const Byte *)image;
    Byte *to = (Byte *)masked;
    int pixels = read16(from) * read16(from + 2);
    memcpy(to, from, 4);
    for (from += 4, to += 4; pixels > 0; pixels--, from++, to += 2) {
        bool clear = *from == TRANSPARENT_COLOR;
        to[0] = clear ? 0xff : 0;
        to[1] = clear ? 0 : *from;
    }
}

/* ---- text ---- */

void screen_select_font(int font) {
    text.style = (Byte)(font >> 8);
    g_current_font = g_font_table[font & 0x3fff];
}
void screen_set_text_colors(int color, int shadow) { text.color = (Byte)color; text.shadow = (Byte)shadow; }
void screen_save_text_state(void) { saved_text = text; saved_text.font = g_current_font; }
void screen_restore_text_state(void) { text = saved_text; g_current_font = saved_text.font; }

void screen_draw_text(int x, int y, const char *string) {
    if (text.style & (TEXT_SHADOW_RIGHT | TEXT_SHADOW_BELOW))
        draw_text(x + 1, text.style & TEXT_SHADOW_BELOW ? y + 1 : y, (const Byte *)string, text.shadow);
    draw_text(x, y, (const Byte *)string, text.color);
}
void screen_draw_string(int x, int y, const char *string) { screen_draw_text(x, y, string); }

int text_pixel_width(const char *string, int length) {
    const Byte *font = g_current_font, *s = (const Byte *)string;
    int width = 0;
    for (length &= 0xffff; length > 0 && *s; length--, s++)
        width += font[FONT_CHARS + (Byte)(*s - font[FONT_FIRST_CHAR]) * read16(font + FONT_CHAR_BYTES)];
    return width;
}

/* ---- lines ---- */

void screen_set_clip(ClipRect *rect) { line_area = *rect; }

void screen_put_pixel(int x, int y, int color) {
    if (inside(line_area, (short)x, (short)y)) put((short)x, (short)y, (Byte)color);
}
void screen_draw_hline(int y, int left, int right, int color) {
    for (int x = left; x <= right; x++) put(x, y, (Byte)color);
}
void screen_draw_vline(int x, int top, int bottom, int color) {
    for (int y = top; y <= bottom; y++) put(x, y, (Byte)color);
}
/** A line is drawn only when both of its ends are inside the clip rectangle. */
void screen_draw_line(int x1, int y1, int x2, int y2, int color) {
    if (!inside(line_area, (short)x1, (short)y1) || !inside(line_area, (short)x2, (short)y2)) return;
    int dx = abs(x2 - x1), dy = abs(y2 - y1), step_x = x1 < x2 ? 1 : -1, step_y = y1 < y2 ? 1 : -1, error = dx - dy;
    for (;;) {
        put(x1, y1, (Byte)color);
        if (x1 == x2 && y1 == y2) break;
        int twice = 2 * error;
        if (twice > -dy) { error -= dy; x1 += step_x; }
        if (twice < dx) { error += dx; y1 += step_y; }
    }
}

}  // extern "C"
#endif
