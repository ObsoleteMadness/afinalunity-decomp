/** @file fvfaudio_opt.cpp
 *  @brief DOS movie player: reads an FVF file ahead in chunks, hands frames to the codec and feeds the sound driver from a PCM ring.
 *  @note [asm] DOS STTNG.OVL 0x168c4..0x1804c (..\lib\fvfaudio.cpp). The PCM copy loop fvf_queue_pcm (0x1746c) is in fvfcodec.asm.
 *  @compile optimised
 *  @cflags -5s -onatx -s
 *
 *  Flow: fvf_set_video_mode -> fvf_open -> fvf_start -> fvf_pump_frame until it returns 1 -> fvf_stop.
 *  The sound driver sets the pace: fvf_sync_frames compares the bytes it has played with the frames shown.
 */

#include "minmax.h"
#include "platform.h"
#include "clock.h"
#include "types.h"
#include <stddef.h>
#include "dos_audio.h"
#include "fvd_codec.h"
#include "fvf_video.h"
#include "fvfaudio.h"
#include "fvflock.h"
#include "lowlevel.h"
#include "resmgr.h"
#include "util.h"
enum BitsPerPixel { BPP_PALETTE = 8, BPP_RGB555 = 15, BPP_RGB565 = 16, BPP_RGB888 = 24 };
enum ScreenLines { LINES_320x200 = 200, LINES_640x400 = 400, LINES_640x480 = 480, LINES_800x600 = 600 };
/** g_fvf_settings.format: what the codec writes. */
enum FvfFormat { FVF_PALETTE = 0, FVF_RGB555 = 1, FVF_RGB565 = 3, FVF_RGB888 = 5, FVF_RGB888_ASKED = 6 };

/** State of one read-ahead chunk. */
enum ChunkState { ChunkEnd = 0x7ff1, ChunkFree = 0x7fff, ChunkReady = 0x8000, ChunkReading = 0x8001 };
/** State of the movie's sound track. */
enum AudioState { AudioWanted = 0, AudioReady = 1, AudioWaitingForSpace = 0x21, AudioOff = 99 };
enum {
    ChunkBufferBytes = 64000,       /* one read-ahead buffer */
    MaxChunkBytes = 0xf800,         /* a longer chunk marks the end of the file */
    ReadBlockBytes = 0x1800,        /* bytes read per fvf_read_ahead call */
    AudioRingSamples = 0xb000,      /* capacity of the PCM ring */
    AudioBlockSamples = 0x800,      /* samples given to the driver at a time */
    MovieStateBytes = 0x298
};


#pragma pack(1)
/** Header of one chunk in the file; its frames follow. */
struct ChunkHeader {
    word  header_bytes;             /**< 0x10 [data] */
    word  frames;                   /**< +0x02 frames not yet taken */
    dword previous_bytes;           /**< +0x04 size of the chunk before it, not read [data] */
    dword bytes;                    /**< +0x08 size of this chunk */
    dword next_bytes;               /**< +0x0c size of the chunk after it, 0 at the end */
};

/** Header of one frame; the offsets count from the header, 0 = absent. */
struct FrameHeader {
    word  header_bytes;             /**< 0x18 [data] */
    dword bytes;                    /**< +0x02 distance to the next frame */
    dword video;                    /**< +0x06 */
    dword palette;                  /**< +0x0a */
    dword audio;                    /**< +0x0e sample count, then the PCM */
};

/** One entry of the circular read-ahead list. */
struct MovieChunk {
    MovieChunk  *prev, *next;
    ChunkHeader *buffer;            /**< +0x08 locked, ChunkBufferBytes long */
    FrameHeader *frame;             /**< +0x0c next frame to take */
    word         state;             /**< +0x10 ChunkState */
    dword        untouched_after_state;   /**< +0x12 */
};

/** FVF file header. */
struct FvfFileHeader {
    dword magic;                    /**< +0x00 'FVF ' */
    word  version;                  /**< +0x04 0x100 in every movie, not read [inf] */
    word  header_bytes;             /**< +0x06 0x60 [data] */
    dword buffer_bytes;             /**< +0x08 0xf800, not read [inf] */
    dword largest_chunk;            /**< +0x0c 0xf008, not read [inf] */
    dword second_chunk;             /**< +0x10 file offset */
    dword first_chunk;              /**< +0x14 file offset */
    dword video_header;             /**< +0x18 file offset */
    dword audio_header;             /**< +0x1c file offset */
    byte  unread_rest[0x40];        /**< +0x20 mostly what the memory of the movie compiler held [data] */
};

/** FVF video header. */
struct FvfVideoHeader {
    word  header_bytes;             /**< 0x28 [data] */
    byte  colour;                   /**< +0x02 the movie has colour planes */
    byte  colour_high;              /**< the file has a word here */
    byte  codec;                    /**< +0x04 0x10, bits per pixel in the file [data] */
    byte  codec_high;               /**< the file has a word here */
    short width, height;            /**< +0x06 */
    dword frame_microseconds;       /**< +0x0a 66666: 15 frames a second [data] */
    dword always_zero;              /**< +0x0e [data] */
    dword total_frames;             /**< +0x12 */
    dword always_zero2;             /**< +0x16 [data] */
    word  frame_header_bytes;       /**< +0x1a 0x18, not read [inf] */
    byte  palette_first;            /**< +0x1c first DAC index left to the movie */
    byte  palette_count;            /**< +0x1d fixed colours */
    dword palette_offset;           /**< +0x1e file offset */
    byte  unread_rest[10];          /**< +0x22 */
};

