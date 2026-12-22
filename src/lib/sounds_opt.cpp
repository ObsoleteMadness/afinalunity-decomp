/** @file sounds_opt.cpp
 *  @brief Sample playback control and sound-resource metadata.
 *  @compile optimised
 */

#include "platform.h"
#include "types.h"
#include "dos_audio.h"
// Keep the typed list declarations used by the playback code.
#define NOPROTO_lists_push_front
#define NOPROTO_lists_remove
void *lists_push_front(void *head, void *data);
void *lists_remove(void *head, void *data);
#include "trace.h"
#include <ctype.h>
#include <string.h>

/** Sound volume setting (read by adminmnu_get_dat_102ac4 / shiploop_get_dat_102ac4). Lives in the INI/options data area. [asm] Was Ghidra DAT_00102ac4 (DOS 0x102ac4). */
#define g_sound_volume (DAT_00102ac4)

/** Main screen window record pumped by newwins_run_window_events (boot legal screen, energize effect, ...). [inf] Was Ghidra DAT_0018aa44 (DOS 0x18aa44). */
#define g_main_window (DAT_0018aa44)

/** Playback volume used for the streamed audio resource at start-up (sibling of g_sound_volume 0x102ac4). [inf] Was Ghidra DAT_00102ac0 (DOS 0x102ac0). */
#define g_music_volume (DAT_00102ac0)

/** Data directory prefix prepended to sttng.zip, MISC\ and VOICE\ resource paths. [dec] Was Ghidra DAT_001895f0 (DOS 0x1895f0). */
#define g_data_dir_prefix (DAT_001895f0)

/** Shadow VGA palette, 256 x 3 bytes (0x300). [asm] Was Ghidra DAT_0020f6e8 (DOS 0x20f6e8). */
#define g_palette (DAT_0020f6e8)

/** Master flag: non-zero when the sound driver is up and cues may be scheduled (g_unit_audio_enabled in globals.txt). [asm] Was Ghidra DAT_00189558 (DOS 0x189558). */
#define g_audio_enabled (*(char *)&DAT_00189558)

/** Ambient/background audio enabled flag checked in units_control_audio. [inf] Was Ghidra DAT_00189559 (DOS 0x189559). */
#define g_ambient_audio_enabled (DAT_00189559)

/** Sound card IRQ from the INI, passed to the FVF audio. [inf] Was Ghidra DAT_00102ab4 (DOS 0x102ab4). */
#define g_audio_irq (DAT_00102ab4)

/** Sound card DMA channel from the INI, passed to the FVF audio. [inf] Was Ghidra DAT_00102ab0 (DOS 0x102ab0). */
#define g_audio_dma (DAT_00102ab0)

/** Sound card base port from the INI, passed to the FVF audio. [inf] Was Ghidra DAT_00102aac (DOS 0x102aac). */
#define g_audio_port (DAT_00102aac)

/** Set to 1 by adminmnu_handle_panel_click once the click was consumed. [inf] Was Ghidra DAT_0018955a (DOS 0x18955a). */
#define g_admin_click_handled (DAT_0018955a)

/** Word whose high byte (at +2) selects the title screen variant. [inf] Was Ghidra DAT_00189554 (DOS 0x189554). */
#define g_admin_title_param (DAT_00189554)

/** File/driver handle used by runtime_b3dc0 (read) for sound samples. [inf] Was Ghidra DAT_0018ef10 (DOS 0x18ef10). */
#define g_sound_driver_handle (DAT_0018ef10)

/** First ambient/music sample pointer compared in sound_free_sample. [inf] Was Ghidra DAT_0018ee98 (DOS 0x18ee98). */
#define g_ambient_sample_a (DAT_0018ee98)

/** Second ambient/music sample pointer. [inf] Was Ghidra DAT_0018ee9c (DOS 0x18ee9c). */
#define g_ambient_sample_b (DAT_0018ee9c)

/** Per-slot sample pointer (dword array indexed by slot). [inf] Was Ghidra DAT_0020ef14 (DOS 0x20ef14). */
#define g_sound_slot_samples (DAT_0020ef14)

/** Stack of free sound slot numbers (bytes). [inf] Was Ghidra DAT_0020ef24 (DOS 0x20ef24). */
#define g_sound_free_slots (DAT_0020ef24)

/** Number of entries on g_sound_free_slots. [inf] Was Ghidra DAT_0020ef28 (DOS 0x20ef28). */
#define g_sound_free_count (DAT_0020ef28)

/** Byte just below g_sound_free_slots; indexed by g_sound_free_count to read the top slot. [inf] Was Ghidra DAT_0020ef20 (DOS 0x20ef20). */
#define g_sound_free_stack_top (DAT_0020ef20)

/** Volume applied to newly played samples. [inf] Was Ghidra DAT_00102f84 (DOS 0x102f84). */
#define g_sound_default_volume (DAT_00102f84)

/** Sound driver flag byte, passed to awayteam_359be. [inf] Was Ghidra DAT_0018eea3 (DOS 0x18eea3). */
#define g_sound_flag_a3 (DAT_0018eea3)

/** Sound driver flag byte cleared by sounds_init/21ee8/2378c. [inf] Was Ghidra DAT_0018eea1 (DOS 0x18eea1). */
#define g_sound_flag_a1 (DAT_0018eea1)

/** Sound driver command byte. [inf] Was Ghidra DAT_0018eea0 (DOS 0x18eea0). */
#define g_sound_driver_cmd (DAT_0018eea0)

/** Sound driver info block filled by runtime_b6b9f. [inf] Was Ghidra DAT_0018eea4 (DOS 0x18eea4). */
#define g_sound_driver_info (DAT_0018eea4)

/** Copy of g_sound_driver_handle kept by sounds_init. [inf] Was Ghidra DAT_0020ef34 (DOS 0x20ef34). */
#define g_sound_driver_handle_copy (DAT_0020ef34)

/** Chunk size word from the driver. [inf] Was Ghidra DAT_0020ef30 (DOS 0x20ef30). */
#define g_sound_chunk_size (DAT_0020ef30)

/** Sound driver/card id (8 and above = streaming-capable). [inf] Was Ghidra DAT_0018eec8 (DOS 0x18eec8). */
#define g_sound_driver_id (DAT_0018eec8)

/** 0x100-byte buffer filled with silence. [inf] Was Ghidra DAT_0020f2d8 (DOS 0x20f2d8). */
#define g_sound_silence_buf (DAT_0020f2d8)

/** Set to 1 while the driver is busy. [inf] Was Ghidra DAT_00102f80 (DOS 0x102f80). */
#define g_sound_busy (DAT_00102f80)

/** File offset of the ambient track. [inf] Was Ghidra DAT_0018ee8c (DOS 0x18ee8c). */
#define g_ambient_file_offset (DAT_0018ee8c)

/** Volume of the ambient track. [inf] Was Ghidra DAT_0018ee90 (DOS 0x18ee90). */
#define g_ambient_volume (DAT_0018ee90)

/** Non-zero when no sound driver is available. [inf] Was Ghidra DAT_0018eecc (DOS 0x18eecc). */
#define g_sound_unavailable (DAT_0018eecc)

/** Ambient track name buffer. [inf] Was Ghidra DAT_0018ee7c (DOS 0x18ee7c). */
#define g_ambient_name (DAT_0018ee7c)

/** Ambient track flag dword (top byte used). [inf] Was Ghidra DAT_0018ee87 (DOS 0x18ee87). */
#define g_ambient_flags (DAT_0018ee87)

/** Array of DosDriverRequest records, stride 0x74, one per slot. [dec] Was Ghidra DAT_0020ef38 (DOS 0x20ef38). */
#define g_sound_requests (DAT_0020ef38)

/** DOS driver buffers, 0x20000 bytes per slot. [dec] Was Ghidra DAT_0018ef14 (DOS 0x18ef14). */
#define g_sound_driver_buffers (DAT_0018ef14)

/** Field at offset 0x4 of the g_sound_requests records (indexed per slot, stride 0x74). [inf] Was Ghidra DAT_0020ef3c (DOS 0x20ef3c). */
#define g_sound_req_04 (DAT_0020ef3c)

