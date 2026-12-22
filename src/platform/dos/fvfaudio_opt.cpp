/** @file fvfaudio_opt.cpp
 *  @brief DOS movie frame queue, decoder scheduling and audio start.
 *  @compile optimised
 */

#include "platform.h"
#include "types.h"
#include "dos_audio.h"
#include "fvd_codec.h"
#include "fvf_video.h"

/** Sound volume setting (read by adminmnu_get_dat_102ac4 / shiploop_get_dat_102ac4). Lives in the INI/options data area. [asm] Was Ghidra DAT_00102ac4 (DOS 0x102ac4). */
#define g_sound_volume (DAT_00102ac4)

/** Non-zero to blit through the VBE path. [inf] Was Ghidra DAT_00189748 (DOS 0x189748). */
#define g_use_vbe_blit (DAT_00189748)

/** Word whose high byte (at +2) selects the title screen variant. [inf] Was Ghidra DAT_00189554 (DOS 0x189554). */
#define g_admin_title_param (DAT_00189554)

/** Copy of g_sound_driver_handle kept by sounds_21cf0. [inf] Was Ghidra DAT_0020ef34 (DOS 0x20ef34). */
#define g_sound_driver_handle_copy (DAT_0020ef34)

/** Sound driver/card id (8 and above = streaming-capable). [inf] Was Ghidra DAT_0018eec8 (DOS 0x18eec8). */
#define g_sound_driver_id (DAT_0018eec8)

/** Frames played so far (incremented per frame). [inf] Was Ghidra DAT_00102cec (DOS 0x102cec). */
#define g_fvf_frame_count (DAT_00102cec)

/** Audio ring size in bytes (doubled for stereo). [inf] Was Ghidra DAT_00189740 (DOS 0x189740). */
#define g_fvf_audio_ring_bytes (DAT_00189740)

/** Non-zero when the movie audio is stereo. [inf] Was Ghidra DAT_00189744 (DOS 0x189744). */
#define g_fvf_audio_stereo (DAT_00189744)

/** Divisor converting audio bytes to frames. [inf] Was Ghidra DAT_0018974c (DOS 0x18974c). */
#define g_fvf_audio_rate_div (DAT_0018974c)

/** Audio state; AudioReady when the stream is set up. [inf] Was Ghidra DAT_00189754 (DOS 0x189754). */
#define g_fvf_audio_state (DAT_00189754)

/** Audio samples played. [inf] Was Ghidra DAT_00189794 (DOS 0x189794). */
#define g_fvf_audio_played (DAT_00189794)

/** Pointer to the video chunk of the current frame. [inf] Was Ghidra DAT_00189758 (DOS 0x189758). */
#define g_fvf_video_chunk (DAT_00189758)

/** Game clock when playback started. [inf] Was Ghidra DAT_00189790 (DOS 0x189790). */
#define g_fvf_start_clock (DAT_00189790)

/** Non-zero while playback is paused. [inf] Was Ghidra DAT_00189798 (DOS 0x189798). */
#define g_fvf_paused (DAT_00189798)

/** Non-zero when auxiliary chunks are processed. [inf] Was Ghidra DAT_001897a0 (DOS 0x1897a0). */
#define g_fvf_aux_enabled (DAT_001897a0)

/** Result of FvdProcessVideoFrame. [inf] Was Ghidra DAT_00189750 (DOS 0x189750). */
#define g_fvf_video_result (DAT_00189750)

/** Non-zero once audio output has started. [inf] Was Ghidra DAT_0018979c (DOS 0x18979c). */
#define g_fvf_audio_started (DAT_0018979c)

/** Non-zero to skip blitting the frame. [inf] Was Ghidra DAT_0018975c (DOS 0x18975c). */
#define g_fvf_skip_blit (DAT_0018975c)

/** Audio low-water mark (samples - 0x800). [inf] Was Ghidra DAT_00189796 (DOS 0x189796). */
#define g_fvf_audio_low_water (DAT_00189796)

/** Audio flag set by fvfaudio_172bc/172e8. [inf] Was Ghidra DAT_0018979e (DOS 0x18979e). */
#define g_fvf_audio_flag (DAT_0018979e)

/** Pointer to the auxiliary chunk of the current frame. [inf] Was Ghidra DAT_00189764 (DOS 0x189764). */
#define g_fvf_aux_chunk (DAT_00189764)

/** Allocated audio ring buffer ("audio_hook"). [inf] Was Ghidra DAT_001897a8 (DOS 0x1897a8). */
#define g_fvf_audio_hook_buf (DAT_001897a8)

/** Audio ring write position. [inf] Was Ghidra DAT_001897ac (DOS 0x1897ac). */
#define g_fvf_audio_write_pos (DAT_001897ac)

/** Audio ring read position. [inf] Was Ghidra DAT_001897b0 (DOS 0x1897b0). */
#define g_fvf_audio_read_pos (DAT_001897b0)

/** Audio ring size in samples. [inf] Was Ghidra DAT_001897b4 (DOS 0x1897b4). */
#define g_fvf_audio_ring_samples (DAT_001897b4)

/** Movie audio sample (MovieAudioSample). [inf] Was Ghidra DAT_001897b8 (DOS 0x1897b8). */
#define g_fvf_audio_sample (DAT_001897b8)

/** Audio stream handle. [inf] Was Ghidra DAT_001897bc (DOS 0x1897bc). */
#define g_fvf_audio_handle (DAT_001897bc)

/** Audio data selector result of runtime_b37ac. [inf] Was Ghidra DAT_001897c0 (DOS 0x1897c0). */
#define g_fvf_audio_selector (DAT_001897c0)