/** FVF audio header. */
struct FvfAudioHeader {
    short always_zero;
    short format;                   /**< +0x02 1: PCM; 0: a silent movie */
    short channels;                 /**< +0x04 1; this and the next two are not read [data] */
    short bits;                     /**< +0x06 8 */
    short rate;                     /**< +0x08 22050 */
    byte  unread_rest[6];
};

/** An open movie (0x298 bytes, g_fvf_state). */
struct FvfMovie {
    MovieChunk     chunks[20];
    int            chunk_count;     /**< +0x1b8 */
    int            file;            /**< +0x1bc resource handle */
    dword          untouched_after_file;   /**< +0x1c0 */
    MovieChunk    *reader;          /**< +0x1c4 chunk the player takes frames from */
    MovieChunk    *writer;          /**< +0x1c8 last chunk filled from disk */
    FvfFileHeader  header;          /**< +0x1cc */
    FvfVideoHeader video;           /**< +0x22c */
    FvfAudioHeader audio;           /**< +0x258 */
    byte           palette[0x30];   /**< +0x268 */

    FvfMovie(int min_chunks, int max_chunks);
    ~FvfMovie();
    void *operator new(size_t size, const char *file, int line) { return util_alloc_zeroed(size, file, line); }
    void operator delete(void *p) { util_free(p); }
};
#pragma pack()

typedef char CheckChunkHeader[sizeof(ChunkHeader) == 0x10 ? 1 : -1];
typedef char CheckFrameHeader[sizeof(FrameHeader) == 0x12 ? 1 : -1];
typedef char CheckMovieChunk[DOS_SIZE(MovieChunk, 0x16) ? 1 : -1];
typedef char CheckMovie[DOS_SIZE(FvfMovie, MovieStateBytes) ? 1 : -1];
typedef char CheckTotalFrames[offsetof(FvfMovie, video) + offsetof(FvfVideoHeader, total_frames) == 0x23e || sizeof(void *) != 4 ? 1 : -1];

/* ---- variables of this module: initialised data 0x102cbc..0x102d68, the rest 0x18973c..0x1897d8 ---- */
byte   g_fvf_default_palette[] = {
    0, 0, 0, 0, 0, 40, 0, 40, 0, 0, 40, 40,
    24, 40, 63, 40, 0, 40, 40, 40, 0, 31, 31, 31,
    64, 64, 64, 50, 40, 40, 55, 40, 40, 60, 40, 40,
    50, 45, 40, 55, 45, 40, 60, 45, 40, 0, 0, 0};  /**< DOS 0x102cbc: fixed colours used when the caller gives none */
int    g_fvf_frame_count = -1;        /**< DOS 0x102cec: frames shown so far; -1 before the first */
byte   g_fvf_data_lock_start = 0xff;    /**< DOS 0x102cf0: first byte of the initialised data the driver callback needs locked */
_SOS_START_SAMPLE g_fvf_sos_sample = {0, 0, 0, _CENTER_CHANNEL, 0x7fff, 0x800};      /**< DOS 0x102cf4: the movie's sample record */
byte   g_fvf_data_lock_end = 0xff;      /**< DOS 0x102d68 */
byte   g_fvf_bss_lock_start;     /**< DOS 0x18973c: first byte of the other variables to lock */
dword  g_fvf_ring_bytes;         /**< DOS 0x189740: size of the PCM ring */
extern "C" { dword  g_fvf_16bit; }              /**< DOS 0x189744: nonzero: the card takes 16-bit samples */
int    g_fvf_use_vbe;           /**< DOS 0x189748: nonzero: the frame goes through the VBE blitter */
dword  g_fvf_bytes_per_frame;    /**< DOS 0x18974c: PCM bytes per video frame (22050 Hz, 15 fps) */
long   g_fvf_codec_result;       /**< DOS 0x189750: display page returned by the codec */
word   g_fvf_audio_state;        /**< DOS 0x189754: AudioState */
FvfChunk g_fvf_frame;            /**< DOS 0x189758: the frame handed to the codec */
FvfSettings g_fvf_settings;      /**< DOS 0x189768: codec settings */
FvfVideoParams *g_fvf_params_ptr; /**< DOS 0x189784: the caller's setup record */
dword *g_fvf_pcm;                /**< DOS 0x189788: sample count and PCM of the current frame, or 0 */
int    g_fvf_frame_delay;        /**< DOS 0x18978c: milliseconds per frame */
dword  g_fvf_start_clock;        /**< DOS 0x189790: game clock when playback started */
word   g_fvf_high_water;         /**< DOS 0x189794: buffered samples wanted above the frame size */
word   g_fvf_low_water;          /**< DOS 0x189796: buffered samples wanted below it */
word   g_fvf_audio_pending;      /**< DOS 0x189798: start the sound after the next decoded frame */
volatile word   g_fvf_cleared_only;          /**< DOS 0x18979a: only ever cleared */
byte   g_fvf_is_open;            /**< DOS 0x18979c */
word   g_fvf_stopped;            /**< DOS 0x18979e: playback stopped or not yet started */
word   g_fvf_use_palette;        /**< DOS 0x1897a0: 8-bit mode: frames may change the palette */
FvfMovie *g_fvf_state;           /**< DOS 0x1897a4: the open movie */
extern "C" { byte  *g_fvf_ring; }               /**< DOS 0x1897a8: PCM ring, 0 when the movie is silent */
dword  g_fvf_ring_read;          /**< DOS 0x1897ac: ring position of the driver, in samples */
extern "C" { dword  g_fvf_ring_write; }         /**< DOS 0x1897b0: ring position of fvf_queue_pcm, in samples */
extern "C" { dword  g_fvf_ring_free; }          /**< DOS 0x1897b4: free samples in the ring */
_SOS_START_SAMPLE *g_fvf_sample;         /**< DOS 0x1897b8: record given to the driver */
int    g_fvf_driver;             /**< DOS 0x1897bc: sound driver handle */
int    g_fvf_sample_handle;      /**< DOS 0x1897c0: the playing sample */
int    g_fvf_blocks_played;      /**< DOS 0x1897c4: blocks started or finished; 0: not playing */
dword  g_fvf_next_bytes;         /**< DOS 0x1897c8: size of the chunk being read */
dword  g_fvf_read_offset;        /**< DOS 0x1897cc: bytes of it already in memory */
dword  g_fvf_read_bytes;         /**< DOS 0x1897d0: size of the current disk read */
int    g_fvf_reading;            /**< DOS 0x1897d4: a chunk is partly read */
byte   g_fvf_bss_lock_end;       /**< DOS 0x1897d8 */

