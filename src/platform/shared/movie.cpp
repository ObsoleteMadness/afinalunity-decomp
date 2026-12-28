/** @file movie.cpp
 *  @brief The video codec of the FVF movies: the interface of lib/fvf.c and platform/dos/fvfcodec.asm, decoding to blue, green and red.
 *
 *  A picture is 4000 blocks of 4 x 4 green pixels and two planes of half the size for red and blue, 1000 blocks each.  A frame gives each
 *  block as a shrunk and rotated part of the picture before it (the "fractal" code), a moved copy, raw pixels, or unchanged.  See
 *  docs/engine/fvf-codec.md.  In the C++ of 1994, for every platform. */
#include <stdlib.h>
#include <string.h>
#include "platform/shared/layer.h"
#include "fvd_codec.h"
#include "fvfaudio.h"
#include "fvflock.h"
#include "lowlevel.h"

extern "C" unsigned char *g_fvf_ring;           /**< DOS 0x1897a8: the sound ring of platform/dos/fvfaudio_opt.cpp */
extern "C" unsigned g_fvf_ring_write, g_fvf_ring_free, g_fvf_16bit;

typedef unsigned char Byte;

enum { COLUMNS = 320, ROWS = 200, LUMA_BLOCKS = 4000, ALL_BLOCKS = 6000, LUMA_BYTES = COLUMNS * ROWS, COLOR_BYTES = LUMA_BYTES / 2 };
enum { STATUS_ROW = COLUMNS / 4, BLOCK_TABLE = 6200, KEY_FRAME_PASSES = 16, MOTION_VECTORS = 256 };
enum FrameFlag { FRAME_KEY = 1, FRAME_SWAP = 4, FRAME_SKIP = 8 };
enum BlockOp { OP_SHRUNK_LAST = 3, OP_UNCHANGED = 4, OP_MOVED = 5, OP_RAW = 6, OP_EXTENDED = 7 };
enum ExtendedOp { EXTENDED_SHRUNK_LAST = 7, EXTENDED_UNCHANGED = 12, EXTENDED_PIXELS = 15 };
enum { STATUS_CHANGED = 0, STATUS_COPIED = 2, STATUS_SAME = 3 };
const long INVALID_SIZE = -11;
/** The planes follow each other, as motion may read past the end of one. */
enum { MEMORY_BYTES = 2 * LUMA_BYTES + 2 * COLOR_BYTES, MARGIN = 0x9000 };

class Decoder {
public:
    void start(void);
    void frame(const Byte *chunk);
    Byte picture[COLUMNS * ROWS * 3];

private:
    Byte memory[MEMORY_BYTES + 2 * MARGIN];
    int front, back, color_front, color_back;
    int offsets[BLOCK_TABLE], status_index[BLOCK_TABLE];
    Byte status[BLOCK_TABLE + STATUS_ROW + 2];
    Byte scaled[128][256];              /**< a pixel at 3/4 brightness plus a change of -256 .. 252 */
    Byte motion[MOTION_VECTORS * 2];
    int copied_status;
    Byte outside;                       /**< for a movie that is damaged */
    int block_built;

    Byte &at(int offset) {
        if (offset >= -MARGIN && offset < MEMORY_BYTES + MARGIN) return memory[MARGIN + offset];
        outside = 0;
        return outside;
    }
    void copy_block(int to, int from) {
        for (int row = 0; row < 4; row++) for (int i = 0; i < 4; i++) at(to + row * COLUMNS + i) = at(from + row * COLUMNS + i);
    }
    static int source_offset(int place) { return place % (COLUMNS / 2) * 2 + place / (COLUMNS / 2) * 2 * COLUMNS; }
    void shrink(int to, int from, int size, int turn, const Byte *brightness);
    const Byte *shrink_small(const Byte *d, int to, int from_plane);
    void unchanged(int block, int to_plane, int from_plane);
    void decode(const Byte *d, int to_plane, int color_to, int from_plane, int color_from);
    void build_squares(int left, int right, int top, int size, int blocks, int status_top);
    void build_tables(void);
    void compose(int luma, int color);
};

static Decoder *decoder;

void Decoder::start(void) {
    memset(this, 0, sizeof *this);
    memset(memory, 0xab, sizeof memory);
    back = LUMA_BYTES;
    color_front = 2 * LUMA_BYTES;
    color_back = 2 * LUMA_BYTES + COLOR_BYTES;
    copied_status = STATUS_COPIED;
    build_tables();
}

static Byte clip(int value) { return (Byte)(value < 0 ? 0 : value > 255 ? 255 : value); }