/** Audio fill level. [inf] Was Ghidra DAT_001897c4 (DOS 0x1897c4). */
#define g_fvf_audio_fill (DAT_001897c4)

/** Bytes in the chunk following the current one. [inf] Was Ghidra DAT_001897c8 (DOS 0x1897c8). */
#define g_fvf_following_bytes (DAT_001897c8)

/** Read offset when a chunk continues. [inf] Was Ghidra DAT_001897cc (DOS 0x1897cc). */
#define g_fvf_read_offset (DAT_001897cc)

/** Bytes read for the current chunk. [inf] Was Ghidra DAT_001897d0 (DOS 0x1897d0). */
#define g_fvf_read_bytes (DAT_001897d0)

/** Non-zero when the read continues a previous chunk. [inf] Was Ghidra DAT_001897d4 (DOS 0x1897d4). */
#define g_fvf_continuing (DAT_001897d4)

/** Frame header flags (cleared per frame). [inf] Was Ghidra DAT_00189774 (DOS 0x189774). */
#define g_fvf_hdr_flags (DAT_00189774)

/** Frame header width. [inf] Was Ghidra DAT_00189770 (DOS 0x189770). */
#define g_fvf_hdr_width (DAT_00189770)

/** Frame header height. [inf] Was Ghidra DAT_00189772 (DOS 0x189772). */
#define g_fvf_hdr_height (DAT_00189772)

/** Frame header extra field. [inf] Was Ghidra DAT_00189780 (DOS 0x189780). */
#define g_fvf_hdr_extra (DAT_00189780)

/** Frame header word 8. [inf] Was Ghidra DAT_0018977e (DOS 0x18977e). */
#define g_fvf_hdr_field_8 (DAT_0018977e)

/** Audio request mode dword (set to 2). [inf] Was Ghidra DAT_00102d04 (DOS 0x102d04). */
#define g_fvf_audio_req_mode (DAT_00102d04)

/** Audio request flags dword. [inf] Was Ghidra DAT_00102d1c (DOS 0x102d1c). */
#define g_fvf_audio_req_flags (DAT_00102d1c)

/** Audio request record passed to fvfaudio_1707c. [inf] Was Ghidra DAT_00102cf4 (DOS 0x102cf4). */
#define g_fvf_audio_request (DAT_00102cf4)

/** DPMI register block A (0x78 bytes) for awayteam_dpmi_int31. [inf] Was Ghidra DAT_00102cf0 (DOS 0x102cf0). */
#define g_fvf_dpmi_regs_a (DAT_00102cf0)

/** DPMI register block B (0x9c bytes). [inf] Was Ghidra DAT_0018973c (DOS 0x18973c). */
#define g_fvf_dpmi_regs_b (DAT_0018973c)

/** Word flag cleared by fvf_open. [inf] Was Ghidra DAT_0018979a (DOS 0x18979a). */
#define g_fvf_flag_9a (DAT_0018979a)

/** Pointer to the FvfVideoParams passed to fvf_open. [inf] Was Ghidra DAT_00189784 (DOS 0x189784). */
#define g_fvf_params_ptr (DAT_00189784)

/** Option byte copied from g_fvf_state+0x22e. [inf] Was Ghidra DAT_00189768 (DOS 0x189768). */
#define g_fvf_state_opt (DAT_00189768)

/** Default palette data used when none is supplied. [inf] Was Ghidra DAT_00102cbc (DOS 0x102cbc). */
#define g_fvf_default_palette (DAT_00102cbc)

/** Option flags from the FVF params. [inf] Was Ghidra DAT_0018976e (DOS 0x18976e). */
#define g_fvf_option_flags (DAT_0018976e)

/** Option byte copied from the movie header +0x230. [inf] Was Ghidra DAT_00189769 (DOS 0x189769). */
#define g_fvf_movie_opt (DAT_00189769)

/** Destination X. [inf] Was Ghidra DAT_00189760 (DOS 0x189760). */
#define g_fvf_x (DAT_00189760)

/** Destination Y. [inf] Was Ghidra DAT_00189762 (DOS 0x189762). */
#define g_fvf_y (DAT_00189762)

/** Source width from the movie header. [inf] Was Ghidra DAT_0018976a (DOS 0x18976a). */
#define g_fvf_src_w (DAT_0018976a)

/** Source height from the movie header. [inf] Was Ghidra DAT_0018976c (DOS 0x18976c). */
#define g_fvf_src_h (DAT_0018976c)

/** Movie header byte (+0x249). [inf] Was Ghidra DAT_00189778 (DOS 0x189778). */
#define g_fvf_misc_a (DAT_00189778)

/** Movie header byte (+0x248). [inf] Was Ghidra DAT_00189777 (DOS 0x189777). */
#define g_fvf_misc_b (DAT_00189777)

/** Byte initialised to 0xbf. [inf] Was Ghidra DAT_00189776 (DOS 0x189776). */
#define g_fvf_misc_c (DAT_00189776)

#if defined(PLATFORM_DOS)

#pragma inline_depth(0)

class Menu;
uint resmgr_216d2(undefined4 file, undefined4 buffer, undefined4 bytes);
void *sprite_alloc(unsigned size, const char *tag, const char *file, int line);
undefined4 awayteam_359be(...);
void fvfaudio_16f70(void);
void fvfaudio_171e4(void);
extern "C" void fvf_queue_pcm(uint samples, char *pcm);
#pragma aux fvf_queue_pcm "fvf_queue_pcm" parm caller [] modify exact [eax ecx edx];
int awayteam_36320(...);