extern "C" int  g_game_clock;
/** Master sound volume, 0..0x7fff (INI VolSound). [asm] (DOS 0x102ac4) */
extern int g_sound_volume;  /**< DOS 0x102ac4 */
/** Nonzero when a digital sound driver is loaded (set by sounds_init). [asm] (DOS 0x189554) */
extern int g_sound_driver_id;  /**< DOS 0x189554 */
extern _SOS_CAPABILITIES g_sound_caps;    /**< DOS 0x18eea4: what the sound card can do */
/** Sound driver handle for movies. [asm] (DOS 0x20ef34) */
extern int g_movie_sound_driver;  /**< DOS 0x20ef34 */

/* ---- globals ---- */
#pragma aux fvf_queue_pcm "fvf_queue_pcm" parm caller [] modify exact [eax ecx edx];

int   fvf_open_file(FvfMovie *movie, char *name);
void  fvf_close_file(FvfMovie *movie);
void  fvf_read_ahead(FvfMovie *movie);
void  fvf_audio_retry(void);
short fvf_audio_create_ring(void);
void  fvf_audio_set_sample(int driver, _SOS_START_SAMPLE *sample);
void  fvf_audio_open(void);
void  fvf_audio_start(void);
void  fvf_audio_stop(void);
void  fvf_audio_free_ring(void);
void  fvf_close(void);
FrameHeader *fvf_next_frame(MovieChunk **cursor);
void  fvf_take_frame(void);
void  __far __pascal fvf_audio_callback(void);
void  fvf_show_frame(word skip);
void  fvf_sync_frames(void);

/** @brief Allocate and link up to max_chunks read-ahead buffers; frees them all when fewer than min_chunks fit in memory.
 *  @note [asm] DOS VA 0x168c4, 386 bytes. */
FvfMovie::FvfMovie(int min_chunks, int max_chunks)
{
    chunk_count = 0;
    while (chunk_count < max_chunks) {
        if ((chunks[chunk_count].buffer = (ChunkHeader *)mem_alloc(ChunkBufferBytes, "bcs", "..\\lib\\fvfaudio.cpp", 0xb6)) == 0)
            break;
        lock_data_region(chunks[chunk_count].buffer, ChunkBufferBytes);
        chunks[chunk_count].next = &chunks[chunk_count + 1];
        chunks[chunk_count].prev = &chunks[chunk_count - 1];
        chunks[chunk_count].frame = (FrameHeader *)(chunks[chunk_count].buffer + 1);
        chunks[chunk_count].state = ChunkFree;
        chunk_count++;
    }
    if (chunk_count < min_chunks) {
        while (chunk_count) {
            chunk_count--;
            unlock_data_region(chunks[chunk_count].buffer, ChunkBufferBytes);
            mem_free(chunks[chunk_count].buffer, "..\\lib\\fvfaudio.cpp", 200);
            chunks[chunk_count].buffer = 0;
        }
    } else {
        chunks[0].prev = &chunks[chunk_count - 1];
        chunks[chunk_count - 1].next = &chunks[0];
        reader = &chunks[0];
        writer = &chunks[0];
    }
}

/** @brief Free the read-ahead buffers.
 *  @note [asm] DOS VA 0x16a48, 94 bytes. */
FvfMovie::~FvfMovie()
{
    while (chunk_count) {
        chunk_count--;
        unlock_data_region(chunks[chunk_count].buffer, ChunkBufferBytes);
        mem_free(chunks[chunk_count].buffer, "..\\lib\\fvfaudio.cpp", 0xd9);
    }
}

#if defined(TREK_BIG_ENDIAN)
/** @brief Gives the headers of a whole chunk and its frames, and the sample counts, the computer's byte order. */
static void chunk_to_native(ChunkHeader *chunk)
{
    byte *frame = (byte *)(chunk + 1);

    layout_swap(chunk, sizeof(ChunkHeader), "h2 i3");
    for (int i = 0; i < chunk->frames; i++) {
        FrameHeader *header = (FrameHeader *)frame;

        layout_swap(header, sizeof(FrameHeader), "h i4");
        if (header->audio)
            layout_swap(frame + header->audio, sizeof(dword), "i");
        frame += header->bytes;
    }
}
#else
#define chunk_to_native(chunk)
#endif