/** The order of the blocks: 16 x 16 squares (8 x 8 in the colour planes) in rows, and in each the 4 x 4 blocks in zigzag. */
void Decoder::build_squares(int left, int right, int top, int size, int blocks, int status_top) {
    for (int x = left; x < right; x += size)
        for (int j = 0; j < blocks; j++, block_built++) {
            int column = (j & 1) + (j >> 1 & 2), row = (j >> 1 & 1) + (j >> 2 & 2);
            offsets[block_built] = x + column * 4 + (top + row * 4) * COLUMNS;
            status_index[block_built] = x / 4 + column + (status_top + top / 4 + row) * STATUS_ROW;
        }
}
void Decoder::build_tables(void) {
    for (int y = 0; y < 192; y += 16) build_squares(0, COLUMNS, y, 16, 16, 0);
    build_squares(0, COLUMNS, 192, 16, 8, 0);
    for (int plane = 0; plane < 2; plane++) {
        int left = plane * COLUMNS / 2, right = left + COLUMNS / 2;
        for (int y = 0; y < 96; y += 8) build_squares(left, right, y, 16, 8, ROWS / 4);
        build_squares(left, right, 96, 8, 2, ROWS / 4);
    }
    for (int change = 0; change < 128; change++)
        for (int pixel = 0; pixel < 256; pixel++)
            scaled[change][pixel] = clip((change - 64) * 4 + ((3 * pixel + 2) >> 2));
}

/** Fills a square with every second pixel of one twice as large.  `turn`: bit 0 mirrored, bit 1 upside down, bit 2 rows and columns
 *  exchanged (then bit 0 mirrors the columns' order and bit 1 the rows'). */
void Decoder::shrink(int to, int from, int size, int turn, const Byte *brightness) {
    for (int row = 0; row < size; row++)
        for (int column = 0; column < size; column++) {
            int x = turn & 4 ? row : column, y = turn & 4 ? column : row;
            if (turn & 1) x = size - 1 - x;
            if (turn & 2) y = size - 1 - y;
            at(to + row * COLUMNS + column) = brightness[at(from + y * 2 * COLUMNS + x * 2)];
        }
}
const Byte *Decoder::shrink_small(const Byte *d, int to, int from_plane) {
    unsigned code = d[0] | d[1] << 8 | (unsigned)d[2] << 16;
    shrink(to, from_plane + source_offset(code >> 10), 4, code & 3, scaled[code >> 3 & 0x7f]);
    return d + 3;
}

void Decoder::unchanged(int block, int to_plane, int from_plane) {
    Byte &state = status[status_index[block]];
    if (state & STATUS_COPIED) {            /* both pictures have it already */
        state = STATUS_SAME;
    } else {
        state = (Byte)copied_status;
        copy_block(to_plane + offsets[block], from_plane + offsets[block]);
    }
}

void Decoder::decode(const Byte *d, int to_plane, int color_to, int from_plane, int color_from) {
    int block = 0, limit = LUMA_BLOCKS;
    for (;;) {
        if (block >= limit) {
            if (limit == ALL_BLOCKS) break;
            limit = ALL_BLOCKS;
            to_plane = color_to;
            from_plane = color_from;
        }
        int op = d[0] & 7, to = to_plane + offsets[block];
        if (op <= OP_SHRUNK_LAST) {
            d = shrink_small(d, to, from_plane);
            status[status_index[block++]] = STATUS_CHANGED;
        } else if (op == OP_UNCHANGED) {
            for (int count = (*d++ >> 3) + 1; count > 0 && block < ALL_BLOCKS; count--) unchanged(block++, to_plane, from_plane);
        } else if (op == OP_MOVED) {
            int vector = d[0] >> 4, count = 1;
            if (d[0] & 8) { count = d[1] + 2; d++; }
            d++;
            int move = (short)(motion[vector * 2] | motion[vector * 2 + 1] << 8);
            for (; count > 0 && block < ALL_BLOCKS; count--, block++) {
                copy_block(to_plane + offsets[block], from_plane + offsets[block] + move);
                status[status_index[block]] = STATUS_CHANGED;
            }
        } else if (op == OP_RAW) {
            d++;
            for (int i = 0; i < 16; i++) at(to + i / 4 * COLUMNS + i % 4) = *d++;
            status[status_index[block++]] = STATUS_CHANGED;
        } else {
            int extended = d[0] >> 3 & 15;
            if (extended <= EXTENDED_SHRUNK_LAST) {
                /* an 8 x 8 block; one of its quarters may be given again */
                int change = d[1], place = d[2] | d[3] << 8;
                bool again = (change & 0x80) != 0;
                d += 4;
                /* turns 4 to 7 number the exchanged axes the other way round */
                static const int turns[8] = {0, 1, 2, 3, 4, 5, 6, 7};
                shrink(to, from_plane + source_offset(place & 0x3fff), 8, turns[extended], scaled[change & 0x7f]);
                int state = status_index[block];
                status[state] = status[state + 1] = status[state + STATUS_ROW] = status[state + STATUS_ROW + 1] = STATUS_CHANGED;
                if (again) {
                    int part = block + (place >> 14);
                    int part_to = to_plane + offsets[part], part_op = d[0] & 7;
                    if (part_op <= OP_SHRUNK_LAST) {
                        d = shrink_small(d, part_to, from_plane);
                    } else if (part_op == OP_UNCHANGED) {
                        d++;
                        status[status_index[part]] |= copied_status;
                        copy_block(part_to, from_plane + offsets[part]);
                    } else if (part_op == OP_MOVED) {
                        int vector = d[0] >> 3;     /* a byte offset in the table here */
                        int move = (short)(motion[vector] | motion[vector + 1] << 8);
                        d++;
                        copy_block(part_to, from_plane + offsets[part] + move);
                    } else if (part_op == OP_RAW) {
                        d++;
                        for (int i = 0; i < 16; i++) at(part_to + i / 4 * COLUMNS + i % 4) = *d++;
                    }
                }
                block += 4;
            } else if (extended == EXTENDED_UNCHANGED) {
                int count = d[1] + 0x21;
                if (d[0] & 0x80) { count = (d[1] | d[2] << 8) + 0x121; d++; }
                d += 2;
                for (; count > 0 && block < ALL_BLOCKS; count--) unchanged(block++, to_plane, from_plane);
            } else if (extended == EXTENDED_PIXELS) {
                int place = to_plane + (d[1] | d[2] << 8);
                at(place) = d[3];
                at(place + 1) = d[4];
                at(place + COLUMNS) = d[5];
                at(place + COLUMNS + 1) = d[6];
                d += 7;
            } else {
                break;                              /* not a movie */
            }
        }
    }
    /* a colour block that is the same in both planes covers four luma blocks */
    const int color_status = ROWS / 4 * STATUS_ROW;
    for (int y = 0; y < ROWS / 8; y++)
        for (int x = 0; x < STATUS_ROW / 2; x++) {
            int same = (status[color_status + y * STATUS_ROW + x] & status[color_status + y * STATUS_ROW + x + STATUS_ROW / 2]) << 2;
            Byte *luma = &status[y * 2 * STATUS_ROW + x * 2];
            luma[0] |= same; luma[1] |= same; luma[STATUS_ROW] |= same; luma[STATUS_ROW + 1] |= same;
        }
}