/** Field at offset 0xc of the g_sound_requests records (indexed per slot, stride 0x74). [inf] Was Ghidra DAT_0020ef44 (DOS 0x20ef44). */
#define g_sound_req_0c (DAT_0020ef44)

/** Field at offset 0x10 of the g_sound_requests records (indexed per slot, stride 0x74). [inf] Was Ghidra DAT_0020ef48 (DOS 0x20ef48). */
#define g_sound_req_10 (DAT_0020ef48)

/** Field at offset 0x14 of the g_sound_requests records (indexed per slot, stride 0x74). [inf] Was Ghidra DAT_0020ef4c (DOS 0x20ef4c). */
#define g_sound_req_14 (DAT_0020ef4c)

/** Field at offset 0x18 of the g_sound_requests records (indexed per slot, stride 0x74). [inf] Was Ghidra DAT_0020ef50 (DOS 0x20ef50). */
#define g_sound_req_18 (DAT_0020ef50)

/** Field at offset 0x1c of the g_sound_requests records (indexed per slot, stride 0x74). [inf] Was Ghidra DAT_0020ef54 (DOS 0x20ef54). */
#define g_sound_req_1c (DAT_0020ef54)

/** Field at offset 0x20 of the g_sound_requests records (indexed per slot, stride 0x74). [inf] Was Ghidra DAT_0020ef58 (DOS 0x20ef58). */
#define g_sound_req_20 (DAT_0020ef58)

/** Field at offset 0x24 of the g_sound_requests records (indexed per slot, stride 0x74). [inf] Was Ghidra DAT_0020ef5c (DOS 0x20ef5c). */
#define g_sound_req_24 (DAT_0020ef5c)

/** Field at offset 0x28 of the g_sound_requests records (indexed per slot, stride 0x74). [inf] Was Ghidra DAT_0020ef60 (DOS 0x20ef60). */
#define g_sound_req_28 (DAT_0020ef60)

/** Field at offset 0x29 of the g_sound_requests records (indexed per slot, stride 0x74). [inf] Was Ghidra DAT_0020ef61 (DOS 0x20ef61). */
#define g_sound_req_29 (DAT_0020ef61)

/** Field at offset 0x40 of the g_sound_requests records (indexed per slot, stride 0x74). [inf] Was Ghidra DAT_0020ef78 (DOS 0x20ef78). */
#define g_sound_req_40 (DAT_0020ef78)

/** Field at offset 0x44 of the g_sound_requests records (indexed per slot, stride 0x74). [inf] Was Ghidra DAT_0020ef7c (DOS 0x20ef7c). */
#define g_sound_req_44 (DAT_0020ef7c)

/** Field at offset 0x6c of the g_sound_requests records (indexed per slot, stride 0x74). [inf] Was Ghidra DAT_0020efa4 (DOS 0x20efa4). */
#define g_sound_req_6c (DAT_0020efa4)

/** Field at offset 0x74 of the g_sound_requests records (indexed per slot, stride 0x74). [inf] Was Ghidra DAT_0020efac (DOS 0x20efac). */
#define g_sound_req_74 (DAT_0020efac)

/** Field at offset 0x78 of the g_sound_requests records (indexed per slot, stride 0x74). [inf] Was Ghidra DAT_0020efb0 (DOS 0x20efb0). */
#define g_sound_req_78 (DAT_0020efb0)

/** Field at offset 0x8c of the g_sound_requests records (indexed per slot, stride 0x74). [inf] Was Ghidra DAT_0020efc4 (DOS 0x20efc4). */
#define g_sound_req_8c (DAT_0020efc4)

/** Field at offset 0xe0 of the g_sound_requests records (indexed per slot, stride 0x74). [inf] Was Ghidra DAT_0020f018 (DOS 0x20f018). */
#define g_sound_req_e0 (DAT_0020f018)

/** Flag checked by sounds_service. [inf] Was Ghidra DAT_0018ee74 (DOS 0x18ee74). */
#define g_sound_confused (DAT_0018ee74)

/** Driver callback function pointer. [inf] Was Ghidra DAT_0020ef2c (DOS 0x20ef2c). */
#define g_sound_driver_callback (DAT_0020ef2c)

/** Cleared by sounds_237d8/set_channel_mode. [inf] Was Ghidra DAT_0020f3dc (DOS 0x20f3dc). */
#define g_sound_mode_reset (DAT_0020f3dc)

/** Counter incremented per channel mode change (A). [inf] Was Ghidra DAT_0020f3e0 (DOS 0x20f3e0). */
#define g_sound_mode_count_a (DAT_0020f3e0)

/** Counter incremented per channel mode change (B). [inf] Was Ghidra DAT_0020f3e4 (DOS 0x20f3e4). */
#define g_sound_mode_count_b (DAT_0020f3e4)

/** Channel state table. [inf] Was Ghidra DAT_0020f3e8 (DOS 0x20f3e8). */
#define g_sound_channel_table (DAT_0020f3e8)

/** Non-zero when channel switching is enabled. [inf] Was Ghidra DAT_00151358 (DOS 0x151358). */
#define g_sound_channel_enabled (DAT_00151358)

/** Current channel mode (1 = first mode). [inf] Was Ghidra DAT_0015135c (DOS 0x15135c). */
#define g_sound_channel_mode (DAT_0015135c)

/** Table of 4-byte codes matched by sounds_play_cue_blocking. [inf] Was Ghidra DAT_00102f88 (DOS 0x102f88). */
#define g_sound_futility_codes (DAT_00102f88)

class Menu;

/** @brief Sample format flags from a file extension: 1 ADPCM (last letter c), 2 .mac / 6 .vac voice.
 *  @note [asm] DOS VA 0x21c8c, 100 bytes. Mac 0x100000. */
byte sounds_format_of_name(char *name)
{
    byte flags = 0;
    int last = strlen(name) - 1;
    int first = last - 2;

    if (tolower((signed char)name[last]) == 0x63)
        flags = 1;
    if (tolower((signed char)name[first]) == 0x6d)
        flags |= 2;
    if (tolower((signed char)name[first]) == 0x76)
        flags |= 6;
    return flags;
}


/** PCM conversion parameters stored in the sample's scratch header. */
struct SampleDecoderState {
    int reserved;
    int rate;
    short codec;
    short flags;
    short sample_bits;
    short padding;
};

/** DOS playback record shared by resident samples and streaming resources. */
struct DosSample {
    int slot;
    SampleDecoderState decode;
    SampleDecoderState decode_copy;
    SampleDecoderState loop_decode;
    SampleDecoderState loop_decode_copy;
    int resource;
    int length;
    int buffered;
    dword fileOffset;
    dword volume;
    dword format;
    char state;             /**< SampleState */
    char reserved5d[3];
    int initialLength;
    int remaining;
    int position;
    int reserved6c;
    void *buffer_start;
    void *buffer;
    char filename[16];
};

typedef char CheckDosSampleSize[sizeof(DosSample) == 0x88 ? 1 : -1];

enum SampleState {
    Ready = 1, Playing = 2, Queued = 3,
    StreamReady = 4, StreamPlaying = 5, StreamQueued = 6,
    Direct = 7
};

static const char soundSource[] = "..\\lib\\sounds.cpp";

#if defined(PLATFORM_DOS)

extern byte DAT_00189558;
extern dword DAT_0018ef10;
extern dword DAT_0018ee98, DAT_0018ee9c;
extern dword DAT_0020ef14;
extern byte DAT_0020ef24;
extern dword DAT_0020ef28;
extern dword DAT_0020ef50, DAT_0020efc4, DAT_0020f018;
extern byte DAT_0020efa4;
extern dword DAT_00102f84;
extern dword g_playing_samples;

void resmgr_2170f(undefined4 resource, undefined4 offset, undefined4 origin);
void resmgr_2173a(undefined4 resource);
void sprite_free(void *storage, const char *file, int line);
int awayteam_dpmi_int31(Menu *memory, unsigned size);
void sounds_service(void);
void sounds_tried_stop_null(Menu *sample);