/** @brief Open an FVF file, read its headers and the first two chunks' data. Returns 0, or -1 on a short read.
 *  @note [asm] DOS VA 0x16aa8, 559 bytes. */
int fvf_open_file(FvfMovie *movie, char *name)
{
    int size;
    uint bytes;
    ChunkHeader *buffer;

    movie->file = resmgr_stream_open(name, &size);
    if (resmgr_stream_read(movie->file, &movie->header, sizeof(FvfFileHeader)) != sizeof(FvfFileHeader))
        return -1;
    FILE_NUMBERS(&movie->header, sizeof(FvfFileHeader), "i h2 i6 b*");
    resmgr_stream_seek(movie->file, movie->header.video_header, 0);
    if (resmgr_stream_read(movie->file, &movie->video, sizeof(FvfVideoHeader)) != sizeof(FvfVideoHeader))
        return -1;
    FILE_NUMBERS(&movie->video, sizeof(FvfVideoHeader), "h b4 h2 i4 h b2 i b*");
    resmgr_stream_seek(movie->file, movie->header.audio_header, 0);
    if (resmgr_stream_read(movie->file, &movie->audio, sizeof(FvfAudioHeader)) != sizeof(FvfAudioHeader))
        return -1;
    FILE_NUMBERS(&movie->audio, sizeof(FvfAudioHeader), "h5 b*");
    resmgr_stream_seek(movie->file, movie->video.palette_offset, 0);
    bytes = movie->video.palette_count * 3;
    if (resmgr_stream_read(movie->file, movie->palette, bytes) != bytes)
        return -1;
    buffer = movie->chunks[0].buffer;
    resmgr_stream_seek(movie->file, movie->header.first_chunk, 0);
    if (resmgr_stream_read(movie->file, buffer, sizeof(ChunkHeader)) != sizeof(ChunkHeader))
        return -1;
    resmgr_stream_seek(movie->file, movie->header.first_chunk, 0);
    bytes = FILE_32(buffer->bytes);
    if (resmgr_stream_read(movie->file, buffer, bytes) != bytes)
        return -1;
    buffer = movie->chunks[0].buffer;
    resmgr_stream_seek(movie->file, movie->header.second_chunk, 0);
    if (resmgr_stream_read(movie->file, buffer, sizeof(ChunkHeader)) != sizeof(ChunkHeader))
        return -1;
    resmgr_stream_seek(movie->file, movie->header.second_chunk, 0);
    bytes = FILE_32(buffer->bytes);
    if (resmgr_stream_read(movie->file, buffer, bytes) != bytes)
        return -1;
    buffer = movie->chunks[0].buffer;
    chunk_to_native(buffer);
    movie->chunks[0].state = ChunkReading;
    movie->chunks[0].frame = (FrameHeader *)(buffer + 1);
    return 0;
}

/** @brief Close the movie's file.
 *  @note [asm] DOS VA 0x16cd8, 20 bytes. */
void fvf_close_file(FvfMovie *movie)
{
    resmgr_stream_close(movie->file);
}

/** @brief Read at most one block of the next chunk, so the disk never holds up a frame for long.
 *  @note [asm] DOS VA 0x16cec, 363 bytes. */
void fvf_read_ahead(FvfMovie *movie)
{
    MovieChunk *chunk = movie->writer->next;

    if (chunk->state != ChunkFree)
        return;
    if (!g_fvf_reading) {
        g_fvf_next_bytes = movie->writer->buffer->next_bytes;
        if (g_fvf_next_bytes == 0 || g_fvf_next_bytes > MaxChunkBytes) {
            movie->writer->next->state = ChunkEnd;
            return;
        }
        g_fvf_read_bytes = MIN(ReadBlockBytes, g_fvf_next_bytes);
        if (resmgr_stream_read(movie->file, chunk->buffer, g_fvf_read_bytes) != g_fvf_read_bytes) {
            chunk->state = ChunkEnd;
            g_fvf_reading = 0;
            return;
        }
        g_fvf_read_offset = g_fvf_read_bytes;
        g_fvf_reading = 1;
        return;
    }
    g_fvf_read_bytes = g_fvf_next_bytes - g_fvf_read_offset;
    if (g_fvf_read_bytes > 0) {
        if (g_fvf_read_bytes > ReadBlockBytes)
            g_fvf_read_bytes = ReadBlockBytes;
        if (resmgr_stream_read(movie->file, (byte *)chunk->buffer + g_fvf_read_offset, g_fvf_read_bytes) != g_fvf_read_bytes) {
            chunk->state = ChunkEnd;
            g_fvf_reading = 0;
            return;
        }
        g_fvf_read_offset += g_fvf_read_bytes;
    } else {
        g_fvf_reading = 0;
    }
    if (g_fvf_next_bytes == g_fvf_read_offset) {
        chunk_to_native(chunk->buffer);
        chunk->state = ChunkReady;
        chunk->frame = (FrameHeader *)(chunk->buffer + 1);
        movie->writer = chunk;
        g_fvf_reading = 0;
    }
}

/** FvfHeader::magic, "FVF ". */
#define FVF_MAGIC 0x20465646
/** fvf_open: the file has another magic number. */
#define FVF_NOT_A_MOVIE (-7)

/** @brief Fill the codec's screen settings from the caller's record. Returns 1 when the SVGA chipset has no bank switch.
 *  @note [asm] DOS VA 0x16e58, 279 bytes. */