extern dword g_fvf_state, g_game_clock;
extern dword DAT_00102ac4, DAT_00102cec, DAT_00189554;
extern dword DAT_00189740, DAT_00189744, DAT_00189748, DAT_0018974c;
extern word DAT_00189754, DAT_00189794;
extern dword DAT_00189758, DAT_00189788, DAT_00189790;
extern word DAT_00189798, DAT_001897a0;
extern byte DAT_00189750, DAT_0018979c;
extern word DAT_0018975c, DAT_00189796, DAT_0018979e;
extern dword DAT_00189764;
extern dword DAT_001897a8, DAT_001897ac, DAT_001897b0, DAT_001897b4, DAT_001897b8, DAT_001897bc;
extern dword DAT_001897c0, DAT_001897c4, DAT_001897c8, DAT_001897cc;
extern dword DAT_001897d0, DAT_001897d4;

enum ChunkState { ChunkEnd = 0x7ff1, ChunkFree = 0x7fff, ChunkReady = 0x8000, ChunkReading = 0x8001 };
enum AudioState { AudioReady = 1, AudioWaitingForSpace = 0x21 };
enum { ChunkHeaderBytes = 0x10, MaxChunkBytes = 0xf800, ReadBlockBytes = 0x1800 };
enum { AudioRingSamples = 0xb000, AudioBlockSamples = 0x800 };

void __far fvfaudio_177bc(void);

#pragma pack(1)
struct ChunkHeader {
    word kind;
    word framesRemaining;
    dword reserved04[2];
    dword followingChunkBytes;
};

struct FrameHeader {
    word kind;
    dword bytes;
    dword videoOffset;
    dword auxiliaryOffset;
    dword audioOffset;
};

struct MovieChunk {
    MovieChunk *previous, *next;
    ChunkHeader *buffer;
    FrameHeader *frame;
    word state;
};

struct MoviePlayback {
    byte reserved000[0x1bc];
    dword file;
    dword reserved1c0;
    MovieChunk *reader, *writer;
    byte reserved1cc[0x23e - 0x1cc];
    dword totalFrames;
};

struct MovieAudioSample {
    byte *data;
    word dataSelector;
    word reserved06;
    int bytes;
    byte reserved0c[8];
    dword volume;
    dword reserved18;
    dword callbackOffset;
    word callbackSelector;
    byte reserved22[7];
    byte flags;
};
#pragma pack()

typedef char CheckChunkHeader[sizeof(ChunkHeader) == ChunkHeaderBytes ? 1 : -1];
typedef char CheckFrameHeader[sizeof(FrameHeader) == 0x12 ? 1 : -1];
typedef char CheckChunkState[offsetof(MovieChunk, state) == 0x10 ? 1 : -1];
typedef char CheckFrameCount[offsetof(MoviePlayback, totalFrames) == 0x23e ? 1 : -1];
typedef char CheckAudioFlags[offsetof(MovieAudioSample, flags) == 0x29 ? 1 : -1];

/** [asm] 0x16fb4. Allocate and lock the DOS audio ring before HMI starts reading it. */
undefined4 fvfaudio_16fb4(void)
{
    MovieAudioSample *sample = (MovieAudioSample *)g_fvf_audio_sample;
    if (!sample)
        return 1;
    sample->dataSelector = 0;
    sample->data = 0;
    g_fvf_audio_ring_bytes = g_fvf_audio_stereo ? AudioRingSamples * 2 : AudioRingSamples;
    g_fvf_audio_hook_buf = (dword)sprite_alloc(g_fvf_audio_ring_bytes, "audio_hook", "..\\lib\\fvfaudio.cpp", 0x1c6);
    if (!g_fvf_audio_hook_buf)
        return 1;
    awayteam_359be(g_fvf_audio_hook_buf, g_fvf_audio_ring_bytes);
    g_fvf_audio_fill = 0;
    sample->bytes = AudioBlockSamples;
    sample->callbackOffset = (dword)fvfaudio_177bc;
    g_fvf_audio_read_pos = 0;
    sample->dataSelector = dos_audio_data_selector();
    g_fvf_audio_write_pos = 0;
    sample->data = (byte *)g_fvf_audio_hook_buf;
    g_fvf_audio_ring_samples = AudioRingSamples;
    sample->callbackSelector = dos_audio_code_selector();
    return 0;
}

/** [asm] 0x16cec. Refill at most one read block before returning to the movie pump. */
void fvfaudio_16cec(Menu *handle)
{
    MoviePlayback *movie = (MoviePlayback *)handle;
    MovieChunk *next = movie->writer->next;
    if (next->state != ChunkFree)
        return;
    bool continuing = g_fvf_continuing != 0;
    if (!continuing) {
        g_fvf_following_bytes = movie->writer->buffer->followingChunkBytes;
        if (!g_fvf_following_bytes || g_fvf_following_bytes > MaxChunkBytes) {
            next->state = ChunkEnd;
            return;
        }
    }

    dword offset = continuing ? g_fvf_read_offset : 0;
    dword bytes = g_fvf_following_bytes - offset;
    if (bytes > ReadBlockBytes)
        bytes = ReadBlockBytes;
    g_fvf_read_bytes = bytes;
    if (bytes && resmgr_216d2(movie->file, (dword)next->buffer + offset, bytes) != bytes) {
        next->state = ChunkEnd;
        g_fvf_continuing = 0;
        return;
    }
    g_fvf_read_offset = offset + bytes;
    if (continuing && g_fvf_read_offset == g_fvf_following_bytes) {
        next->state = ChunkReady;
        next->frame = (FrameHeader *)((byte *)next->buffer + ChunkHeaderBytes);
        movie->writer = next;
        g_fvf_continuing = 0;
    } else {
        g_fvf_continuing = 1;
    }
}