/** One buffer request to the HMI driver; two per playback slot, submitted alternately. */
struct SoundRequest {
    char __far *data;       /**< +0x00 offset and selector; 0 = the buffer is free */
    short pad_06;
    int length;             /**< +0x08 */
    int repeat_count;       /**< +0x0c: -1 loops */
    int channels;           /**< +0x10: 2 left+right voice, 3 plain [inf] */
    int volume;             /**< +0x14 */
    int handle;             /**< +0x18: sample slot, -1 when not in use */
    void __far *callback;   /**< +0x1c */
    short pad_22;
    int field_24;
    unsigned char mode;     /**< +0x28 */
    unsigned char control;  /**< +0x29: 1 volume valid, 0x40 loop */
    char pad_2a[0x16];
    int field_40;
    int field_44;
    char pad_48[0x24];
    int idle;               /**< +0x6c: 1 when the stream has no more data */
    int pad_70;
};
typedef char CheckSoundRequestSize[sizeof(SoundRequest) == 0x74 ? 1 : -1];

/** List node of g_playing_samples. */
struct SoundNode { DosSample *sample; SoundNode *prev; SoundNode *next; };
#define g_ambient_sample (*(DosSample **)&DAT_0018ee94)
#define g_requests ((SoundRequest (*)[2])&g_sound_requests)

/** Code between 0x234ec and its (identical) end label: the region sounds_lock_streamer locks. [asm] */
extern char DAT_000234ec[], LAB_000234ec[];
#define g_code_234ec (DAT_000234ec)
#define g_code_234ec_end (LAB_000234ec)
extern dword DAT_0020ef38;
extern byte DAT_0020f3d8;
extern char DAT_00023788[];
extern byte DAT_0018eea2;

/** A speech cue: id and file name. */
struct SoundCue { int id; char *name; };

static int &driverSampleAt(int slot)
{
    return ((int *)&g_sound_slot_samples)[slot];
}

/* The driver has two work records per playback slot. Their stride is 0xe8. */
static void releaseSlot(int slot)
{
    runtime_b3dc0(g_sound_driver_handle, driverSampleAt(slot));
    unsigned offset = slot * 0xe8;
    *(int *)((byte *)&g_sound_req_18 + offset) = -1;
    *(int *)((byte *)&g_sound_req_6c + offset) = 1;
    *(int *)((byte *)&g_sound_req_8c + offset) = -1;
    *(int *)((byte *)&g_sound_req_e0 + offset) = 1;
    (&g_sound_free_slots)[g_sound_free_count++] = (byte)slot;
    driverSampleAt(slot) = -1;
}

/** @brief Stops a sample, returns its driver slot, closes its resource and frees it.
 *  @note [asm] DOS VA 0x221b8, 370 bytes. */
void sound_free_sample(Menu *handle)
{
    DosSample *sample;

    if (g_audio_enabled == (char)0)
        return;
    if (handle == 0) {
        mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Tried to unload null sound ptr.\n", "..\\lib\\sounds.cpp", 0x285);
        return;
    }
    sample = (DosSample *)handle;
    if ((dword)sample == g_ambient_sample_a)
        g_ambient_sample_a = 0;
    else if ((dword)sample == g_ambient_sample_b)
        g_ambient_sample_b = 0;
    if (sample->state == (char)Direct) {
        runtime_b3dc0(g_sound_driver_handle, sample->slot);
        awayteam_dpmi_int31((Menu *)sample, sample->length + 0xfc);
    } else if (sample->slot != -1) {
        runtime_b3dc0(g_sound_driver_handle, ((int *)&g_sound_slot_samples)[sample->slot]);
        g_requests[sample->slot][0].handle = -1;
        g_requests[sample->slot][0].idle = 1;
        g_requests[sample->slot][1].handle = -1;
        g_requests[sample->slot][1].idle = 1;
        (&g_sound_free_slots)[g_sound_free_count++] = sample->slot;
        ((int *)&g_sound_slot_samples)[sample->slot] = -1;
    }
    g_playing_samples = (dword)lists_remove((void *)g_playing_samples, sample);
    if (sample->resource != -1)
        resmgr_2173a(sample->resource);
    sprite_free(sample, "..\\lib\\sounds.cpp", 0x2ad);
}

/** [asm] DOS 0x2232c, [dec] Mac 0x1007a0. Name stored in the sample record. */
int sounds_2232c(Menu *sample)
{
#if defined(PLATFORM_MAC)
    return (int)sample + 0x8c;
#else
    return (int)sample + 0x78;
#endif
}

/** @brief Starts a loaded sample from its beginning at the given volume (queued for the mixer, or directly for a wavetable sample).
 *  @note [asm] DOS VA 0x22350, 289 bytes. */
void sounds_play_sample(uint *handle, uint volume)
{
    DosSample *sample;

    if (g_audio_enabled == (char)0)
        return;
    if (handle == 0) {
        mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Tried to play null sound ptr.\n", "..\\lib\\sounds.cpp", 0x2c5);
        return;
    }
    sample = (DosSample *)handle;
    sample->volume = volume;
    switch (sample->state) {
    case Playing:
        sounds_tried_stop_null((Menu *)handle);
        sample->state = Ready;
    case Ready:
        sample->position = 0;
        {
            int left = sample->length;
            if (left != sample->initialLength)
                left = 0;
            sample->remaining = left;
        }
        sample->state = Queued;
        g_playing_samples = (dword)lists_push_front((void *)g_playing_samples, handle);
        break;
    case StreamPlaying:
        sounds_tried_stop_null((Menu *)handle);
        sample->state = StreamReady;
    case StreamReady:
        sample->position = 0;
        {
            int left = sample->length;
            if (left != sample->initialLength)
                left = 0;
            sample->remaining = left;
        }
        sample->state = StreamQueued;
        g_playing_samples = (dword)lists_push_front((void *)g_playing_samples, handle);
        break;
    case Direct:
        sample->slot = runtime_b37ac(g_sound_driver_handle, (void __far *)(sample + 1));
        break;
    }
    if (sample->resource != -1)
        resmgr_2170f(sample->resource, sample->fileOffset, 0);
    sounds_service();
}

/** @brief Stops a sample, returns its driver slot and leaves it ready to play again.
 *  @note [asm] DOS VA 0x22474, 321 bytes. */
void sounds_tried_stop_null(Menu *handle)
{
    DosSample *sample = (DosSample *)handle;

    if (g_audio_enabled == (char)0)
        return;
    if (sample == 0) {
        mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Tried to stop a NULL sound ptr.\n", "..\\lib\\sounds.cpp", 0x30e);
        return;
    }
    if (sample->state == (char)Direct) {
        runtime_b3dc0(g_sound_driver_handle, sample->slot);
        sample->slot = -1;
    } else {
        if (sample->slot != -1) {
            runtime_b3dc0(g_sound_driver_handle, ((int *)&g_sound_slot_samples)[sample->slot]);
            g_requests[sample->slot][0].handle = -1;
            g_requests[sample->slot][0].idle = 1;
            g_requests[sample->slot][1].handle = -1;
            g_requests[sample->slot][1].idle = 1;
            (&g_sound_free_slots)[g_sound_free_count++] = sample->slot;
            ((int *)&g_sound_slot_samples)[sample->slot] = -1;
            sample->slot = -1;
        }
        switch (sample->state) {
        case Ready: case Playing: case Queued:
            sample->state = Ready;
            break;
        case StreamReady: case StreamPlaying: case StreamQueued:
            sample->state = StreamReady;
            break;
        }
    }
    g_playing_samples = (dword)lists_remove((void *)g_playing_samples, sample);
}

/** @brief Whether a sample is still playing; a sample whose data has run out is stopped (and still reported as playing once).
 *  @note [asm] DOS VA 0x225b8, 194 bytes. */
char sound_is_playing(int *handle)
{
    DosSample *sample;
    char playing;

    if (g_audio_enabled == (char)0 || handle == 0)
        return 0;
    sample = (DosSample *)handle;
    playing = 0;
    if (sample->state == (char)Direct) {
        playing = runtime_b6c6f(g_sound_driver_handle, sample->slot) == 0;
    } else if (sample->slot != -1) {
        playing = runtime_b6c6f(g_sound_driver_handle, ((int *)&g_sound_slot_samples)[sample->slot]) == 0;
        if (playing && sample->state == (char)Playing) {
            int position = runtime_b5167(g_sound_driver_handle, ((int *)&g_sound_slot_samples)[sample->slot]);
            if (position >= ((sample->format & 1) ? sample->length * 4 : sample->length))
                sounds_tried_stop_null((Menu *)sample);
        }
    }
    return playing;
}