int fvf_set_video_mode(FvfVideoParams *params)
{
    void (*bank)(void) = 0;

    if (params->blit_callback == 0 && params->mode != 2) {
        bank = (void (*)(void))svga_select_bank_switch(params->bank_switch_mode);
        if (bank == 0)
            return 1;
    }
    switch (params->bpp) {
    case BPP_PALETTE:
        g_fvf_settings.format = FVF_PALETTE;
        g_fvf_use_palette = 1;
        break;
    case BPP_RGB555:
        g_fvf_settings.format = FVF_RGB555;
        g_fvf_use_palette = 0;
        break;
    case BPP_RGB565:
        g_fvf_settings.format = FVF_RGB565;
        g_fvf_use_palette = 0;
        break;
    case BPP_RGB888:
        g_fvf_settings.format = FVF_RGB888_ASKED;
        g_fvf_use_palette = 0;
        break;
    }
    g_fvf_settings.screen_width = params->width;
    g_fvf_settings.screen_height = params->height;
    g_fvf_settings.bank = 0;
    g_fvf_settings.bank = (void (*)(void))params->blit_callback;
    if (g_fvf_settings.bank == 0)
        g_fvf_settings.bank = bank;
    params->blit_callback = (void *)g_fvf_settings.bank;
    g_fvf_settings.stride = params->stride;
    if (g_fvf_settings.format == FVF_RGB888_ASKED)
        g_fvf_settings.format = FVF_RGB888;
    return 0;
}

/** @brief Queue the current frame's PCM that did not fit in the ring before.
 *  @note [asm] DOS VA 0x16f70, 66 bytes. */
void fvf_audio_retry(void)
{
#if defined(FIX_1995_BUGS)
    if (!g_fvf_pcm)                 /* a frame without sound came while the one before it waited: the original reads address 0 */
        return;
#endif
    if (g_fvf_audio_state == AudioWaitingForSpace) {
        if (*g_fvf_pcm != 0 && *g_fvf_pcm <= g_fvf_ring_free) {
            fvf_queue_pcm((word)*g_fvf_pcm, (char *)(g_fvf_pcm + 1));
            g_fvf_audio_state = AudioReady;
        }
    }
}

/** @brief Allocate and lock the PCM ring and point the driver's sample record at it. Returns 1 on failure.
 *  @note [asm] DOS VA 0x16fb4, 200 bytes. */
short fvf_audio_create_ring(void)
{
    if (!g_fvf_sample)
        return 1;
    g_fvf_sample->lpSamplePtr = 0;
    g_fvf_ring_bytes = AudioRingSamples;
    if (g_fvf_16bit)
        g_fvf_ring_bytes = AudioRingSamples * 2;
    g_fvf_ring = (byte *)mem_alloc(g_fvf_ring_bytes, "audio_hook", "..\\lib\\fvfaudio.cpp", 0x1c6);
    if (!g_fvf_ring)
        return 1;
    lock_data_region(g_fvf_ring, g_fvf_ring_bytes);
    g_fvf_blocks_played = 0;
    g_fvf_sample->dwSampleSize = AudioBlockSamples;
    g_fvf_sample->lpSamplePtr = g_fvf_ring;
    g_fvf_sample->lpCallback = (void (__far __cdecl *)(WORD, WORD, WORD))fvf_audio_callback;
    g_fvf_ring_write = 0;
    g_fvf_ring_read = 0;
    g_fvf_ring_free = AudioRingSamples;
    return 0;
}

/** @brief Set the sound driver handle and sample record the movie plays through.
 *  @note [asm] DOS VA 0x1707c, 19 bytes. */
void fvf_audio_set_sample(int driver, _SOS_START_SAMPLE *sample)
{
    g_fvf_driver = driver;
    g_fvf_sample = sample;
}

/** @brief Set up the sound track for the card's sample size (the PCM is 22050 Hz mono).
 *  @note [asm] DOS VA 0x17090, 126 bytes. */
void fvf_audio_open(void)
{
    g_fvf_sos_sample.wChannel = _CENTER_CHANNEL;
    g_fvf_sos_sample.wSampleFlags = 0;
    g_fvf_16bit = 0;
    g_fvf_bytes_per_frame = 22050 / 15;
    if (g_sound_caps.wBitsPerSample > 8) {
        g_fvf_16bit = 1;
        g_fvf_bytes_per_frame = 22050 / 15 * 2;
    }
    fvf_audio_set_sample(g_movie_sound_driver, &g_fvf_sos_sample);
    g_fvf_audio_state = fvf_audio_create_ring() == 1 ? AudioOff : (int)AudioReady;
}

/** @brief Start playing the ring at the master sound volume.
 *  @note [asm] DOS VA 0x17110, 73 bytes. */
void fvf_audio_start(void)
{
    if (g_fvf_ring) {
        g_fvf_sample->wVolume = g_sound_volume;
        g_fvf_sample->wSampleFlags |= _VOLUME;
        VOICE_START_BEGIN
        g_fvf_sample_handle = sosDIGIStartSample(g_fvf_driver, (_SOS_START_SAMPLE __far *)g_fvf_sample);
        VOICE_START_END
        g_fvf_blocks_played++;
    }
}

/** @brief Stop the movie's sample.
 *  @note [asm] DOS VA 0x1715c, 34 bytes. */
void fvf_audio_stop(void)
{
    if (g_fvf_ring)
        sosDIGIStopSample(g_fvf_driver, g_fvf_sample_handle);
}

/** @brief Unlock and free the PCM ring.
 *  @note [asm] DOS VA 0x17180, 97 bytes. */