/** [asm] 0x17110. Start the movie's HMI sample using a protected-mode selector. */
void fvfaudio_17110(void)
{
    if (g_fvf_audio_hook_buf) {
        MovieAudioSample *sample = (MovieAudioSample *)g_fvf_audio_sample;
        sample->volume = g_sound_volume;
        sample->flags |= 1;
        g_fvf_audio_selector = runtime_b37ac(g_fvf_audio_handle, sample, dos_audio_data_selector());
        ++g_fvf_audio_fill;
    }
}

/** [asm] 0x172bc. Start immediately unless the first decoded frame is pending. */
void fvfaudio_172bc(void)
{
    if (!g_fvf_audio_started) {
        *(word *)&g_fvf_audio_flag = 1;
        return;
    }
    if (!g_fvf_paused)
        fvfaudio_17110();
    *(word *)&g_fvf_audio_flag = 0;
}

/** [asm] 0x172e8. Request stop and delegate active playback cleanup. */
void fvfaudio_172e8(void)
{
    *(word *)&g_fvf_audio_flag = 1;
    if (g_fvf_audio_started)
        fvfaudio_171e4();
}

/** [asm] 0x1737c. Consume a frame, handing exhausted chunks back to the producer. */
int fvfaudio_1737c(int *cursor)
{
    MovieChunk *chunk = (MovieChunk *)*cursor;
    if (chunk->state == ChunkReading && chunk->buffer->framesRemaining == 0) {
        MovieChunk *next = chunk->next;
        if (next->state != ChunkReady && next->state != ChunkEnd)
            return 0;
        chunk->state = ChunkFree;
        *cursor = (int)next;
        chunk = next;
    }
    if (chunk->state != ChunkReady && chunk->state != ChunkReading)
        return 0;

    FrameHeader *frame = chunk->frame;
    if (chunk->state == ChunkReading && chunk->buffer->framesRemaining == 1)
        chunk->frame = (FrameHeader *)((byte *)chunk->buffer + ChunkHeaderBytes);
    else
        chunk->frame = (FrameHeader *)((byte *)frame + frame->bytes);
    --chunk->buffer->framesRemaining;
    chunk->state = ChunkReading;
    return (int)frame;
}

/** [asm] 0x17698. Take the next frame and make its decoded audio payload available. */
void fvfaudio_17698(void)
{
    MoviePlayback *movie = (MoviePlayback *)g_fvf_state;
    FrameHeader *frame = (FrameHeader *)fvfaudio_1737c((int *)&movie->reader);
    if (!frame)
        return;
    ++g_fvf_frame_count;
    g_fvf_video_chunk = (dword)frame + frame->videoOffset;
    *(dword *)&g_fvf_aux_chunk = frame->auxiliaryOffset && g_fvf_aux_enabled ? (dword)frame + frame->auxiliaryOffset : 0;
    DAT_00189788 = frame->audioOffset ? (dword)frame + frame->audioOffset : 0;
    if (g_fvf_audio_state != AudioReady || !DAT_00189788)
        return;

    dword *audio = (dword *)DAT_00189788;
    if (g_fvf_audio_played < *audio) {
        g_fvf_audio_played = (word)(*audio + 0x800);
        *(word *)&g_fvf_audio_low_water = (word)(*audio - 0x800);
        if (g_fvf_audio_played > 0xa800) {
            *audio = 0x9800;
            g_fvf_audio_played = 0xa800;
            *(word *)&g_fvf_audio_low_water = 0x9800;
        }
    }
    if (g_fvf_audio_ring_samples >= *audio)
        fvf_queue_pcm((word)*audio, (char *)(audio + 1));
    else if (g_fvf_audio_fill)
        g_fvf_audio_state = AudioWaitingForSpace;
}

/** [asm] 0x177bc. HMI calls this far callback after consuming one audio block. */
void __far fvfaudio_177bc(void)
{
    MovieAudioSample *sample = (MovieAudioSample *)g_fvf_audio_sample;
    ++g_fvf_audio_fill;
    unsigned stride = g_fvf_audio_stereo ? 2 : 1;
    int consumed = sample->bytes / stride;
    g_fvf_audio_ring_samples += consumed;
    int available = AudioRingSamples - g_fvf_audio_ring_samples;
    if (available > 0) {
        g_fvf_audio_write_pos += consumed;
        if (g_fvf_audio_write_pos >= AudioRingSamples)
            g_fvf_audio_write_pos = 0;
        int next = AudioRingSamples - g_fvf_audio_write_pos;
        if (next > AudioBlockSamples)
            next = AudioBlockSamples;
        if (next > available)
            next = available;
        sample->dataSelector = dos_audio_data_selector();
        sample->data = (byte *)g_fvf_audio_hook_buf + g_fvf_audio_write_pos * stride;
        sample->bytes = next * stride;
    } else {
        g_fvf_audio_ring_samples -= consumed;
        if (consumed <= 1)
            return;
    }
    runtime_b3e6d(g_fvf_audio_handle, g_fvf_audio_selector, sample, dos_audio_data_selector());
}