/** @brief Sets a sample's volume (capped at 0xffff), or the default volume when no sample is given.
 *  @note [asm] DOS VA 0x226b0, 86 bytes. */
void sound_set_volume(int *handle, uint volume)
{
    DosSample *sample;
    int id;

    if (g_audio_enabled == (char)0)
        return;
    if (volume > 0xffff)
        volume = 0xffff;
    if (handle == 0) {
        g_sound_default_volume = volume;
        return;
    }
    sample = (DosSample *)handle;
    if (sample->state == (char)Direct) {
        id = sample->slot;
    }
    else {
        if (sample->slot == -1)
            return;
        id = ((int *)&g_sound_slot_samples)[sample->slot];
    }
    runtime_b5231(g_sound_driver_handle, id, volume);
}

#endif

// Preserve calls to separately compiled helpers in the original layout.
#pragma inline_depth(0)

#define NOPROTO_sounds_start_stream
#define NOPROTO_sounds_fill_playback_buffer
#define NOPROTO_sounds_2267c
#define NOPROTO_sounds_22698
#define NOPROTO_sounds_22e50
#define NOPROTO_sounds_2379c
#define NOPROTO_sounds_lock_streamer
#define NOPROTO_sounds_unlock_streamer
#define NOPROTO_sounds_init
#define NOPROTO_sounds_shutdown
#define NOPROTO_sound_load_sample
#define NOPROTO_sounds_enable_ambient
#define NOPROTO_sounds_service
#define NOPROTO_sounds_stream_callback
#define NOPROTO_sounds_lock_timer
#define NOPROTO_sounds_unlock_timer
#define NOPROTO_sounds_2378c
#define NOPROTO_sounds_237d8
#define NOPROTO_sounds_fade_step
#define NOPROTO_sounds_play_sprite_sound

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
int runtime_b5577(...);
void sounds_2267c(void);
void sounds_22698(void);
bool sounds_22e50(void);
void sounds_2379c(void);

int runtime_b2860(...);
int runtime_b37ac(...);
int runtime_b3dc0(...);
int runtime_b3e6d(...);
int runtime_b5167(...);
int runtime_b5231(...);
int runtime_b5a2d(...);
int runtime_b5bd7(...);
int runtime_b5d81(...);
int runtime_b5ded(...);
int runtime_b5e19(...);
int runtime_b66d2(...);
int runtime_b6b9f(...);
int runtime_b6c6f(...);
void sounds_lock_streamer(void);
void sounds_unlock_streamer(void);
undefined4 sounds_init(void);
void sounds_shutdown(void);
undefined4 * sound_load_sample(char *param_1,char param_2,char param_3);
void sounds_enable_ambient(char enable);
extern char ambient_track_name[]; /* DOS 0x18ee7c */
extern char ambient_track_repeat; /* DOS 0x18ee8a */
void sounds_service(void);
void __far __cdecl sounds_stream_callback(unsigned driver,unsigned reason,int sample);
void sounds_start_stream(DosSample *sample,char state);
undefined4 sounds_fill_playback_buffer(Menu *handle);
void sounds_lock_timer(void);
void sounds_unlock_timer(void);
void sounds_2378c(void);
void sounds_237d8(void);
undefined4 sounds_fade_step(void);
SpriteSound * sounds_play_sprite_sound(int param_1,int param_2,char *param_3);

/** @brief Locks the streaming code and data (0x18eea3-0x20f3d8) in physical memory for the interrupt handler.
 *  @note [asm] DOS VA 0x21c24, 49 bytes. */
void sounds_lock_streamer(void)
{
  awayteam_35934(g_code_234ec, g_code_234ec_end - g_code_234ec);
  awayteam_359be(&g_sound_flag_a3, (char *)&DAT_0020f3d8 - (char *)&g_sound_flag_a3);
}

extern undefined4 _FUN_0020ef2c;

/** @brief Undoes sounds_lock_streamer.
 *  @note [asm] DOS VA 0x21c58, 49 bytes. */
void sounds_unlock_streamer(void)
{
  awayteam_35979(g_code_234ec, g_code_234ec_end - g_code_234ec);
  awayteam_dpmi_int31(&g_sound_flag_a3, (char *)&DAT_0020f3d8 - (char *)&g_sound_flag_a3);
}

/** HMI SOS digital driver settings (_SOS_DIGI_INIT_DRIVER). */
struct SosDigiInit {
  int buffer_size;
  void __far *buffer;
  short pad_0a;
  int allocate_buffer;
  int sample_rate;
  int param;
  int linear_buffer;
  void __far *fill_handler;       /**< +0x1c */
  short pad_22;
  void __far *driver_code;        /**< +0x24 */
  short pad_2a;
  int size_2c;
  int size_30;
  void __far *driver_data;        /**< +0x34 */
  short pad_3a;
  int size_3c;
  int size_40;
  int field_44;
  int field_48;
};
/** HMI SOS card settings (_SOS_DIGI_HARDWARE). */
struct SosHardware { int port; int irq; int dma; int param; };

/** @brief Starts the HMI digital driver configured in SOUND.CFG at 22050 Hz and marks the four sample slots free.
 *  The driver file is looked for in the install directory, then in the data directory.
 *  @return 0, or -1 without a sound card.
 *  @note [asm] DOS VA 0x21cf0, 501 bytes. */
undefined4 sounds_init(void)
{
  SosDigiInit init;
  SosHardware hardware;
  int error;
  int i;

  sounds_lock_timer();
  g_sound_flag_a1 = 0;
  awayteam_set_dat_15955c(sounds_2378c);
  if (!g_admin_title_param) {
    *(char *)&DAT_00189558 = 0;
    *(char *)&DAT_00189559 = 0;
    g_admin_click_handled = 0;
    return -1;
  }
  sounds_lock_streamer();
  hardware.port = *(int *)&g_audio_port;
  init.buffer_size = 0x1000;
  init.buffer = 0;
  init.allocate_buffer = 1;
  init.sample_rate = 0x5622;
  hardware.irq = *(int *)&g_audio_dma;
  hardware.dma = *(int *)&g_audio_irq;
  init.fill_handler = 0;
  init.driver_code = 0;
  init.driver_data = 0;
  init.field_44 = 0;
  runtime_b5d81((char __far *)&g_install_path,0);
  error = runtime_b5e19(g_admin_title_param,(SosHardware __far *)&hardware,(SosDigiInit __far *)&init,(int __far *)&g_sound_driver_handle);
  if (error != 0) {
    runtime_b5ded();
    runtime_b5d81((char __far *)&g_data_dir_prefix,0);
    error = runtime_b5e19(g_admin_title_param,(SosHardware __far *)&hardware,(SosDigiInit __far *)&init,(int __far *)&g_sound_driver_handle);
    if (error != 0) {
      sttng_fatal_error(4,"sosDIGIInitDriver",error);
    }
  }
  g_sound_driver_handle_copy = g_sound_driver_handle;
  if (runtime_b6b9f(g_sound_driver_handle,(void __far *)&g_sound_driver_info) != 0) {
    return -1;
  }
  runtime_b5a2d();
  g_sound_flag_a1 = 1;
  *(void __far **)&_FUN_0020ef2c = init.fill_handler;
  for (i = 0; i < 4; i++) {
    ((char *)&g_sound_free_slots)[i] = i;
    ((int *)&g_sound_slot_samples)[i] = -1;
  }
  g_sound_free_count = 4;
  if (g_sound_driver_id == 8) {
    memset(&g_sound_silence_buf,0x80,0x100);
  }
  else {
    memset(&g_sound_silence_buf,0,0x100);
  }
  return 0;
}


/** @brief Stops the sound driver and unlocks its memory.
 *  @note [asm] DOS VA 0x21ee8, 107 bytes. */
void sounds_shutdown(void)
{
  int error;

  awayteam_set_dat_15955c(0);
  sounds_unlock_timer();
  if (g_sound_flag_a1 && g_admin_title_param != 0) {
    runtime_b5bd7();
    error = runtime_b66d2(g_sound_driver_handle,1,1);
    if (error != 0)
      sttng_fatal_error(4,"sosDIGIUnInitDriver",error);
    if (error != 0)
      sttng_fatal_error(4,"sosDIGIUnInitSystem",error);
    sounds_unlock_streamer();
  }
}