void fvf_audio_free_ring(void)
{
    if (g_fvf_ring) {
        unlock_data_region(g_fvf_ring, g_fvf_ring_bytes);
        mem_free(g_fvf_ring, "..\\lib\\fvfaudio.cpp", 0x20d);
        g_fvf_ring = 0;
        g_fvf_sample->lpSamplePtr = 0;
        g_fvf_sample->lpCallback = 0;
        g_fvf_blocks_played = 0;
        g_fvf_sample->dwSampleSize = 0;
    }
}

void fvf_lock_start(void);
void fvf_lock_end(void);

/** @brief Stop the sound and release everything fvf_open set up.
 *  @note [asm] DOS VA 0x171e4, 214 bytes. */
void fvf_close(void)
{
    if (g_fvf_is_open) {
        g_fvf_is_open = 0;
        if (g_fvf_blocks_played)
            sosDIGIStopSample(g_fvf_driver, g_fvf_sample_handle);
        unlock_data_region(&g_fvf_data_lock_start, &g_fvf_data_lock_end - &g_fvf_data_lock_start);
        unlock_data_region(&g_fvf_bss_lock_start, &g_fvf_bss_lock_end - &g_fvf_bss_lock_start);
        unlock_code_region((void *)fvf_lock_start, (char *)fvf_lock_end - (char *)fvf_lock_start);
        FvdClose();
        if (g_sound_driver_id)
            fvf_audio_free_ring();
        fvf_close_file(g_fvf_state);
        unlock_data_region(g_fvf_state, MovieStateBytes);
        delete g_fvf_state;
    }
}

/** @brief Begin playback; the sound waits for the first decoded frame while g_fvf_audio_pending is set.
 *  @note [asm] DOS VA 0x172bc, 44 bytes. */
void fvf_start(void)
{
    if (g_fvf_is_open) {
        if (!g_fvf_audio_pending)
            fvf_audio_start();
        g_fvf_stopped = 0;
    } else {
        g_fvf_stopped = 1;
    }
}

/** @brief End playback and close the movie.
 *  @note [asm] DOS VA 0x172e8, 27 bytes. */
void fvf_stop(void)
{
    g_fvf_stopped = 1;
    if (g_fvf_is_open)
        fvf_close();
}

/** @brief One step of the playback loop: show due frames, read ahead, retry blocked PCM. Returns 1 when the movie is over.
 *  @note [asm] DOS VA 0x17304, 117 bytes. */
int fvf_pump_frame(void)
{
    if (g_fvf_is_open) {
        fvf_sync_frames();
        fvf_read_ahead(g_fvf_state);
        fvf_sync_frames();
        if (g_sound_driver_id && g_fvf_audio_state == AudioWaitingForSpace)
            fvf_audio_retry();
        if (g_fvf_state->video.total_frames - g_fvf_frame_count > 1 && g_fvf_state->reader->state != ChunkEnd)
            return 0;
    }
    return 1;
}

/** @brief Take the next frame from the read-ahead list, giving finished chunks back. Returns 0 when none is in memory.
 *  @note [asm] DOS VA 0x1737c, 236 bytes. */
FrameHeader *fvf_next_frame(MovieChunk **cursor)
{
    MovieChunk *chunk = *cursor;
    FrameHeader *frame;

    if (chunk->state == ChunkReady) {
        frame = chunk->frame;
        chunk->frame = (FrameHeader *)((char *)frame + frame->bytes);
        chunk->buffer->frames--;
        chunk->state = ChunkReading;
        return frame;
    }
    if (chunk->state == ChunkReading) {
        if (chunk->buffer->frames) {
            frame = chunk->frame;
            if (chunk->buffer->frames == 1)
                chunk->frame = (FrameHeader *)(chunk->buffer + 1);
            else
                chunk->frame = (FrameHeader *)((char *)frame + frame->bytes);
            chunk->buffer->frames--;
            return frame;
        }
        if (!chunk->buffer->frames && chunk->next->state == ChunkReady) {
            chunk->state = ChunkFree;
            chunk = chunk->next;
            *cursor = chunk;
            frame = chunk->frame;
            chunk->frame = (FrameHeader *)((char *)frame + frame->bytes);
            chunk->buffer->frames--;
            chunk->state = ChunkReading;
            return frame;
        }
        if (!chunk->buffer->frames && chunk->next->state == ChunkEnd) {
            chunk->state = ChunkFree;
            *cursor = chunk->next;
        }
    }
    return 0;
}

/** @brief Marks the start of the code that must stay in memory for the driver callback.
 *  @note [asm] DOS VA 0x17468, 1 byte. */
void fvf_lock_start(void)
{
}

/** @brief Take the next frame: set up the codec's record and queue the frame's PCM.
 *  @note [asm] DOS VA 0x17698, 291 bytes. */
void fvf_take_frame(void)
{
    FrameHeader *frame = fvf_next_frame(&g_fvf_state->reader);

    if (frame) {
        g_fvf_frame_count++;
        g_fvf_frame.data = (byte *)frame + frame->video;
        g_fvf_frame.palette = 0;
        if (frame->palette && g_fvf_use_palette)
            g_fvf_frame.palette = (byte *)frame + frame->palette;
        g_fvf_pcm = 0;
        if (frame->audio)
            g_fvf_pcm = (dword *)((byte *)frame + frame->audio);
        if (g_fvf_audio_state == AudioReady && g_fvf_pcm) {
            if (g_fvf_high_water < *g_fvf_pcm) {
                g_fvf_high_water = *g_fvf_pcm + 0x800;
                g_fvf_low_water = *g_fvf_pcm - 0x800;
                if (g_fvf_high_water > 0xa800) {
                    *g_fvf_pcm = 0x9800;
                    g_fvf_high_water = 0xa800;
                    g_fvf_low_water = 0x9800;
                }
            }
            if (g_fvf_ring_free < *g_fvf_pcm) {
                if (g_fvf_blocks_played)
                    g_fvf_audio_state = AudioWaitingForSpace;
            } else {
                fvf_queue_pcm((word)*g_fvf_pcm, (char *)(g_fvf_pcm + 1));
            }
        }
    }
}