/** [asm] 0x17918. Decode the next frame and start deferred audio after the first frame. */
uint fvfaudio_17918(undefined4 skipBlit)
{
    MoviePlayback *movie = (MoviePlayback *)g_fvf_state;
    uint result = movie->reader->state;
    if (result == ChunkReading) {
        *(word *)&g_fvf_skip_blit = (word)skipBlit;
        g_fvf_video_chunk = 0;
        fvfaudio_17698();
        if (g_fvf_video_chunk) {
            result = FvdProcessVideoFrame((FvfChunk *)&g_fvf_video_chunk, (long *)&g_fvf_video_result);
            if (g_use_vbe_blit && !(word)skipBlit)
                result = awayteam_36320();
            if (g_fvf_paused) {
                fvfaudio_17110();
                g_fvf_paused = 0;
            }
        }
    }
    return result;
}

/** [asm] 0x17fd0. Time frames from the sample position, or from the game clock for silent movies. */
void fvfaudio_17fd0(void)
{
    dword target;
    if (g_fvf_audio_hook_buf) {
        target = (dword)runtime_b5167(g_fvf_audio_handle, g_fvf_audio_selector) / g_fvf_audio_rate_div;
    } else {
        target = (g_game_clock - g_fvf_start_clock) * 15 / 0x123;
    }
    long ahead = (long)(target - g_fvf_frame_count);
    if (ahead > 0)
        fvfaudio_17918(ahead > 1);
}

/** [asm] 0x17304. Return zero while playback continues. */
undefined4 fvf_pump_frame(void)
{
    if (!g_fvf_audio_started)
        return 1;
    MoviePlayback *movie = (MoviePlayback *)g_fvf_state;
    fvfaudio_17fd0();
    fvfaudio_16cec((Menu *)movie);
    fvfaudio_17fd0();
    if (g_admin_title_param && g_fvf_audio_state == AudioWaitingForSpace)
        fvfaudio_16f70();
    return movie->totalFrames - g_fvf_frame_count <= 1 || movie->reader->state == ChunkEnd;
}

#define NOPROTO_fvfaudio_16f70
#define NOPROTO_fvfaudio_1715c
#define NOPROTO_fvfaudio_17090
#define NOPROTO_fvfaudio_17180
#define NOPROTO_fvfaudio_171e4
#define NOPROTO_fvfaudio_177bc

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
int runtime_b3dc0(...);
void fvfaudio_16f70(void);
void fvfaudio_1715c(void);

int runtime_b30c0(...);
int runtime_b3248(...);
int runtime_b37ac(...);
int runtime_b3e6d(...);
int runtime_b5167(...);
void fvfaudio_17090(void);
void fvfaudio_17180(void);
void fvfaudio_171e4(void);

/** @brief (not yet identified)
 *  @note DOS VA 0x168c4, 386 bytes. */
int * fvfaudio_168c4(int *param_1,int param_2,int param_3)

{
  void *pvVar1;
  int iVar2;
  
  param_1[0x6e] = 0;
  while (param_1[0x6e] < param_3) {
    pvVar1 = _ncalloc(64000,"bcs","..\\lib\\fvfaudio.cpp",0xb6);
    *(void **)((int)param_1 + param_1[0x6e] * 0x16 + 8) = pvVar1;
    if (pvVar1 == (void *)0x0) break;
    awayteam_359be(*(Menu **)((int)param_1 + param_1[0x6e] * 0x16 + 8),64000);
    *(int *)(param_1[0x6e] * 0x16 + 4 + (int)param_1) = (param_1[0x6e] + 1) * 0x16 + (int)param_1;
    *(int *)((int)param_1 + param_1[0x6e] * 0x16) = (int)param_1 + (param_1[0x6e] + -1) * 0x16;
    *(int *)((int)param_1 + param_1[0x6e] * 0x16 + 0xc) =
         *(int *)((int)param_1 + param_1[0x6e] * 0x16 + 8) + 0x10;
    *(undefined2 *)((int)param_1 + param_1[0x6e] * 0x16 + 0x10) = 0x7fff;
    param_1[0x6e] = (param_1[0x6e] + 1);
  }
  if (param_1[0x6e] < param_2) {
    while (param_1[0x6e] != 0) {
      iVar2 = param_1[0x6e] + -1;
      param_1[0x6e] = iVar2;
      awayteam_dpmi_int31(*(Menu **)((int)param_1 + iVar2 * 0x16 + 8),64000);
      sprite_free(*(undefined4 *)((int)param_1 + param_1[0x6e] * 0x16 + 8),"..\\lib\\fvfaudio.cpp", 200);
      *(undefined4 *)((int)param_1 + param_1[0x6e] * 0x16 + 8) = 0;
    }
  }
  else {
    *param_1 = (int)param_1 + (param_1[0x6e] + -1) * 0x16;
    *(int **)((int)param_1 + (param_1[0x6e] + -1) * 0x16 + 4) = param_1;
    param_1[0x71] = (int)param_1;
    param_1[0x72] = (int)param_1;
  }
  return param_1;
}

/** @brief (not yet identified)
 *  @relates Menu
 *  @note DOS VA 0x16a48, 94 bytes. */
int fvfaudio_16a48(Menu *self,undefined4 param_2)

{
  int iVar1;
  
  while (self->field340_0x1b8 != 0) {
    iVar1 = self->field340_0x1b8 + -1;
    self->field340_0x1b8 = iVar1;
    awayteam_dpmi_int31(*(Menu **)((int)self + iVar1 * 0x16 + 8),64000);
    sprite_free(*(undefined4 *)((int)&self->field5_0x6 + self->field340_0x1b8 * 0x16 + 2), "..\\lib\\fvfaudio.cpp",0xd9);
    iVar1 = self->field340_0x1b8;
  }
  return (int)self;
}

/** @brief (not yet identified)
 *  @relates Menu
 *  @note DOS VA 0x16aa8, 559 bytes. */