void Decoder::compose(int luma, int color) {
    enum { UNCHANGED = 0x0f };
    for (int y = 0; y < ROWS; y++)
        for (int x = 0; x < COLUMNS; x++) {
            if (status[y / 4 * STATUS_ROW + x / 4] == UNCHANGED) continue;
            int half = color + y / 2 * COLUMNS + x / 2;
            Byte *pixel = picture + (y * COLUMNS + x) * 3;
            pixel[0] = at(half + COLUMNS / 2);
            pixel[1] = at(luma + y * COLUMNS + x);
            pixel[2] = at(half);
        }
}

/** A video chunk: its size, 0, the flags, the number of motion vectors, the vectors, the blocks. */
void Decoder::frame(const Byte *chunk) {
    int flags = chunk[4] | chunk[5] << 8, vectors = chunk[6] | chunk[7] << 8;
    if (vectors > MOTION_VECTORS) vectors = MOTION_VECTORS;
    if (flags & FRAME_SKIP) return;
    memcpy(motion, chunk + 8, vectors * 2);
    int shown = front, shown_color = color_front;
    for (int pass = flags & FRAME_KEY ? KEY_FRAME_PASSES : 1; pass > 0; pass--) {
        shown = front;
        shown_color = color_front;
        decode(chunk + 8 + vectors * 2, front, color_front, back, color_back);
        if (flags & (FRAME_KEY | FRAME_SWAP)) {
            int swap = front; front = back; back = swap;
            swap = color_front; color_front = color_back; color_back = swap;
        }
    }
    compose(shown, shown_color);
    copied_status = flags & FRAME_SWAP ? STATUS_SAME : STATUS_COPIED;
}

extern "C" {

short FvdInit(FvfSettings *settings) {
    if (settings->src_width != COLUMNS || settings->src_height != ROWS) return INVALID_SIZE;
    if (!decoder) decoder = (Decoder *)malloc(sizeof(Decoder));
    if (!decoder) return INVALID_SIZE;
    decoder->start();
    return 0;
}
long FvdClose(void) {
    if (decoder) video_show_film(0);
    free(decoder);
    decoder = 0;
    return 0;
}
short FvdProcessVideoFrame(FvfChunk *chunk, long *) {
    if (!decoder) return 0;
    decoder->frame(chunk->data);
    if (!chunk->pending) video_show_film(decoder->picture);
    return 0;
}

short fvf_lock_memory(void) { return 0; }
short fvf_unlock_memory(void) { return 0; }
/** The card's bank switch, which is not needed: any value but 0 will do. */
int svga_select_bank_switch(int) { return 1; }

/** 0x1746c: puts a frame's 8-bit sound in the ring, as 16-bit samples. */
void fvf_queue_pcm(uint samples, char *pcm) {
    enum { RING_SAMPLES = 0xb000 };
    audio_lock();
    if (g_fvf_ring) {
        samples &= 0xffff;
        if (samples > g_fvf_ring_free) samples = g_fvf_ring_free;
        g_fvf_ring_free -= samples;
        for (; samples > 0; samples--) {
            if (g_fvf_ring_write >= RING_SAMPLES) g_fvf_ring_write = 0;
            Byte value = (Byte)*pcm++;
            if (g_fvf_16bit) ((short *)g_fvf_ring)[g_fvf_ring_write++] = (short)((value - 0x80) << 8);
            else g_fvf_ring[g_fvf_ring_write++] = value;
        }
    }
    audio_unlock();
}

}  // extern "C"