/** @brief Sound driver callback: the last block has played, submit the next one (or the same one again when the ring is empty).
 *  @note [asm] DOS VA 0x177bc, 249 bytes; called from the driver's interrupt. */
void __far __pascal fvf_audio_callback(void)
{
    int bytes;
    int played = g_fvf_sample->dwSampleSize;
    int queued, count, offset;

    g_fvf_blocks_played++;
    if (g_fvf_16bit)
        played >>= 1;
    g_fvf_ring_free += played;
    queued = AudioRingSamples - g_fvf_ring_free;
    if (queued <= 0) {
        g_fvf_ring_free -= played;
        if (played > 1)
            sosDIGIContinueSample(g_fvf_driver, g_fvf_sample_handle, (_SOS_START_SAMPLE __far *)g_fvf_sample);
    } else {
        g_fvf_ring_read += played;
        if (g_fvf_ring_read >= AudioRingSamples)
            g_fvf_ring_read = 0;
        count = AudioRingSamples - g_fvf_ring_read;
        if (count > AudioBlockSamples)
            count = AudioBlockSamples;
        if (queued < count)
            count = queued;
        offset = g_fvf_ring_read;
        if (g_fvf_16bit) {
            offset *= 2;
            bytes = 2 * count;
            count = bytes;
        }
        g_fvf_sample->lpSamplePtr = g_fvf_ring + offset;
        g_fvf_sample->dwSampleSize = count;
        sosDIGIContinueSample(g_fvf_driver, g_fvf_sample_handle, (_SOS_START_SAMPLE __far *)g_fvf_sample);
    }
}

/** @brief Allocate zeroed, DPMI-locked memory; the size is kept in front of the block for fvf_locked_free.
 *  @note [asm] DOS VA 0x178b8, 51 bytes. */
extern "C" void *fvf_locked_alloc(long bytes, int)
{
    int *block = (int *)mem_alloc(bytes + 4, "fvf", "..\\lib\\fvfaudio.cpp", 0x360);

    *block = bytes;
    lock_data_region(block + 1, bytes);
    return block + 1;
}

/** @brief Unlock and free a block of fvf_locked_alloc.
 *  @note [asm] DOS VA 0x178ec, 41 bytes. */
extern "C" void fvf_locked_free(void *data)
{
    int *block = (int *)data - 1;

    unlock_data_region(data, *block);
    mem_free(block, "..\\lib\\fvfaudio.cpp", 0x36b);
}

/** @brief Decode the next frame and show it unless skip is set; starts the sound after the first one.
 *  @note [asm] DOS VA 0x17918, 129 bytes. */
void fvf_show_frame(word skip)
{
    if (g_fvf_state->reader->state == ChunkReading) {
        g_fvf_frame.pending = skip;
        g_fvf_frame.data = 0;
        fvf_take_frame();
        if (g_fvf_frame.data) {
            FvdProcessVideoFrame(&g_fvf_frame, &g_fvf_codec_result);
            if (g_fvf_use_vbe && skip == 0)
                movie_double_present();
            if (g_fvf_audio_pending) {
                fvf_audio_start();
                g_fvf_audio_pending = 0;
            }
        }
    }
}

/** @brief Marks the end of the code that must stay in memory for the driver callback.
 *  @note [asm] DOS VA 0x1799c, 1 byte. */
void fvf_lock_end(void)
{
}

/** @brief Open a movie, fill the read-ahead list and set up codec and sound. Returns 0, -1 (read error), -7 (not an FVF) or the codec's error.
 *  @note [asm] DOS VA 0x179a0, 1582 bytes. */