undefined4 fvfaudio_16aa8(Menu *self,undefined4 param_2)

{
  int iVar1;
  uint uVar2;
  undefined4 uVar3;
  uint uVar4;
  undefined1 auStack_14 [4];
  
  iVar1 = resmgr_21699(param_2,auStack_14);
  self->field341_0x1bc = iVar1;
  uVar2 = resmgr_216d2(self->field341_0x1bc,&self->field351_0x1cc,0x60);
  if (uVar2 != 0x60) {
    uVar3 = 0xffffffff;
  }
  else {
    resmgr_2170f(self->field341_0x1bc,self->field369_0x1e4,0);
    uVar2 = resmgr_216d2(self->field341_0x1bc,&self->field435_0x22c,0x2c);
    if (uVar2 != 0x2c) {
      return 0xffffffff;
    }
    resmgr_2170f(self->field341_0x1bc,self->field370_0x1e8,0);
    uVar2 = resmgr_216d2(self->field341_0x1bc,&self->field476_0x258,0x10);
    if (uVar2 != 0x10) {
      return 0xffffffff;
    }
    resmgr_2170f(self->field341_0x1bc,self->field465_0x24a,0);
    uVar2 = (uint)self->field464_0x249 * 3;
    uVar4 = resmgr_216d2(self->field341_0x1bc,&self->field492_0x268,uVar2);
    if (uVar4 != uVar2) {
      return 0xffffffff;
    }
    iVar1 = *(int *)((int)&self->field5_0x6 + 2);
    resmgr_2170f(self->field341_0x1bc,self->field368_0x1e0,0);
    uVar2 = resmgr_216d2(self->field341_0x1bc,iVar1,0x10);
    if (uVar2 != 0x10) {
      return 0xffffffff;
    }
    resmgr_2170f(self->field341_0x1bc,self->field368_0x1e0,0);
    uVar2 = *(uint *)(iVar1 + 8);
    uVar4 = resmgr_216d2(self->field341_0x1bc,iVar1,uVar2);
    if (uVar4 != uVar2) {
      return 0xffffffff;
    }
    iVar1 = *(int *)((int)&self->field5_0x6 + 2);
    resmgr_2170f(self->field341_0x1bc,self->field367_0x1dc,0);
    uVar2 = resmgr_216d2(self->field341_0x1bc,iVar1,0x10);
    if (uVar2 != 0x10) {
      return 0xffffffff;
    }
    resmgr_2170f(self->field341_0x1bc,self->field367_0x1dc,0);
    uVar2 = *(uint *)(iVar1 + 8);
    uVar4 = resmgr_216d2(self->field341_0x1bc,iVar1,uVar2);
    if (uVar4 != uVar2) {
      return 0xffffffff;
    }
    iVar1 = *(int *)((int)&self->field5_0x6 + 2);
    self->field8_0x10 = 0x8001;
    self->field7_0xc = (undefined *)(iVar1 + 0x10);
    uVar3 = 0;
  }
  return uVar3;
}

/** @brief (not yet identified)
 *  @relates Menu
 *  @note DOS VA 0x16cd8, 20 bytes. */
void fvfaudio_16cd8(Menu *self)

{
  resmgr_2173a(self->field341_0x1bc);
  return;
}

undefined4 fvfaudio_16e58(short *param_1)

{
  undefined *puVar2;
  
  puVar2 = (undefined *)0x0;
  if (((*(int *)(param_1 + 10) == 0) && (*param_1 != 2))) {
    puVar2 = (undefined *)(runtime_b3248(*(int *)(param_1 + 6) >> 0x10));
    if ((puVar2 == (undefined *)0x0)) {
      return 1;
      }
  }
  /* bits-per-pixel -> pixel format code (switch on a 16-bit value) */
  switch ((ushort)param_1[9]) {
  case 8:
    g_fvf_hdr_flags = 0;
    g_fvf_aux_enabled = 1;
    break;
  case 0xf:
    g_fvf_hdr_flags = 1;
    g_fvf_aux_enabled = 0;
    break;
  case 0x10:
    g_fvf_hdr_flags = 3;
    g_fvf_aux_enabled = 0;
    break;
  case 0x18:
    g_fvf_hdr_flags = 6;
    g_fvf_aux_enabled = 0;
    break;
  }
  *(ushort *)&g_fvf_hdr_width = param_1[3];
  g_fvf_hdr_height = param_1[4];
  g_fvf_hdr_extra = 0;
  g_fvf_hdr_extra = (undefined4)(*(undefined **)(param_1 + 10));
  if (g_fvf_hdr_extra == 0) {
    g_fvf_hdr_extra = (undefined4)(puVar2);
  }
  *(undefined **)(param_1 + 10) = (undefined *)(g_fvf_hdr_extra);
  *(ushort *)&g_fvf_hdr_field_8 = param_1[8];
  if (g_fvf_hdr_flags == 6) {
    g_fvf_hdr_flags = 5;
  }
  return 0;
}

#define DAT_00189788 (*(int **)&DAT_00189788)
/** @brief (not yet identified)
 *  @note DOS VA 0x16f70, 66 bytes. */
void fvfaudio_16f70(void)

{
  if (g_fvf_audio_state == 0x21) {
    if ((*DAT_00189788 != 0) && (*DAT_00189788 <= g_fvf_audio_ring_samples)) {
      fvf_queue_pcm((uint)(ushort)*DAT_00189788, (char *)(DAT_00189788 + 1));
      g_fvf_audio_state = 1;
    }
  }
  return;
}
#undef DAT_00189788

/** @brief (not yet identified)
 *  @note DOS VA 0x1707c, 19 bytes. */