void *_ncalloc(size_t size, const char *tag, const char *file, int line);

/** Conversion state and resource fields for loading a DOS sample. */
struct SampleLoadFrame {
    SampleDecoderState state;
    SampleDecoderState initial_state;  /**< Alternate decoder scratch immediately follows the active state. */
    size_t decoded_bytes;
    int format;
    int resource;
    void *encoded;
};

/** Load a DOS sample and expand compressed PCM when the caller requests it.
 *  @note DOS VA 0x21f54, 610 bytes. */
undefined4 *sound_load_sample(char *filename, char decode_compressed, char stream)
{
    SampleLoadFrame frame;

    if (g_audio_enabled == (char)0)
        return 0;

    frame.resource = resmgr_21699(filename, &frame.decoded_bytes);
    if (frame.resource < 0)
        return 0;

    frame.format = (signed char)sounds_format_of_name(filename);
    DosSample *sample;
    if (decode_compressed && (frame.format & 1)) {
        sample = (DosSample *)_ncalloc(frame.decoded_bytes * 4 + sizeof(DosSample), filename, soundSource, 0x231);
        if (!sample)
            return 0;
        sample->buffer = sample + 1;
        frame.encoded = _ncalloc(frame.decoded_bytes, "tmp", soundSource, 0x236);
        if (!frame.encoded) {
            sprite_free(sample, soundSource, 0x238);
            return 0;
        }
        resmgr_216d2(frame.resource, frame.encoded, frame.decoded_bytes);
        int output_bits = g_sound_driver_id;
        frame.state.flags = 0;
        frame.decoded_bytes <<= 2;
        frame.state.reserved = 0;
        frame.state.padding = 0;
        frame.state.codec = 7;
        frame.state.sample_bits = output_bits == 8 ? output_bits : 16;
        if (frame.format & 2) {
            awayteam_35b38(frame.encoded, sample->buffer, frame.decoded_bytes, &frame.state);
        }
        else {
            frame.initial_state = frame.state;
            awayteam_35e15(frame.encoded, sample->buffer, frame.decoded_bytes, &frame.state);
        }
        sprite_free(frame.encoded, soundSource, 0x250);
    }
    else {
        sample = (DosSample *)_ncalloc(frame.decoded_bytes + sizeof(DosSample), filename, soundSource, 0x256);
        if (!sample)
            return 0;
        sample->buffer = sample + 1;
        resmgr_216d2(frame.resource, sample + 1, frame.decoded_bytes);
    }
    resmgr_2173a(frame.resource);
    sample->slot = -1;
    sample->resource = -1;
    sample->format = frame.format;
    sample->buffered = 0;
    sample->fileOffset = 0;
    sample->length = frame.decoded_bytes;
    sample->state = stream ? StreamReady : Ready;
    if (sample->format & 4) {
        sample->volume = (int)g_sound_volume >> 1;
    }
    else {
        sample->volume = g_sound_volume;
    }
    sample->position = 0;
    sample->initialLength = frame.decoded_bytes;
    sample->remaining = frame.decoded_bytes;
    char *sample_name = sample->filename;
    sample->buffer_start = sample->buffer;
    strcpy(sample_name, filename);
    return (undefined4 *)sample;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x2267c, 27 bytes. */
void sounds_2267c(void)

{
  g_sound_busy = 1;
  g_sound_default_volume = 0x7fff;
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x22698, 25 bytes. */
void sounds_22698(void)

{
  g_sound_busy = 0;
  g_sound_default_volume = 0x7fff;
  return;
}

/** @brief Opens a resource for streamed playback (32 KB buffer), queues it and starts it.
 *  @param position the sample's place in the resource (0 = plain, otherwise a stream inside a larger file); its low byte selects the stream states.
 *  @return the sample record, or 0.
 *  @note [asm] DOS VA 0x22708, 285 bytes. */
undefined4 *sound_open_stream(undefined4 cue,char *name,undefined4 streamed,undefined4 loop_offset,undefined4 volume)
{
  DosSample *sample;
  int resource;
  int size;
  int length;

  if (g_audio_enabled == (char)0)
    return 0;
  resource = resmgr_21699(name,&length);
  if (resource < 0)
    return 0;
  size = length < 0x8000 ? length : 0x8000;
  size += sizeof(DosSample);
  sample = (DosSample *)_ncalloc(size,name,"..\\lib\\sounds.cpp",0x3a5);
  if (sample != 0) {
    sample->slot = -1;
    sample->resource = resource;
    sample->buffered = 0;
    sample->length = length;
    sample->state = (char)streamed ? StreamQueued : Queued;
    sample->format = (signed char)sounds_format_of_name(name);
    sample->position = 0;
    sample->remaining = 0;
    sample->initialLength = size - sizeof(DosSample);
    sample->volume = volume;
    sample->buffer = sample + 1;
    sample->buffer_start = sample + 1;
    strcpy(sample->filename,name);
    sample->fileOffset = loop_offset;
    g_playing_samples = (dword)lists_push_front((void *)g_playing_samples,sample);
    sounds_service();
  }
  return (undefined4 *)sample;
}

/** Driver request for a resident sample or one half of a streamed sample slot. */
struct DosDriverRequest {
    void *buffer;
    unsigned short selector;
    short reserved06;
    int samples;
    int repeat_count;
    int channels;
    int volume;
    union {
        int playback_rate;
        int stream_slot;
    } playback;
    int pan;
    short flags;
    short reserved22;
    int reserved24;
    byte mode;
    byte control;
    char reserved2a[0x42];
    int end_of_sample;
    int reserved70;
};

typedef char CheckDosDriverRequestSize[sizeof(DosDriverRequest) == 0x74 ? 1 : -1];

extern char ambient_track_name[]; /* DOS 0x18ee7c */
extern char ambient_track_repeat; /* DOS 0x18ee8a */

/** Loads the ambient track into memory or starts streaming its resource.
 *  @note DOS VA 0x22828, 1212 bytes.
 */
void sounds_load_ambient_track(char *filename, char repeat, int file_offset, int volume)
{
    size_t file_size;
    int format;
    int resident_size;
    void *encoded;
    int resource;
    int decoded_size;

    if (runtime_b2860(ambient_track_name,filename) == 0 && sounds_22e50())
        return;

    strcpy(ambient_track_name, filename);
    ambient_track_repeat = repeat;
    g_ambient_file_offset = file_offset;
    g_ambient_volume = volume;
    if (!*filename || !g_ambient_audio_enabled || g_audio_enabled == (char)0)
        return;

    if (DAT_0018ee94) {
        sound_free_sample(DAT_0018ee94);
        DAT_0018ee94 = 0;
    }
    resource = resmgr_21699(filename, &file_size);
    if (resource < 0)
        return;

    format = (signed char)sounds_format_of_name(filename);
    decoded_size = (int)file_size * ((format & 1) ? 4 : 1);
    if (decoded_size > 0x510e0) {
        int streaming_size = (int)file_size;
        if (streaming_size >= 0x10000)
            streaming_size = 0x10000;
        streaming_size += sizeof(DosSample);
        DosSample *sample = (DosSample *)_ncalloc(streaming_size, filename, soundSource, 0x3f6);
        if (!sample)
            return;

        sample->slot = -1;
        sample->resource = resource;
        sample->length = file_size;
        sample->buffered = 0;
        sample->state = repeat ? StreamQueued : Queued;
        int stream_format = (signed char)sounds_format_of_name(filename);
        int scaled_volume = volume * g_music_volume;
        sample->format = stream_format;
        sample->position = 0;
        sample->remaining = 0;
        sample->initialLength = streaming_size - sizeof(DosSample);
        sample->volume = scaled_volume / 0x7fff;
        sample->buffer = sample + 1;
        char *sample_name = sample->filename;
        sample->buffer_start = sample + 1;
        strcpy(sample_name, filename);
        sample->fileOffset = file_offset;
        g_playing_samples = (undefined4)lists_push_front((Menu *)g_playing_samples, sample);
        sounds_service();
        DAT_0018ee94 = (undefined4)sample;
        return;
    }

    resident_size = decoded_size + sizeof(DosSample);
    DosSample *sample = (DosSample *)_ncalloc(decoded_size + 0xfc, filename, soundSource, 0x415);
    if (!sample)
        return;

    int scaled_volume = volume * g_music_volume;
    sample->slot = -1;
    sample->resource = -1;
    sample->length = decoded_size;
    sample->buffered = decoded_size;
    sample->format = format;
    sample->state = Direct;
    sample->position = 0;
    sample->volume = scaled_volume / 0x7fff;
    sample->remaining = 0;
    sample->initialLength = resident_size - sizeof(DosSample);
    sample->buffer = (char *)sample + 0xfc;
    char *sample_name = sample->filename;
    sample->buffer_start = (char *)sample + 0xfc;
    strcpy(sample_name, filename);
    sample->fileOffset = file_offset;
    if (format & 1) {
        encoded = _ncalloc(file_size, filename, soundSource, 0x42c);
        if (!encoded) {
            sprite_free(sample, soundSource, 0x42e);
            return;
        }
        resmgr_216d2(resource, encoded, file_size);
        sample->decode.flags = 0;
        sample->decode.codec = 7;
        int output_bits = g_sound_driver_id;
        sample->decode.reserved = 0;
        sample->decode.padding = 0;
        sample->decode.sample_bits = output_bits == 8 ? output_bits : 16;
        if (format & 2) {
            awayteam_35b38(encoded, sample->buffer, decoded_size, &sample->decode);
        }
        else {
            sample->decode_copy = sample->decode;
            awayteam_35e15(encoded, sample->buffer, decoded_size, &sample->decode);
        }
        sprite_free(encoded, soundSource, 0x442);
    }
    else {
        resmgr_216d2(resource, sample->buffer, decoded_size);
    }

    awayteam_359be(sample, resident_size + sizeof(DosDriverRequest));
    resmgr_2173a(resource);
    DosDriverRequest *request = (DosDriverRequest *)(sample + 1);
    memset(request, 0, sizeof(*request));
    if (sample->format & 2) {
        request->channels = 2;
        request->control |= 1;
    }
    else {
        request->channels = 3;
        request->control |= 1;
        if (g_sound_unavailable == 0)
            request->mode |= 0x10;
    }
    request->volume = sample->volume;
    if (repeat) {
        request->repeat_count = -1;
        request->control |= 0x40;
    }
    else {
        request->repeat_count = 0;
    }
    request->flags = 0;
    request->pan = 0;
    request->reserved24 = 0;
    request->playback.playback_rate = 0x14;
#if defined(PLATFORM_DOS)
    request->selector = dos_audio_data_selector();
#else
    request->selector = 0;
#endif
    request->buffer = sample->buffer;
    request->samples = g_sound_driver_id == 8 ? sample->initialLength / 2 : sample->initialLength;
#if defined(PLATFORM_DOS)
    sample->slot = runtime_b37ac(g_sound_driver_handle, request, dos_audio_data_selector());
#else
    sample->slot = runtime_b37ac(g_sound_driver_handle, request);
#endif
    DAT_0018ee94 = (undefined4)sample;
}

#define DAT_0018ee94 (*(Menu **)&DAT_0018ee94)
/** @brief Turns the ambient track off (0) or on again (1) at the current music volume.
 *  @note [asm] DOS VA 0x22ce4, 362 bytes. */
void sounds_enable_ambient(char enable)
{
  if (*(char * ) & g_ambient_audio_enabled != (char)0) {
    switch (enable) {
      case 0:
        if (g_ambient_sample != 0) {
          if (g_ambient_sample->state == (char)Direct) {
            sounds_tried_stop_null((Menu *)g_ambient_sample);
            g_ambient_sample->slot = -1;
          }
          else {
            sound_free_sample((Menu *)g_ambient_sample);
            g_ambient_sample = 0;
          }
        }
        break;
      case 1:
        if (ambient_track_name[0] != (char)0) {
          if (g_ambient_sample != 0) {
            if (g_ambient_sample->state == (char)Direct) {
              SoundRequest *request = (SoundRequest *)(g_ambient_sample + 1);
              request->control = request->control | (1);
              request->volume = g_ambient_volume * (int)g_music_volume / 0x7fff;
              g_ambient_sample->slot = runtime_b37ac(g_sound_driver_handle,(SoundRequest __far *)request);
            }
            else {
              sound_free_sample((Menu *)g_ambient_sample);
              g_ambient_sample = (DosSample *)sound_open_stream(0x259,ambient_track_name,ambient_track_repeat,g_ambient_file_offset,g_ambient_volume * (int)g_music_volume / 0x7fff);
            }
          }
          else {
            g_ambient_sample = (DosSample *)sound_open_stream(0x259,ambient_track_name,ambient_track_repeat,g_ambient_file_offset,g_ambient_volume * (int)g_music_volume / 0x7fff);
          }
        }
        break;
    }
  }
}
#undef DAT_0018ee94

/** @brief "Is the streamed track finished?"
 *  @see docs/engine/sound.md
 *  @note Mac TrekGame.ppc: 0x1010c4.
 *  @note DOS VA 0x22e50, 32 bytes. */
bool sounds_22e50(void)

{
  bool bVar1;
  
  if ((!(g_ambient_audio_enabled)) || (DAT_0018ee94 == 0)) {
    return false;
  }
  bVar1 = sound_is_playing(DAT_0018ee94);
  return bVar1;
}

/** Fills an available DOS playback buffer and refills or loops its source.
 *  @note DOS VA 0x22e70, 954 bytes.
 */
undefined4 sounds_fill_playback_buffer(Menu *handle)
{
  DosSample *sample = (DosSample *)handle;
  int slot = sample->slot;
  if (slot == -1) {
    return 0;
  }
  int request_offset = slot * (2 * sizeof(DosDriverRequest));
  DosDriverRequest *request = (DosDriverRequest *)((char *)&g_sound_requests + request_offset);
  char *driver_buffer;

  if (*(int *)((char *)&g_sound_req_18 + request_offset) == -1) {
    driver_buffer = (char *)&g_sound_driver_buffers + sample->slot * 0x20000;
  }
  else {
    if (*(int *)((char *)&g_sound_req_8c + request_offset) != -1) {
      return 0;
    }
    ++request;
    driver_buffer = (char *)&g_sound_driver_buffers + sample->slot * 0x20000 + 0x10000;
  }
  int split_bytes;
  SampleDecoderState *decoder;
  int before_loop;
  int source_bytes;
  code *decode;

  int remaining = sample->remaining;
  if (remaining > 0) {
    int output_bytes;

    if ((byte)sample->format & 1) {
      output_bytes = remaining * 4;
      if (output_bytes > 0x10000) {
        output_bytes = 0x10000;
      }
      source_bytes = output_bytes / 4;
      if ((byte)sample->format & 2) {
        decode = (code *)awayteam_35b38;
      }
      else {
        decode = (code *)awayteam_35e15;
      }
      if (sample->state == (char)StreamPlaying || sample->state == (char)StreamQueued) {
        before_loop = (int)sample->fileOffset - sample->buffered;
        if (!(before_loop < 0 || sample->buffered + source_bytes <= (int)sample->fileOffset)) {
          decoder = &sample->decode;
          // Save the decoder state at the loop point, splitting the chunk if needed.
          if (before_loop == 0) {
            sample->loop_decode = sample->decode;
            sample->loop_decode_copy = sample->decode_copy;
            (*decode)(sample->buffer_start, driver_buffer, output_bytes, decoder);
          }
          else {
            split_bytes = before_loop * 4;
            (*decode)(sample->buffer_start, driver_buffer, split_bytes, decoder);
            sample->loop_decode = sample->decode;
            sample->loop_decode_copy = sample->decode_copy;
            (*decode)((char *)sample->buffer_start + before_loop,
                                  driver_buffer + split_bytes, output_bytes - split_bytes, decoder);
          }
        }
        else {
          (*decode)(sample->buffer_start, driver_buffer, output_bytes, &sample->decode);
        }
      }
      else {
        (*decode)(sample->buffer_start, driver_buffer, output_bytes, &sample->decode);
      }
    }
    else {
      source_bytes = remaining > 0x10000 ? 0x10000 : remaining;
      output_bytes = source_bytes;
      memcpy(driver_buffer, sample->buffer_start, source_bytes);
    }
    sample->remaining -= source_bytes != 0;
    sample->buffer_start = (char *)sample->buffer_start + source_bytes;
    sample->buffered += source_bytes != 0;
    request->end_of_sample = sample->buffered >= sample->length;
    if (g_sound_driver_id == 8) {
      request->samples = output_bytes / 2;
    }
    else {
      request->samples = output_bytes;
    }
    request->volume = sample->volume;
    request->control |= 1;
    request->playback.stream_slot = sample->slot;
  }
  if (sample->remaining <= 0) {
    int length = sample->length;
    if (sample->buffered == length) {
      if (sample->state != StreamPlaying) {
        if (sample->state == (char)Playing) {
          int offset = sample->slot * 0xe8;
          if ((*(int * )((char * ) & g_sound_req_18 + offset) == -1 && *(int * )((char * ) & g_sound_req_8c + offset) == -1) || 0 != runtime_b6c6f(g_sound_driver_handle,(&g_sound_slot_samples)[sample->slot])) {
            runtime_b3dc0(g_sound_driver_handle, (&g_sound_slot_samples)[sample->slot]);
            (&g_sound_slot_samples)[sample->slot] = -1;
            (&g_sound_free_slots)[g_sound_free_count] = (byte)sample->slot;
            sample->slot = -1;
            sample->state = Ready;
            g_sound_free_count++;
            g_playing_samples = (undefined4)lists_remove((void *)g_playing_samples, sample);
          }
        }
        return 0;
      }
      if (sample->resource == -1) {
        sample->initialLength = length;
        sample->remaining = length;
      }
      else {
        resmgr_2170f(sample->resource, sample->fileOffset, 0);
      }
      sample->buffer_start = sample->buffer;
      sample->buffered = sample->fileOffset;
      sample->decode = sample->loop_decode;
      sample->decode_copy = sample->loop_decode_copy;
    }
    if (sample->resource != -1) {
      int bytes = sample->length - sample->buffered;
      if (bytes > sample->initialLength) {
        bytes = sample->initialLength;
      }
      resmgr_216d2(sample->resource, sample->buffer, bytes);
      sample->remaining = bytes;
      sample->buffer_start = sample->buffer;
    }
  }
  return 1;
}

#ifndef HAVE_BLK_74
#define HAVE_BLK_74 1
struct BLK_74 { unsigned long d[29]; };
#endif
/** @brief Gives a queued sample a driver slot, fills both of its buffers and starts it. Does nothing when all four slots are busy.
 *  @param state the state to enter: Playing, or StreamPlaying to loop.
 *  @note [asm] DOS VA 0x2322c, 632 bytes. */
void sounds_start_stream(DosSample *sample,char state)
{
  SoundNode *node;
  SoundRequest *request;

  if ((int)g_sound_free_count < 1) {
    node = (SoundNode *)g_playing_samples;
    while (node != 0) {
      DosSample *other = node->sample;
      if (!sound_is_playing((int *)other)) {
        node = node->next;
        sounds_tried_stop_null((Menu *)other);
      }
      else {
        node = node->next;
      }
    }
    if ((int)g_sound_free_count < 1)
      return;
  }
  sample->slot = ((signed char *)&g_sound_free_slots)[--g_sound_free_count];
  sample->buffered = 0;
  sample->buffer_start = sample->buffer;
  request = &g_requests[sample->slot][0];
  memset(request,0,sizeof(SoundRequest) * 2);
  request = &g_requests[sample->slot][0];
  request->control |= 1;
  if (sample->format & 2) {
    request->channels = 2;
    if (g_sound_busy != 0) {
      request->field_44 = 0;
      request->field_40 = g_sound_default_volume;
      request->control |= 2;
      g_sound_default_volume = 0x7fff;
    }
  }
  else {
    request->channels = 3;
    if (g_sound_unavailable == 0)
      request->mode |= 0x10;
  }
  request->volume = sample->volume;
  if (state == (char)StreamPlaying) {
    request->repeat_count = -1;
    request->control |= 0x40;
  }
  else {
    request->repeat_count = 0;
  }
  request->callback = (void __far *)sounds_stream_callback;
  request->field_24 = 0;
  if (sample->format & 1) {
    sample->decode.flags = 0;
    sample->decode.codec = 7;
    sample->decode.reserved = 0;
    sample->decode.padding = 0;
    sample->decode.sample_bits = g_sound_driver_id == 8 ? 8 : 0x10;
    if (!(sample->format & 2))
      sample->decode_copy = sample->decode;
    sample->loop_decode = sample->decode;
    sample->loop_decode_copy = sample->decode_copy;
  }
  request->data = 0;
  request->handle = -1;
  request->idle = 1;
  g_requests[sample->slot][1] = g_requests[sample->slot][0];
  if (g_sound_driver_id == 8)
    memset((char *)&g_sound_driver_buffers + sample->slot * 0x20000,0x80,0x10000);
  sounds_fill_playback_buffer((Menu *)sample);
  request->handle = sample->slot;
  request->data = (char *)&g_sound_driver_buffers + sample->slot * 0x20000;
  sounds_fill_playback_buffer((Menu *)sample);
  ((int *)&g_sound_slot_samples)[sample->slot] = runtime_b37ac(g_sound_driver_handle,(SoundRequest __far *)request);
  sample->state = state;
}

/** @brief Mixer service: starts queued samples and refills the buffers of playing ones. A plain sample waits while another copy of the same name plays.
 *  @note [asm] DOS VA 0x234a4, 277 bytes. */
void sounds_service(void)
{
  SoundNode *node;
  SoundNode *other;
  DosSample *sample;
  char *name;

  if (g_sound_confused != 0)
    return;
  awaycurs_idle_cursor_timer(2);
  g_sound_confused = 1;
  node = (SoundNode *)g_playing_samples;
  while (node != 0) {
    sample = node->sample;
    node = node->next;
    switch (sample->state) {
    case 0:
    case Ready:
    case StreamReady:
      break;
    case Queued:
      name = (char *)sounds_2232c((Menu *)sample);
      for (other = (SoundNode *)g_playing_samples; other != 0; other = other->next) {
        DosSample *playing = other->sample;
        if (playing != sample && (int)runtime_b2860(sounds_2232c((Menu *)playing),name) == 0) {
          if (playing->state == (char)Playing) {
            g_playing_samples = (dword)lists_remove((void *)g_playing_samples,sample);
            break;
          }
          if (playing->state == (char)StreamPlaying)
            break;
        }
      }
      if (other == 0)
        sounds_start_stream(sample,Playing);
      break;
    case StreamQueued:
      sounds_start_stream(sample,StreamPlaying);
      break;
    case Playing:
    case StreamPlaying:
      if (sample->slot == -1)
        mono_print("sound confused\n");
      sounds_fill_playback_buffer((Menu *)sample);
      break;
    }
  }
  g_sound_confused = 0;
}

/** @brief HMI driver callback (interrupt time): when a buffer has started or finished, submits the slot's other buffer, or silence at the end of the data.
 *  @param reason 0/1 a buffer is needed, 2 the sample ended.
 *  @note [asm] DOS VA 0x235bc, 357 bytes. */
void __far __cdecl sounds_stream_callback(unsigned driver,unsigned reason,int sample)
{
  int slot;
  int i;
  SoundRequest *next;
  SoundRequest *done;
  SoundRequest *first;
  SoundRequest *second;
  char *buffer;

  for (i = 0; i < 4; i++) {
    if (sample == ((int *)&g_sound_slot_samples)[i]) {
      slot = i;
      break;
    }
  }
  if (i == 4) {
    return;
  }
  switch (reason) {
    case 0:
    case 1:
      first = &g_requests[slot][0];
      buffer = (char *)&g_sound_driver_buffers + slot * 0x20000;
      second = &g_requests[slot][1];
      if (g_requests[slot][0].data == 0) {
        next = first;
        done = second;
        first->data = buffer;
        if (first->handle != -1) {
          second->data = 0;
          second->handle = -1;
        }
      }
      else {
        buffer += 0x10000;
        next = second;
        done = first;
        second->data = buffer;
        if (second->handle != -1) {
          first->data = 0;
          first->handle = -1;
        }
      }
      if (next->handle != -1) {
        runtime_b3e6d(g_sound_driver_handle,sample,(SoundRequest __far *)next);
      }
      else if (done->idle == 0) {
        if (g_sound_driver_id == 8) {
          done->length = 0x80;
        }
        else {
          done->length = 0x100;
        }
        done->data = (char *)&g_sound_silence_buf;
        runtime_b3e6d(g_sound_driver_handle,sample,(SoundRequest __far *)done);
      }
      else {
        done->data = 0;
        done->handle = -1;
      }
      break;
    case 2:
      break;
    default:
      mono_print("fatal\n");
      break;
  }
}

/** @brief Locks the timer callback (0x23788-0x2379c) and its counter byte pair in physical memory.
 *  @note [asm] DOS VA 0x23724, 49 bytes. */
void sounds_lock_timer(void)
{
  awayteam_35934(DAT_00023788, (char *)sounds_2379c - DAT_00023788);
  awayteam_359be(&g_sound_driver_cmd, (char *)&DAT_0018eea2 - (char *)&g_sound_driver_cmd);
}

/** @brief Undoes sounds_lock_timer.
 *  @note [asm] DOS VA 0x23758, 49 bytes. */
void sounds_unlock_timer(void)
{
  awayteam_35979(DAT_00023788, (char *)sounds_2379c - DAT_00023788);
  awayteam_dpmi_int31(&g_sound_driver_cmd, (char *)&DAT_0018eea2 - (char *)&g_sound_driver_cmd);
}

extern undefined4 DAT_0020ef2c;
/** @brief (not yet identified)
 *  @note DOS VA 0x2378c, 16 bytes. */
void sounds_2378c(void)

{
  if (!!(g_sound_flag_a1)) {
    (*(code *)g_sound_driver_callback)();
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x2379c, 1 bytes. */
void sounds_2379c(void)

{
  return;
}

void sounds_237a0(undefined4 param_1)

{
  if (!!(g_audio_enabled)) {
    mono_print("SetMasterVolume to %x.\n",param_1);
    runtime_b5577(g_sound_driver_handle,(int)(short)param_1);
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x237d8, 177 bytes. */
void sounds_237d8(void)

{
  int level;

  if (!(g_audio_enabled)) {
    g_sound_mode_reset = 0;
  }
  else {
    if ((int)g_sound_mode_reset == 1) {
      g_sound_mode_count_a = g_sound_mode_count_a + 1;
      if ((int)g_sound_mode_count_a > 0x11) {
        g_sound_mode_reset = 0;
        return;
      }
    }
    else {
      g_sound_mode_count_a = g_sound_mode_count_a + -1;
      if ((int)g_sound_mode_count_a < 0) {
        g_sound_mode_reset = 0;
        return;
      }
    }
    if (!!(g_audio_enabled)) {
      if ((int)g_sound_volume < (int)g_music_volume) {
        level = (int)g_sound_volume;
      }
      else {
        level = (int)g_music_volume;
      }
      runtime_b5577(g_sound_driver_handle,(int)(short)((level * (int)g_sound_mode_count_a) / 0x11));
    }
  }
}

/** @brief One step of the palette fade: scales g_palette by the fade level (0-0x11) and sets it.
 *  @return 1 while the fade is running, 0 when it is disabled or has just ended.
 *  @note [asm] DOS VA 0x2388c, 177 bytes. */
undefined4 sounds_fade_step(void)
{
  byte *src;
  byte *dst;
  int i;

  if (g_sound_channel_enabled != 0) {
    return 0;
  }
  if (g_sound_channel_mode == 1) {
    if ((int)++g_sound_mode_count_b > 0x11) {
      g_sound_channel_mode = 0;
      return 0;
    }
  }
  else if ((int)--g_sound_mode_count_b < 0) {
    g_sound_channel_mode = 0;
    return 0;
  }
  src = (byte *)&g_palette;
  dst = (byte *)&g_sound_channel_table;
  for (i = 0; i < 0x300; i++) {
    *dst++ = *src++ * (int)g_sound_mode_count_b / 0x11;
  }
  cpputils_set_palette(&g_sound_channel_table,0x100,0,1);
  return 1;
}

void sounds_set_channel_mode(int param_1,uint param_2)

{
  int next;

  if ((param_2 & 1) != 0) {
    g_sound_mode_reset = param_1;
    if (param_1 == 1) {
      g_sound_mode_count_a = 0;
    }
    else {
      g_sound_mode_count_a = 0x11;
    }
  }
  if ((param_2 & 2) != 0) {
    g_sound_channel_mode = param_1;
    if (param_1 == 1) {
      g_sound_mode_count_b = 0;
    }
    else {
      g_sound_mode_count_b = 0x11;
    }
  }
  next = *(volatile int *)&g_game_clock;
  while ((g_sound_channel_mode != 0 || (g_sound_mode_reset != 0))) {
    if (g_sound_channel_mode != 0) {
      sounds_fade_step();
    }
    if (g_sound_mode_reset != 0) {
      sounds_237d8();
    }
    while (*(volatile int *)&g_game_clock < next + 2) {
    }
    next = next + 2;
  }
}

/** @brief Plays the sound chunk embedded in a sprite, scaled by its volume percentage, on the first free of the two sprite-sound channels.
 *  @param chunk +4 channel mode, +8 volume in percent, +0xc loop flag, +0x14 data. @param size chunk size with its 0x1c-byte header.
 *  @return the sample record, or 0 when both channels are busy.
 *  @note [asm] DOS VA 0x239d8, 383 bytes. */
SpriteSound *sounds_play_sprite_sound(int chunk,int size,char *name)
{
  DosSample *sample;
  int volume;
  int channel;
  int kind;
  int looped;

  int *p = (int *)chunk;
  if (g_audio_enabled == (char)0) {
    return 0;
  }
  kind = p[1];
  volume = p[2] * 0x7fff / 100;
  p += 3;
  channel = -1;
  looped = *p;
  p += 2;
  if (g_ambient_sample_a == 0) {
    channel = 0;
  }
  else if (g_ambient_sample_b == 0) {
    channel = 1;
  }
  else {
    if (!sound_is_playing((int *)g_ambient_sample_a)) {
      channel = 0;
    }
    if (!sound_is_playing((int *)g_ambient_sample_b)) {
      channel = 1;
    }
  }
  if (channel == -1) {
    return 0;
  }
  sample = (DosSample *)_ncalloc(sizeof(DosSample),"sprite sound","..\\lib\\sounds.cpp",0x99c);
  if (sample != 0) {
    (&g_ambient_sample_a)[channel] = (dword)sample;
    sample->slot = -1;
    sample->resource = -1;
    sample->buffered = 0;
    sample->fileOffset = 0;
    size -= 0x1c;
    sample->length = size;
    sample->state = looped ? StreamQueued : Queued;
    sample->format = 1;
    strcpy(sample->filename,name);
    sample->initialLength = size;
    sample->remaining = size;
    sample->position = size;
    sample->volume = (int)g_sound_volume * volume / 0x7fff;
    sample->buffer = p;
    sample->buffer_start = p;
    if (kind != 2) {
      sample->format |= 2;
    }
    g_playing_samples = (dword)lists_push_front((void *)g_playing_samples,sample);
    sounds_service();
  }
  return (SpriteSound *)sample;
}

extern char * PTR_s_futility_rac_00102f8c;
/** @brief Plays the one-off speech cue with the given id (table g_sound_futility_codes, first entry futility.rac) and waits for its end or Esc.
 *  @note [asm] DOS VA 0x23b58, 116 bytes. */
void sounds_play_cue_blocking(int cue)
{
  int i;
  int *sample;

  for (i = 0; i < 60; i++) {
    if (((SoundCue *)&g_sound_futility_codes)[i].id == cue) {
      sample = (int *)sound_open_stream(((SoundCue *)&g_sound_futility_codes)[i].id,((SoundCue *)&g_sound_futility_codes)[i].name,0,0,g_sound_volume);
      if (sample != 0) {
        do {
          newwins_run_window_events(&g_main_window,9);
          sprite_2769f();
        } while (key_read() != 0x1b && sound_is_playing(sample));
        sound_free_sample((Menu *)sample);
      }
      return;
    }
  }
}