short fvf_open(char *filename, FvfVideoParams *params)
{
    short result = 0;
    int chunks;

    g_fvf_is_open = 0;
    g_fvf_reading = 0;
    g_fvf_frame_delay = 15;
    g_fvf_high_water = 16000;
    g_fvf_low_water = 10000;
    g_fvf_audio_state = AudioOff;
    g_fvf_cleared_only = 0;
    g_fvf_params_ptr = params;
    g_fvf_audio_pending = 1;
    chunks = 4;
    if (params->buffer_chunks > 1 && params->buffer_chunks < 21)
        chunks = (word)params->buffer_chunks;
    g_fvf_state = new("..\\lib\\fvfaudio.cpp", 0x3cb) FvfMovie(2, chunks);
    lock_data_region(g_fvf_state, MovieStateBytes);
    if (fvf_open_file(g_fvf_state, filename) == -1)
        return -1;
    while (g_fvf_state->writer->next->state == ChunkFree)
        fvf_read_ahead(g_fvf_state);
    g_fvf_state->reader->state = ChunkReading;
    if (g_fvf_state->video.frame_microseconds)
        g_fvf_frame_delay = 1000000 / g_fvf_state->video.frame_microseconds + 1;
    if (params->frame_delay_override)
        g_fvf_frame_delay = params->frame_delay_override + 1;
    if (g_fvf_state->header.magic != FVF_MAGIC) {
        unlock_data_region(g_fvf_state, MovieStateBytes);
        delete g_fvf_state;
        return FVF_NOT_A_MOVIE;
    }
    g_fvf_frame.pending = 0;
    if (params->palette_entries)
        g_fvf_state->video.palette_count = params->palette_entries;
    if (g_fvf_state->video.palette_count > 31)
        g_fvf_state->video.palette_first = (0xff - g_fvf_state->video.palette_count) / 2;
    g_fvf_settings.colour = g_fvf_state->video.colour;
    byte *palette = g_fvf_default_palette;
    if (params->palette_data)
        palette = (byte *)params->palette_data;
    if (g_fvf_state->video.palette_count)
        g_fvf_settings.palette = palette;
    g_fvf_settings.mode = params->option_flags;
    g_fvf_settings.codec = g_fvf_state->video.codec;
    g_fvf_frame.x = params->x;
    g_fvf_frame.y = params->y;
    g_fvf_settings.src_width = g_fvf_state->video.width;
    g_fvf_frame.pending = 0;
    g_fvf_settings.src_height = g_fvf_state->video.height;
    g_fvf_settings.pal_movie = g_fvf_state->video.palette_first;
    g_fvf_settings.pal_fixed = g_fvf_state->video.palette_count;
    g_fvf_settings.codec = 0;
    if (g_fvf_settings.colour == 0)
        g_fvf_settings.mode |= 2;
    g_fvf_use_palette = !((bool)(g_fvf_settings.mode & 2)) && g_fvf_settings.format == 0;
    if (g_fvf_settings.format == 0) {
        if ((bool)(g_fvf_settings.mode & 2)) {
            g_fvf_settings.pal_first = 0xbf;
        } else {
            short first = 0xff - g_fvf_state->video.palette_count - g_fvf_state->video.palette_first * 2;
            if (first < 0)
                goto release_movie;
            g_fvf_settings.pal_first = first;
        }
    }
    if (params->audio_vol)
        g_fvf_audio_state = AudioWanted;
    if (g_fvf_settings.mode == 1) {         /* half-size output: centre a 160 x 100 picture when the given place is off screen */
        switch (g_fvf_settings.screen_height) {
        case LINES_320x200:
            if (params->x > 159 || params->y > 99) {
                g_fvf_frame.x = 80;
                g_fvf_frame.y = 50;
            }
            break;
        case LINES_640x400:
            if (params->x > 479 || params->y > 299) {
                g_fvf_frame.x = 240;
                g_fvf_frame.y = 150;
            }
            break;
        case LINES_640x480:
            if (params->x > 479 || params->y > 379) {
                g_fvf_frame.x = 240;
                g_fvf_frame.y = 180;
            }
            break;
        case LINES_800x600:
            if (params->x > 639 || params->y > 499) {
                g_fvf_frame.x = 320;
                g_fvf_frame.y = 250;
            }
            break;
        }
    } else {                                /* full size: the same for 320 x 200 */
        switch (g_fvf_settings.screen_height) {
        case LINES_320x200:
            g_fvf_frame.y = g_fvf_frame.x = 0;
            break;
        case LINES_640x400:
            if (params->x > 319 || params->y > 199) {
                g_fvf_frame.x = 160;
                g_fvf_frame.y = 100;
            }
            break;
        case LINES_640x480:
            if (params->x > 319 || params->y > 279) {
                g_fvf_frame.x = 160;
                g_fvf_frame.y = 140;
            }
            break;
        case LINES_800x600:
            if (params->x > 479 || params->y > 399) {
                g_fvf_frame.x = 240;
                g_fvf_frame.y = 200;
            }
            break;
        }
    }
    result = FvdInit(&g_fvf_settings);
    if (result != 0) {
        fvf_unlock_memory();
release_movie:
        fvf_close_file(g_fvf_state);
        unlock_data_region(g_fvf_state, MovieStateBytes);
        delete g_fvf_state;
    } else {
        if (g_sound_driver_id && g_fvf_state->audio.format && !g_fvf_audio_state) {
            fvf_audio_open();
            fvf_audio_stop();
        }
        g_fvf_frame_count = -1;
        if (result == 0) {
            lock_code_region((void *)fvf_lock_start, (char *)fvf_lock_end - (char *)fvf_lock_start);
            lock_data_region(&g_fvf_bss_lock_start, &g_fvf_bss_lock_end - &g_fvf_bss_lock_start);
            lock_data_region(&g_fvf_data_lock_start, &g_fvf_data_lock_end - &g_fvf_data_lock_start);
        }
        g_fvf_is_open = 1;
        g_fvf_start_clock = CLOCK_NOW();   /* the timer interrupt advances it */
    }
    return result;
}

/** @brief Show the next frame when it is due: by the bytes the driver has played, or by the game clock for a silent movie.
 *  @note [asm] DOS VA 0x17fd0, 125 bytes. */
void fvf_sync_frames(void)
{
    int due;

    if (g_fvf_ring)
        due = sosDIGIGetBytesProcessed(g_fvf_driver, g_fvf_sample_handle) / g_fvf_bytes_per_frame - g_fvf_frame_count;
    else
        due = (g_game_clock - g_fvf_start_clock) * 15 / SECONDS(1) - g_fvf_frame_count;
    if (due > 0)
        fvf_show_frame(due > 1 ? 1 : 0);
}