void fvfaudio_1707c(undefined4 param_1,undefined4 param_2)

{
  g_fvf_audio_handle = param_1;
  g_fvf_audio_sample = param_2;
  return;
}

void fvfaudio_17090(void)

{
  undefined4 uVar1;
  
  *(dword *)&g_fvf_audio_req_mode = 2;
  *(dword *)&g_fvf_audio_req_flags = 0;
  g_fvf_audio_rate_div = 0x5be;
  if (8 < g_sound_driver_id) {
    g_fvf_audio_rate_div = 0xb7c;
  }
  g_fvf_audio_stereo = (uint)(8 < g_sound_driver_id);
  fvfaudio_1707c(g_sound_driver_handle_copy,&g_fvf_audio_request);
  uVar1 = fvfaudio_16fb4();
  if ((short)uVar1 == 1) {
    g_fvf_audio_state = 99;
  }
  else {
    g_fvf_audio_state = 1;
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x1715c, 34 bytes. */
void fvfaudio_1715c(void)

{
  if (g_fvf_audio_hook_buf != 0) {
    runtime_b3dc0(g_fvf_audio_handle,g_fvf_audio_selector);
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x17180, 97 bytes. */
void fvfaudio_17180(void)

{
  undefined4 *puVar1;
  
  if (g_fvf_audio_hook_buf != 0) {
    awayteam_dpmi_int31(g_fvf_audio_hook_buf,g_fvf_audio_ring_bytes);
    sprite_free(g_fvf_audio_hook_buf,"..\\lib\\fvfaudio.cpp",0x20d);
    puVar1 = (undefined4 *)(g_fvf_audio_sample);
    *(undefined2 *)(puVar1 + 1) = 0;
    *(undefined2 *)(puVar1 + 8) = 0;
    *puVar1 = 0;
    g_fvf_audio_hook_buf = (undefined4)((Menu *)0x0);
    puVar1[7] = 0;
    g_fvf_audio_fill = 0;
    puVar1[2] = 0;
  }
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x171e4, 217 bytes. */
void fvfaudio_171e4(void)

{
  Menu *this_;
  
  if (!!(g_fvf_audio_started)) {
    g_fvf_audio_started = '\0';
    if (g_fvf_audio_fill != 0) {
      runtime_b3dc0(g_fvf_audio_handle,g_fvf_audio_selector);
    }
    awayteam_dpmi_int31(&g_fvf_dpmi_regs_a,0x78);
    awayteam_dpmi_int31(&g_fvf_dpmi_regs_b,0x9c);
    awayteam_35979(0x17468,0x534);
    FvdClose();
    if (g_admin_title_param != 0) {
      fvfaudio_17180();
    }
    fvfaudio_16cd8((Menu *)g_fvf_state);
    awayteam_dpmi_int31((Menu *)g_fvf_state,0x298);
    if (g_fvf_state != 0) {
      this_ = (Menu *)fvfaudio_16a48((Menu *)g_fvf_state,0);
      Menu::util_free(this_);
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x178b8, 51 bytes. */
int * fvfaudio_178b8(int param_1)

{
  int *piVar1;
  
  piVar1 = (int *)_ncalloc(param_1 + 4,"fvf","..\\lib\\fvfaudio.cpp",0x360);
  *piVar1 = param_1;
  awayteam_359be((Menu *)(piVar1 + 1),param_1);
  return (int *)(Menu *)(piVar1 + 1);
}

/** @brief (not yet identified)
 *  @note DOS VA 0x178ec, 41 bytes. */
void fvfaudio_178ec(Menu *param_1)

{
  awayteam_dpmi_int31(param_1,param_1[-1].field728_0x354);
  sprite_free(&param_1[-1].field728_0x354,"..\\lib\\fvfaudio.cpp",0x36b);
  return;
}

#define g_fvf_state (*(Menu **)&g_fvf_state)
extern void *fvf_palette_data; /* DOS 0x189779 */
extern int fvf_frame_delay;    /* DOS 0x18978c */

/** Opens a movie, primes the frame queue, and sets the DOS output mode.
 *  @note DOS VA 0x179a0, 1582 bytes.
 */
undefined4 fvf_open(char *filename, FvfVideoParams *params)
{
  int result = 0;
  unsigned int chunk_count = 4;

  g_fvf_audio_started = 0;
  g_fvf_continuing = 0;
  fvf_frame_delay = 0xf;
  g_fvf_audio_state = 99;
  g_fvf_audio_played = 16000;
  *(word *)&g_fvf_audio_low_water = 10000;
  *(word *)&g_fvf_flag_9a = 0;
  *(dword *)&g_fvf_params_ptr = (dword)params;
  g_fvf_paused = 1;
  if ((1 < (*(int *)&params->audio_vol >> 16)) && ((*(int *)&params->audio_vol >> 16) < 0x15)) {
    chunk_count = (unsigned short)params->buffer_chunks;
  }
  Menu *movie = (Menu *)util_alloc_zeroed(0x298,"..\\lib\\fvfaudio.cpp",0x3cb);
  if (movie) {
    movie = (Menu *)fvfaudio_168c4(movie,2,chunk_count);
  }
  g_fvf_state = movie;
  awayteam_359be(movie,0x298);
  if (fvfaudio_16aa8(g_fvf_state,filename) == -1) {
    return 0xffffffff;
  }
  while (movie = g_fvf_state,
         *(unsigned short *)(*(int *)(movie->field350_0x1c8 + 4) + 0x10) == ChunkFree) {
    fvfaudio_16cec(movie);
  }
  *(undefined2 *)(*(int *)&g_fvf_state->field_0x1c4 + 0x10) = 0x8001;
  if (*(int *)&movie->field_0x236 != 0) {
    fvf_frame_delay = (int)(1000000 / (uint)*(uint *)&movie->field_0x236) + 1;
  }
  if (params->frame_delay_override != 0) {
    fvf_frame_delay = (*(int *)&params->option_flags >> 16) + 1;
  }
  if (*(int *)&g_fvf_state->field351_0x1cc != 0x20465646) {
    awayteam_dpmi_int31(g_fvf_state,0x298);
    if (g_fvf_state != 0) {
      movie = (Menu *)fvfaudio_16a48(g_fvf_state,0);
      util_free(movie);
    }
    return 0xfffffff9;
  }
  *(word *)&g_fvf_skip_blit = 0;
  if (params->palette_entries != 0) {
    g_fvf_state->field464_0x249 = (byte)params->palette_entries;
  }
  if (0x1f < g_fvf_state->field464_0x249) {
    g_fvf_state->field_0x248 = (signed char)((int)(0xff - (uint)g_fvf_state->field464_0x249) / 2);
  }
  g_fvf_state_opt = g_fvf_state->field_0x22e;
  // The video setup block takes the full DOS palette address.
  void *palette_data = params->palette_data ? params->palette_data : &g_fvf_default_palette;
  if (g_fvf_state->field464_0x249 != 0) {
    fvf_palette_data = palette_data;
  }
  g_fvf_option_flags = params->option_flags;
  movie = g_fvf_state;
  g_fvf_movie_opt = movie->field_0x230;
  *(word *)&g_fvf_x = params->x;
  *(word *)&g_fvf_y = params->y;
  *(word *)&g_fvf_src_w = *(word *)&movie->field_0x232;
  *(word *)&g_fvf_skip_blit = 0;
  *(word *)&g_fvf_src_h = *(word *)&movie->field_0x234;
  g_fvf_misc_a = movie->field464_0x249;
  g_fvf_misc_b = movie->field_0x248;
  g_fvf_movie_opt = 0;
  if (!(g_fvf_state_opt)) {
    *(byte *)&g_fvf_option_flags |= 2;
  }
  if ((((g_fvf_option_flags & 2) != 0) || (g_fvf_hdr_flags != 0))) {
    g_fvf_aux_enabled = 0;
  }
  else {
    g_fvf_aux_enabled = 1;
  }
  if (g_fvf_hdr_flags == 0) {
    if ((g_fvf_option_flags & 2) != 0) {
      g_fvf_misc_c = 0xbf;
    }
    else {
      short palette_offset = (0xff - (ushort)g_fvf_state->field464_0x249) + (ushort)(byte)g_fvf_state->field_0x248 * -2;
      if (palette_offset < 0) goto release_movie;
      g_fvf_misc_c = (undefined1)palette_offset;
    }
  }
  if (params->audio_vol != 0) {
    g_fvf_audio_state = 0;
  }
  if (g_fvf_option_flags == 1) {
    switch (g_fvf_hdr_height) {
    case 200:
      if (params->x > 159 || params->y > 99) {
        *(word *)&g_fvf_x = 80;
        *(word *)&g_fvf_y = 50;
      }
      break;
    case 400:
      if (params->x > 479 || params->y > 299) {
        *(word *)&g_fvf_x = 240;
        *(word *)&g_fvf_y = 150;
      }
      break;
    case 480:
      if (params->x > 479 || params->y > 379) {
        *(word *)&g_fvf_x = 240;
        *(word *)&g_fvf_y = 180;
      }
      break;
    case 600:
      if (params->x > 639 || params->y > 499) {
        *(word *)&g_fvf_x = 320;
        *(word *)&g_fvf_y = 250;
      }
      break;
    }
  }
  else {
    switch (g_fvf_hdr_height) {
    case 200:
      *(word *)&g_fvf_x = 0;
      *(word *)&g_fvf_y = 0;
      break;
    case 400:
      if (params->x > 319 || params->y > 199) {
        *(word *)&g_fvf_x = 160;
        *(word *)&g_fvf_y = 100;
      }
      break;
    case 480:
      if (params->x > 319 || params->y > 279) {
        *(word *)&g_fvf_x = 160;
        *(word *)&g_fvf_y = 140;
      }
      break;
    case 600:
      if (params->x > 479 || params->y > 399) {
        *(word *)&g_fvf_x = 240;
        *(word *)&g_fvf_y = 200;
      }
      break;
    }
  }
  result = FvdInit((FvfSettings *)&g_fvf_state_opt);
  if ((short)result == 0) {
    if (((g_admin_title_param != 0) && (*(short *)&g_fvf_state->field_0x25a != 0)) && (g_fvf_audio_state == 0)) {
      fvfaudio_17090();
      fvfaudio_1715c();
    }
    g_fvf_frame_count = 0xffffffff;
    awayteam_35934(0x17468,0x534);
    awayteam_359be((Menu *)&g_fvf_dpmi_regs_b,0x9c);
    awayteam_359be((Menu *)&g_fvf_dpmi_regs_a,0x78);
    g_fvf_audio_started = 1;
    g_fvf_start_clock = g_game_clock;
    return result;
  }
  runtime_b30c0();
release_movie:
  fvfaudio_16cd8(g_fvf_state);
  awayteam_dpmi_int31(g_fvf_state,0x298);
  if (g_fvf_state != 0) {
    movie = (Menu *)fvfaudio_16a48(g_fvf_state,0);
    util_free(movie);
  }
  return result;
}
#undef g_fvf_state
#endif
