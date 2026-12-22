/** @file sounds_opt.cpp
 *  @brief Sample playback control and sound-resource metadata.
 *  @compile optimised
 */

#include "platform.h"
#include "types.h"
#include "dos_audio.h"
// Keep the typed list declarations used by the playback code.
#define NOPROTO_lists_push_front
#define NOPROTO_lists_find_prev
void *lists_push_front(void *head, void *data);
void *lists_find_prev(void *head, void *data);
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
#define g_audio_enabled (DAT_00189558)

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

/** Sound driver flag byte cleared by sounds_21cf0/21ee8/2378c. [inf] Was Ghidra DAT_0018eea1 (DOS 0x18eea1). */
#define g_sound_flag_a1 (DAT_0018eea1)

/** Sound driver command byte. [inf] Was Ghidra DAT_0018eea0 (DOS 0x18eea0). */
#define g_sound_driver_cmd (DAT_0018eea0)

/** Sound driver info block filled by runtime_b6b9f. [inf] Was Ghidra DAT_0018eea4 (DOS 0x18eea4). */
#define g_sound_driver_info (DAT_0018eea4)

/** Copy of g_sound_driver_handle kept by sounds_21cf0. [inf] Was Ghidra DAT_0020ef34 (DOS 0x20ef34). */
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

/** Flag checked by sounds_sound_confused. [inf] Was Ghidra DAT_0018ee74 (DOS 0x18ee74). */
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

/** Table of 4-byte codes matched by sounds_futility_rac. [inf] Was Ghidra DAT_00102f88 (DOS 0x102f88). */
#define g_sound_futility_codes (DAT_00102f88)

class Menu;

/** [asm] DOS 0x21c8c, [dec] Mac 0x100000. Classify the filename by suffix letters. */
byte sounds_21c8c(char *name)
{
    unsigned length = strlen(name);
    if (length == 0)
        return 0;
    byte flags = tolower((unsigned char)name[length - 1]) == 'c';
    if (length >= 3) {
        int first = tolower((unsigned char)name[length - 3]);
        if (first == 'm')
            flags |= 2;
        if (first == 'v')
            flags |= 6;
    }
    return flags;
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
    byte state;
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
void sounds_sound_confused(void);
void sounds_tried_stop_null(Menu *sample);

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

/** [asm] DOS 0x221b8. Stop playback and release the sample and its resource. */
void sound_free_sample(Menu *handle)
{
    if (!g_audio_enabled)
        return;
    if (!handle) {
        mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Tried to unload null sound ptr.\n", soundSource, 0x285);
        return;
    }
    DosSample *sample = (DosSample *)handle;
    if ((dword)sample == g_ambient_sample_a)
        g_ambient_sample_a = 0;
    else if ((dword)sample == g_ambient_sample_b)
        g_ambient_sample_b = 0;
    if (sample->state == Direct) {
        runtime_b3dc0(g_sound_driver_handle, sample->slot);
        awayteam_dpmi_int31(handle, sample->length + 0xfc);
    } else if (sample->slot != -1) {
        releaseSlot(sample->slot);
    }
    g_playing_samples = (dword)lists_find_prev((void *)g_playing_samples, sample);
    if (sample->resource != -1)
        resmgr_2173a(sample->resource);
    sprite_free(sample, soundSource, 0x2ad);
}

/** [asm] DOS 0x22350. Queue buffered playback or start a direct HMI sample. */
void sounds_play_sample(uint *handle, uint volume)
{
    if (!g_audio_enabled)
        return;
    if (!handle) {
        mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Tried to play null sound ptr.\n", soundSource, 0x2c5);
        return;
    }
    DosSample *sample = (DosSample *)handle;
    sample->volume = volume;
    if (sample->state == Playing || sample->state == StreamPlaying)
        sounds_tried_stop_null((Menu *)sample);
    if (sample->state == Ready || sample->state == StreamReady) {
        sample->position = 0;
        sample->remaining = sample->length == sample->initialLength ? sample->length : 0;
        sample->state = sample->state == Ready ? Queued : StreamQueued;
        g_playing_samples = (dword)lists_push_front((void *)g_playing_samples, sample);
    } else if (sample->state == Direct) {
        sample->slot = runtime_b37ac(g_sound_driver_handle, sample + 1, dos_audio_data_selector());
    }
    if (sample->resource != -1)
        resmgr_2170f(sample->resource, sample->fileOffset, 0);
    sounds_sound_confused();
}

/** [asm] DOS 0x22474. Stop a sample and return its slot for reuse. */
void sounds_tried_stop_null(Menu *handle)
{
    if (!g_audio_enabled)
        return;
    if (!handle) {
        mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Tried to stop a NULL sound ptr.\n", soundSource, 0x30e);
        return;
    }
    DosSample *sample = (DosSample *)handle;
    if (sample->state == Direct) {
        runtime_b3dc0(g_sound_driver_handle, sample->slot);
        sample->slot = -1;
    } else {
        if (sample->slot != -1) {
            releaseSlot(sample->slot);
            sample->slot = -1;
        }
        if (sample->state >= Ready && sample->state <= Queued)
            sample->state = Ready;
        else if (sample->state >= StreamReady && sample->state <= StreamQueued)
            sample->state = StreamReady;
    }
    g_playing_samples = (dword)lists_find_prev((void *)g_playing_samples, sample);
}

/** [asm] DOS 0x225b8. Return the status from before any stop triggered by this poll. */
bool sound_is_playing(int *handle)
{
    if (!g_audio_enabled || !handle)
        return 0;
    DosSample *sample = (DosSample *)handle;
    if (sample->state == Direct)
        return runtime_b6c6f(g_sound_driver_handle, sample->slot) == 0;
    if (sample->slot == -1)
        return 0;
    int driverSample = driverSampleAt(sample->slot);
    bool playing = runtime_b6c6f(g_sound_driver_handle, driverSample) == 0;
    if (playing && sample->state == Playing) {
        int position = runtime_b5167(g_sound_driver_handle, driverSample);
        int end = (sample->format & 1) ? sample->length << 2 : sample->length;
        if (position >= end)
            sounds_tried_stop_null((Menu *)sample);
    }
    return playing;
}

/** [asm] DOS 0x226b0. Set a sample's volume or the default when no sample is supplied. */
void sounds_226b0(int *handle, uint volume)
{
    if (!g_audio_enabled)
        return;
    if (volume > 0xffff)
        volume = 0xffff;
    if (!handle) {
        g_sound_default_volume = volume;
        return;
    }
    DosSample *sample = (DosSample *)handle;
    if (sample->state == Direct)
        runtime_b5231(g_sound_driver_handle, sample->slot, volume);
    else if (sample->slot != -1)
        runtime_b5231(g_sound_driver_handle, driverSampleAt(sample->slot), volume);
}

#endif

// Preserve calls to separately compiled helpers in the original layout.
#pragma inline_depth(0)

#define NOPROTO_sounds_2267c
#define NOPROTO_sounds_22698
#define NOPROTO_sounds_22e50
#define NOPROTO_sounds_2379c
#define NOPROTO_sounds_21c24
#define NOPROTO_sounds_21c58
#define NOPROTO_sounds_21cf0
#define NOPROTO_sounds_21ee8
#define NOPROTO_sound_load_sample
#define NOPROTO_sounds_22ce4
#define NOPROTO_sounds_sound_confused
#define NOPROTO_sounds_235bc
#define NOPROTO_sounds_23724
#define NOPROTO_sounds_23758
#define NOPROTO_sounds_2378c
#define NOPROTO_sounds_237d8
#define NOPROTO_sounds_2388c
#define NOPROTO_sounds_239d8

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
void sounds_21c24(void);
void sounds_21c58(void);
undefined4 sounds_21cf0(void);
void sounds_21ee8(void);
undefined4 * sound_load_sample(char *param_1,char param_2,char param_3);
void sounds_22ce4(undefined4 param_1);
void sounds_sound_confused(void);
void sounds_235bc(undefined4 param_1,undefined4 param_2,uint param_3,int param_4);
void sounds_23724(void);
void sounds_23758(void);
void sounds_2378c(void);
void sounds_237d8(void);
undefined4 sounds_2388c(void);
SpriteSound * sounds_239d8(int param_1,int param_2,char *param_3);

/** @brief (not yet identified)
 *  @note DOS VA 0x21c24, 49 bytes. */
void sounds_21c24(void)

{
  awayteam_35934(0x234ec,0);
  awayteam_359be((Menu *)&g_sound_flag_a3,0x80535);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x21c58, 49 bytes. */
void sounds_21c58(void)

{
  awayteam_35979(0x234ec,0);
  awayteam_dpmi_int31((Menu *)&g_sound_flag_a3,0x80535);
  return;
}

extern undefined4 _FUN_0020ef2c;
undefined4 sounds_21cf0(void)

{
  undefined4 uVar1;
  int iVar2;
  int iVar3;
  ushort in_DS;
  undefined2 uVar4;
  undefined2 uVar5;
  undefined4 local_6c;
  undefined4 local_68;
  undefined2 local_64;
  undefined4 local_60;
  undefined4 local_5c;
  undefined4 local_50;
  undefined4 local_4c;
  undefined4 local_48;
  undefined2 local_44;
  undefined4 local_38;
  undefined2 local_34;
  undefined4 local_28;
  undefined4 local_20;
  undefined4 local_1c;
  undefined4 local_18;
  
  sounds_23724();
  g_sound_flag_a1 = 0;
  uVar4 = 2;
  awayteam_set_dat_15955c(sounds_2378c);
  if (g_admin_title_param == 0) {
    uVar1 = 0xffffffff;
    g_audio_enabled = 0;
    g_ambient_audio_enabled = 0;
    g_admin_click_handled = 0;
  }
  else {
    sounds_21c24();
    local_20 = g_audio_port;
    local_6c = 0x1000;
    local_64 = 0;
    local_68 = 0;
    local_60 = 1;
    local_5c = 0x5622;
    local_1c = g_audio_dma;
    local_4c = (uint)(short)(local_4c >> 0x10) << 0x10;
    local_18 = g_audio_irq;
    local_50 = 0;
    uVar5 = 0;
    local_44 = 0;
    local_34 = 0;
    local_48 = 0;
    local_38 = 0;
    local_28 = 0;
    runtime_b5d81(&g_install_path,CONCAT22(uVar4,in_DS),0);
    uVar1 = CONCAT22(uVar5,in_DS);
    uVar4 = 0x18;
    iVar2 = runtime_b5e19(g_admin_title_param,&local_20,(uint)in_DS,&local_6c,(uint)in_DS,&g_sound_driver_handle, uVar1);
    uVar5 = (undefined2)((uint)uVar1 >> 0x10);
    if (iVar2 != 0) {
      runtime_b5ded();
      uVar5 = 0;
      runtime_b5d81(&g_data_dir_prefix,CONCAT22(uVar4,in_DS),0);
      uVar1 = CONCAT22(uVar5,in_DS);
      iVar2 = runtime_b5e19(g_admin_title_param,&local_20,(uint)in_DS,&local_6c,(uint)in_DS,&g_sound_driver_handle, uVar1);
      uVar5 = (undefined2)((uint)uVar1 >> 0x10);
      if (iVar2 != 0) {
        sttng_fatal_error(4,"sosDIGIInitDriver",iVar2);
        uVar5 = (undefined2)((uint)iVar2 >> 0x10);
      }
    }
    g_sound_driver_handle_copy = g_sound_driver_handle;
    iVar2 = runtime_b6b9f(g_sound_driver_handle,&g_sound_driver_info,CONCAT22(uVar5,in_DS));
    if (iVar2 != 0) {
      return 0xffffffff;
    }
    runtime_b5a2d();
    g_sound_chunk_size = (undefined2)local_4c;
    g_sound_flag_a1 = 1;
    _FUN_0020ef2c = local_50;
    iVar3 = 0;
    iVar2 = 0;
    do {
      (&g_sound_free_slots)[iVar3] = (signed char)iVar3;
      iVar3 = iVar3 + 1;
      *(undefined4 *)((int)&g_sound_slot_samples + iVar2) = 0xffffffff;
      iVar2 = iVar2 + 4;
    } while (iVar3 < 4);
    g_sound_free_count = 4;
    if (g_sound_driver_id == 8) {
      iVar2 = 0x80;
    }
    else {
      iVar2 = 0;
    }
    memset(&g_sound_silence_buf,iVar2,0x100);
    uVar1 = 0;
  }
  return uVar1;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x21ee8, 107 bytes. */
void sounds_21ee8(void)

{
  int iVar1;
  
  awayteam_set_dat_15955c(0);
  sounds_23758();
  if ((!!(g_sound_flag_a1)) && (g_admin_title_param != 0)) {
    runtime_b5bd7();
    iVar1 = runtime_b66d2(g_sound_driver_handle,1,1);
    if (iVar1 != 0) {
      sttng_fatal_error(4,"sosDIGIUnInitDriver",iVar1);
      sttng_fatal_error(4,"sosDIGIUnInitSystem",iVar1);
    }
    sounds_21c58();
  }
  return;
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

    if (!g_audio_enabled)
        return 0;

    frame.resource = resmgr_21699(filename, &frame.decoded_bytes);
    if (frame.resource < 0)
        return 0;

    frame.format = (signed char)sounds_21c8c(filename);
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

undefined4 * sound_play_sample(undefined4 param_1,char *param_2,undefined4 param_3,undefined4 param_4,
                 undefined4 param_5)

{
  signed char cVar1;
  Menu *self;
  undefined1 uVar2;
  byte bVar3;
  undefined4 *puVar4;
  int iVar5;
  int iVar6;
  char *pcVar7;
  int local_14;
  
  if (!!(g_audio_enabled)) {
    iVar5 = resmgr_21699(param_2,&local_14);
    if (iVar5 < 0) {
      return (undefined4 *)0x0;
    }
    if (local_14 < 0x8000) {
      iVar6 = local_14;
    }
    else {
      iVar6 = 0x8000;
    }
    puVar4 = (undefined4 *)_ncalloc(iVar6 + 0x88,param_2,soundSource,0x3a5);
    if (puVar4 != (undefined4 *)0x0) {
      *puVar4 = 0xffffffff;
      puVar4[0x11] = iVar5;
      puVar4[0x13] = 0;
      puVar4[0x12] = local_14;
      if ((signed char)param_3 == '\0') {
        uVar2 = 3;
      }
      else {
        uVar2 = 6;
      }
      *(undefined1 *)(puVar4 + 0x17) = uVar2;
      bVar3 = sounds_21c8c(param_2);
      puVar4[0x1a] = 0;
      puVar4[0x19] = 0;
      puVar4[0x18] = iVar6;
      puVar4[0x16] = (int)(signed char)bVar3;
      puVar4[0x15] = param_5;
      puVar4[0x1d] = (undefined4)(puVar4 + 0x22);
      pcVar7 = (char *)(puVar4 + 0x1e);
      puVar4[0x1c] = (undefined4)(puVar4 + 0x22);
      do {
        cVar1 = *param_2;
        *pcVar7 = cVar1;
        if (!(cVar1)) break;
        cVar1 = param_2[1];
        param_2 = param_2 + 2;
        pcVar7[1] = cVar1;
        pcVar7 = pcVar7 + 2;
      } while (!!(cVar1));
      self = (Menu *)(g_playing_samples);
      puVar4[0x14] = param_4;
      g_playing_samples = (undefined4)((Menu *)lists_push_front(self,puVar4));
      sounds_sound_confused();
      sounds_sound_confused();
    }
  }
  else {
    puVar4 = (undefined4 *)0x0;
  }
  return puVar4;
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
    if (!*filename || !g_ambient_audio_enabled || !g_audio_enabled)
        return;

    if (DAT_0018ee94) {
        sound_free_sample(DAT_0018ee94);
        DAT_0018ee94 = 0;
    }
    resource = resmgr_21699(filename, &file_size);
    if (resource < 0)
        return;

    format = (signed char)sounds_21c8c(filename);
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
        int stream_format = (signed char)sounds_21c8c(filename);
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
        sounds_sound_confused();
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
void sounds_22ce4(undefined4 param_1)

{
  undefined1 *puVar1;
  Menu *pMVar2;
  uint uVar3;
  int iVar4;
  
  pMVar2 = (Menu *)(DAT_0018ee94);
  if (!(g_ambient_audio_enabled)) {
    return;
  }
  if ((signed char)param_1 == '\0') {
    if (DAT_0018ee94 != 0) {
      if (DAT_0018ee94->field34_0x5c == '\a') {
        sounds_tried_stop_null(DAT_0018ee94);
        pMVar2 = (Menu *)(DAT_0018ee94);
        pMVar2->field0_0x0 = -1;
        pMVar2->field1_0x1 = -1;
        pMVar2->field2_0x2 = 0xffff;
        return;
      }
      sound_free_sample(DAT_0018ee94);
      DAT_0018ee94 = (Menu *)((Menu *)0x0);
      return;
    }
  }
  else if (((signed char)param_1 == '\x01') && (!!(g_ambient_name))) {
    iVar4 = g_ambient_volume * g_music_volume;
    if (DAT_0018ee94 == 0) {
      DAT_0018ee94 = (Menu *)((Menu *)sound_play_sample(0x259,&g_ambient_name,g_ambient_flags >> 0x18,g_ambient_file_offset ,iVar4 / 0x7fff));
      return;
    }
    if (DAT_0018ee94->field34_0x5c == '\a') {
      puVar1 = &DAT_0018ee94->field_0x88;
      *(byte *)((int)&DAT_0018ee94->field106_0xb0 + 1) =
           *(byte *)((int)&DAT_0018ee94->field106_0xb0 + 1) | 1;
      *(int *)&pMVar2->field_0x9c = iVar4 / 0x7fff;
      uVar3 = runtime_b37ac(g_sound_driver_handle,(int)puVar1);
      pMVar2 = (Menu *)(DAT_0018ee94);
      pMVar2->field0_0x0 = (signed char)uVar3;
      pMVar2->field1_0x1 = (signed char)(uVar3 >> 8);
      pMVar2->field2_0x2 = (short)(uVar3 >> 0x10);
      return;
    }
    sound_free_sample(DAT_0018ee94);
    DAT_0018ee94 = (Menu *)((Menu *)sound_play_sample(0x259,&g_ambient_name,g_ambient_flags >> 0x18,g_ambient_file_offset, (g_ambient_volume * g_music_volume) / 0x7fff));
    return;
  }
  return;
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
    if (slot == -1)
        return 0;

    int request_offset = slot * (2 * sizeof(DosDriverRequest));
    DosDriverRequest *request = (DosDriverRequest *)((char *)&g_sound_requests + request_offset);
    char *driver_buffer;
    if (*(int *)((char *)&g_sound_req_18 + request_offset) == -1) {
        driver_buffer = (char *)&g_sound_driver_buffers + sample->slot * 0x20000;
    }
    else {
        if (*(int *)((char *)&g_sound_req_8c + request_offset) != -1)
            return 0;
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
            if (output_bytes > 0x10000)
                output_bytes = 0x10000;
            source_bytes = output_bytes / 4;
            if ((byte)sample->format & 2)
                decode = (code *)awayteam_35b38;
            else
                decode = (code *)awayteam_35e15;

            if (sample->state == StreamPlaying || sample->state == StreamQueued) {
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

        sample->remaining -= source_bytes;
        sample->buffer_start = (char *)sample->buffer_start + source_bytes;
        sample->buffered += source_bytes;
        request->end_of_sample = sample->buffered >= sample->length;
        if (g_sound_driver_id == 8)
            request->samples = output_bytes / 2;
        else
            request->samples = output_bytes;
        request->volume = sample->volume;
        request->control |= 1;
        request->playback.stream_slot = sample->slot;
    }

    if (sample->remaining <= 0) {
        int length = sample->length;
        if (sample->buffered == length) {
            if (sample->state != StreamPlaying) {
                if (sample->state == Playing) {
                    int offset = sample->slot * 0xe8;
                    if ((*(int *)((char *)&g_sound_req_18 + offset) == -1 &&
                         *(int *)((char *)&g_sound_req_8c + offset) == -1) ||
                        runtime_b6c6f(g_sound_driver_handle, (&g_sound_slot_samples)[sample->slot]) != 0) {
                        runtime_b3dc0(g_sound_driver_handle, (&g_sound_slot_samples)[sample->slot]);
                        (&g_sound_slot_samples)[sample->slot] = -1;
                        (&g_sound_free_slots)[g_sound_free_count] = (byte)sample->slot;
                        sample->slot = -1;
                        sample->state = Ready;
                        g_sound_free_count++;
                        g_playing_samples = (undefined4)lists_find_prev((void *)g_playing_samples, sample);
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
            if (bytes > sample->initialLength)
                bytes = sample->initialLength;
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
/** @brief (not yet identified)
 *  @relates Menu
 *  @note DOS VA 0x2322c, 603 bytes. */
void sounds_2322c(Menu *self,undefined4 param_2)

{
  undefined4 uVar1;
  short sVar2;
  int iVar3;
  bool bVar4;
  undefined2 uVar5;
  int iVar6;
  uint uVar7;
  int iVar8;
  int iVar9;
  undefined4 *puVar10;
  undefined4 *puVar11;
  undefined4 *puVar12;
  undefined2 in_CS;
  undefined2 in_DS;
  
  puVar10 = (undefined4 *)(g_playing_samples);
  if ((int)g_sound_free_count < 1) {
    while (puVar10 != (undefined4 *)0x0) {
      uVar1 = *puVar10;
      bVar4 = sound_is_playing(uVar1);
      if (!(bVar4)) {
        puVar10 = (undefined4 *)puVar10[2];
        sounds_tried_stop_null(uVar1);
      }
      else {
        puVar10 = (undefined4 *)puVar10[2];
      }
    }
    if ((int)g_sound_free_count < 1) {
      return;
    }
  }
  iVar6 = *(int *)(&g_sound_free_stack_top + g_sound_free_count) >> 0x18;
  self->field0_0x0 = (signed char)iVar6;
  self->field1_0x1 = (signed char)((uint)iVar6 >> 8);
  self->field2_0x2 = (short)((uint)iVar6 >> 0x10);
  g_sound_free_count = g_sound_free_count + -1;
  self->field27_0x4c = 0;
  self->field48_0x70 = self->field49_0x74;
  memset(&g_sound_requests + *(int *)self * 0x3a,0,0xe8);
  iVar6 = *(int *)self;
  iVar9 = iVar6 * 0xe8;
  puVar10 = &g_sound_requests + iVar6 * 0x3a;
  (&g_sound_req_29)[iVar9] = (&g_sound_req_29)[iVar9] | 1;
  iVar3 = g_sound_unavailable;
  iVar8 = g_sound_busy;
  if ((self->field30_0x58 & 2) != 0) {
    *(undefined4 *)(&g_sound_req_10 + iVar9) = 2;
    if (iVar8 != 0) {
      *(undefined4 *)(&g_sound_req_44 + iVar9) = 0;
      *(undefined4 *)(&g_sound_req_40 + iVar9) = g_sound_default_volume;
      (&g_sound_req_29)[iVar9] = (&g_sound_req_29)[iVar9] | 2;
      g_sound_default_volume = 0x7fff;
    }
  }
  else {
    *(undefined4 *)(&g_sound_req_10 + iVar9) = 3;
    if (iVar3 == 0) {
      (&g_sound_req_28)[iVar9] = (&g_sound_req_28)[iVar9] | 0x10;
    }
  }
  *(undefined4 *)(&g_sound_req_14 + iVar9) = self->field29_0x54;
  if ((signed char)param_2 == '\x05') {
    *(undefined4 *)(&g_sound_req_0c + iVar9) = 0xffffffff;
    (&g_sound_req_29)[iVar9] = (&g_sound_req_29)[iVar9] | 0x40;
  }
  else {
    *(undefined4 *)(&g_sound_req_0c + iVar9) = 0;
  }
  *(code **)(&g_sound_req_1c + iVar9) = (code *)(sounds_235bc);
  *(undefined4 *)(&g_sound_req_24 + iVar9) = 0;
  *(undefined2 *)(&g_sound_req_20 + iVar9) = in_CS;
  if ((self->field30_0x58 & 1) != 0) {
    *(undefined2 *)((int)&self->field7_0xc + 2) = 0;
    *(undefined2 *)&self->field7_0xc = 7;
    *(undefined4 *)&self->field_0x4 = 0;
    iVar8 = g_sound_driver_id;
    self->field9_0x12 = 0;
    if (iVar8 == 8) {
      uVar5 = 8;
    }
    else {
      uVar5 = 0x10;
    }
    self->field8_0x10 = uVar5;
    if ((self->field30_0x58 & 2) == 0) {
      self->field10_0x14 = *(undefined4 *)&self->field_0x4;
      self->field11_0x18 = *(int *)((int)&self->field5_0x6 + 2);
      self->field12_0x1c = self->field7_0xc;
      self->field13_0x20 = *(undefined4 *)&self->field8_0x10;
    }
    self->field14_0x24 = *(undefined4 *)&self->field_0x4;
    self->field15_0x28 = *(undefined4 **)((int)&self->field5_0x6 + 2);
    self->field16_0x2c = (short *)self->field7_0xc;
    sVar2 = self->field9_0x12;
    self->field17_0x30 = self->field8_0x10;
    self->field18_0x32 = sVar2;
    *(undefined4 *)&self->field19_0x34 = self->field10_0x14;
    self->field22_0x38 = self->field11_0x18;
    self->field23_0x3c = (undefined4 *)self->field12_0x1c;
    self->field24_0x40 = self->field13_0x20;
  }
  (&g_sound_req_04)[iVar6 * 0x74] = 0;
  *puVar10 = 0;
  (&g_sound_req_18)[iVar6 * 0x3a] = 0xffffffff;
  *(undefined4 *)(&g_sound_req_6c + iVar9) = 1;
  *(BLK_74 *)(&g_sound_req_74 + *(int *)self * 0x3a) = *(BLK_74 *)(&g_sound_requests + *(int *)self * 0x3a);
  if (g_sound_driver_id == 8) {
    memset(&g_sound_driver_buffers + *(int *)self * 0x20000,0x80,0x10000);
  }
  sounds_fill_playback_buffer(self);
  iVar8 = *(int *)self;
  (&g_sound_req_18)[iVar6 * 0x3a] = iVar8;
  (&g_sound_req_04)[iVar6 * 0x74] = in_DS;
  *puVar10 = (undefined4)(&g_sound_driver_buffers + iVar8 * 0x20000);
  sounds_fill_playback_buffer(self);
  uVar7 = runtime_b37ac(g_sound_driver_handle,(int)puVar10);
  (&g_sound_slot_samples)[*(int *)self] = uVar7;
  self->field34_0x5c = (signed char)param_2;
  return;
}

void sounds_sound_confused(void)

{
  Menu *pMVar1;
  Menu *self;
  Menu *this_00;
  int iVar2;
  Menu *pMVar4;
  
  if (g_sound_confused == 0) {
    awaycurs_idle_cursor_timer(2);
    g_sound_confused = 1;
    pMVar4 = (Menu *)(g_playing_samples);
    if (g_playing_samples != 0) {
      do {
        this_00 = *(Menu **)pMVar4;
        pMVar4 = *(Menu **)((int)&pMVar4->field5_0x6 + 2);
        switch(this_00->field34_0x5c) {
        case '\x02':
        case '\x05':
          (*(undefined1 *)((char *)&iVar2 + 0)) = this_00->field0_0x0;
          (*(undefined1 *)((char *)&iVar2 + 1)) = this_00->field1_0x1;
          (*(undefined2 *)((char *)&iVar2 + 2)) = this_00->field2_0x2;
          if (iVar2 == -1) {
            mono_print("sound confused\n");
          }
          sounds_fill_playback_buffer(this_00);
          break;
        case '\x03':
          iVar2 = sounds_2232c(this_00);
          for (pMVar1 = (Menu *)(g_playing_samples); pMVar1 != (Menu *)0x0;
              pMVar1 = *(Menu **)((int)&pMVar1->field5_0x6 + 2)) {
            self = *(Menu **)pMVar1;
            if (self != this_00) {
              if ((int)runtime_b2860(sounds_2232c(self),iVar2) == 0) {
                if (self->field34_0x5c == '\x02') {
                  g_playing_samples = (undefined4)((Menu *)lists_find_prev((void *)g_playing_samples,this_00));
                  break;
                }
                if (self->field34_0x5c == '\x05') break;
              }
            }
          }
          if (pMVar1 == (Menu *)0x0) {
            sounds_2322c(this_00,2);
          }
          break;
        case '\x06':
          sounds_2322c(this_00,5);
        }
        if (pMVar4 == (Menu *)0x0) {
          g_sound_confused = 0;
          return;
        }
      } while( true );
    }
    g_sound_confused = 0;
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x235bc, 357 bytes. */
void sounds_235bc(undefined4 param_1,undefined4 param_2,uint param_3,int param_4)

{
  undefined4 *puVar1;
  int iVar2;
  int iVar3;
  undefined4 *puVar4;
  int in_ECX;
  int iVar5;
  undefined4 *puVar6;
  undefined4 *puVar7;
  ushort in_DS;
  
  iVar5 = 0;
  iVar3 = 0;
  do {
    iVar2 = iVar5;
    if (param_4 == *(int *)((int)&g_sound_slot_samples + iVar3)) break;
    iVar3 = iVar3 + 4;
    iVar5 = iVar5 + 1;
    iVar2 = in_ECX;
  } while (iVar3 < 0x10);
  if (iVar5 != 4) {
    if (param_3 < 2) {
      puVar6 = &g_sound_requests + iVar2 * 0x3a;
      puVar1 = &g_sound_req_74 + iVar2 * 0x3a;
      if (((&g_sound_requests)[iVar2 * 0x3a] == 0) && ((&g_sound_req_04)[iVar2 * 0x74] == 0)) {
        (&g_sound_req_04)[iVar2 * 0x74] = in_DS;
        *puVar6 = (undefined4)(&g_sound_driver_buffers + iVar2 * 0x20000);
        puVar4 = puVar1;
        puVar7 = puVar6;
        if ((&g_sound_req_18)[iVar2 * 0x3a] != -1) {
          (&g_sound_req_78)[iVar2 * 0x74] = 0;
          *puVar1 = 0;
          (&g_sound_req_8c)[iVar2 * 0x3a] = 0xffffffff;
        }
      }
      else {
        *puVar1 = 0x19ef14 + iVar2 * 0x20000;
        iVar3 = (&g_sound_req_8c)[iVar2 * 0x3a];
        (&g_sound_req_78)[iVar2 * 0x74] = in_DS;
        puVar4 = puVar6;
        puVar7 = puVar1;
        if (iVar3 != -1) {
          (&g_sound_req_04)[iVar2 * 0x74] = 0;
          *puVar6 = 0;
          (&g_sound_req_18)[iVar2 * 0x3a] = 0xffffffff;
        }
      }
      if (puVar7[6] != -1) {
        runtime_b3e6d(g_sound_driver_handle,param_4,puVar7,(uint)in_DS);
        return;
      }
      if (puVar4[0x1b] != 0) {
        *(undefined2 *)(puVar4 + 1) = 0;
        *puVar4 = 0;
        puVar4[6] = 0xffffffff;
        return;
      }
      if (g_sound_driver_id == 8) {
        puVar4[2] = 0x80;
      }
      else {
        puVar4[2] = 0x100;
      }
      *puVar4 = (undefined4)(&g_sound_silence_buf);
      *(ushort *)(puVar4 + 1) = in_DS;
      runtime_b3e6d(g_sound_driver_handle,param_4,puVar4,(uint)in_DS);
      return;
    }
    if (param_3 != 2) {
      mono_print("fatal\n");
      return;
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x23724, 49 bytes. */
void sounds_23724(void)

{
  awayteam_35934(0x23788,0x14);
  awayteam_359be((Menu *)&g_sound_driver_cmd,2);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x23758, 49 bytes. */
void sounds_23758(void)

{
  awayteam_35979(0x23788,0x14);
  awayteam_dpmi_int31((Menu *)&g_sound_driver_cmd,2);
  return;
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

/** @brief (not yet identified)
 *  @note DOS VA 0x2388c, 177 bytes. */
undefined4 sounds_2388c(void)

{
  int iVar4;
  byte *pbVar3;
  undefined1 *puVar2;
  byte bVar1;
  
  if (g_sound_channel_enabled != 0) {
    return 0;
  }
  if (g_sound_channel_mode == 1) {
    g_sound_mode_count_b = g_sound_mode_count_b + 1;
    if (0x11 < (int)g_sound_mode_count_b) {
      g_sound_channel_mode = g_sound_channel_enabled;
      return 0;
    }
  }
  else {
    g_sound_mode_count_b = g_sound_mode_count_b + -1;
    if ((int)g_sound_mode_count_b < 0) {
      g_sound_channel_mode = g_sound_channel_enabled;
      return 0;
    }
  }
  pbVar3 = &g_palette;
  iVar4 = 0;
  puVar2 = &g_sound_channel_table;
  do {
    bVar1 = *pbVar3;
    pbVar3 = pbVar3 + 1;
    iVar4 = iVar4 + 1;
    *puVar2 = (signed char)((int)((uint)bVar1 * (int)g_sound_mode_count_b) / 0x11);
    puVar2 = puVar2 + 1;
  } while (iVar4 < 0x300);
  cpputils_14874(&g_sound_channel_table,0x100,0,1);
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
      sounds_2388c();
    }
    if (g_sound_mode_reset != 0) {
      sounds_237d8();
    }
    while (*(volatile int *)&g_game_clock < next + 2) {
    }
    next = next + 2;
  }
}

/** @brief (not yet identified)
 *  @note DOS VA 0x239d8, 383 bytes. */
SpriteSound * sounds_239d8(int param_1,int param_2,char *param_3)

{
  char *pcVar9;
  int iVar8;
  SpriteSound *pSVar7;
  undefined1 uVar6;
  bool bVar5;
  int iVar4;
  int iVar3;
  int iVar2;
  signed char cVar1;
  
  if (!(g_audio_enabled)) {
    return (SpriteSound *)0x0;
  }
  iVar2 = *(int *)(param_1 + 4);
  iVar3 = *(int *)(param_1 + 8);
  iVar8 = -1;
  iVar4 = *(int *)(param_1 + 0xc);
  if (g_ambient_sample_a == 0) {
    iVar8 = 0;
  }
  else {
    if (g_ambient_sample_b != 0) {
      bVar5 = sound_is_playing(g_ambient_sample_a);
      if (!bVar5) {
        iVar8 = 0;
      }
      bVar5 = sound_is_playing(g_ambient_sample_b);
      if (bVar5) goto sounds_loop_23a6a;
    }
    iVar8 = 1;
  }
sounds_loop_23a6a:
  if (iVar8 == -1) {
    return (SpriteSound *)0x0;
  }
  pSVar7 = (SpriteSound *)_ncalloc(0x88,"sprite sound",soundSource,0x99c);
  if (pSVar7 != (SpriteSound *)0x0) {
    (&g_ambient_sample_a)[iVar8] = (int)pSVar7;
    *(undefined4 *)pSVar7 = 0xffffffff;
    *(undefined4 *)&pSVar7->field_0x44 = 0xffffffff;
    *(undefined4 *)&pSVar7->field_0x4c = 0;
    iVar8 = param_2 + -0x1c;
    *(undefined4 *)&pSVar7->field_0x50 = 0;
    *(int *)&pSVar7->field_0x48 = iVar8;
    if (iVar4 != 0) {
      uVar6 = 6;
    }
    else {
      uVar6 = 3;
    }
    *(undefined4 *)&pSVar7->field_0x58 = 1;
    pcVar9 = (char *)(&pSVar7->field_0x78);
    pSVar7->field_0x5c = uVar6;
    do {
      cVar1 = *param_3;
      *pcVar9 = cVar1;
      if (!(cVar1)) break;
      cVar1 = param_3[1];
      param_3 = param_3 + 2;
      pcVar9[1] = cVar1;
      pcVar9 = pcVar9 + 2;
    } while (!!(cVar1));
    *(int *)&pSVar7->field_0x60 = iVar8;
    *(int *)&pSVar7->field_0x64 = iVar8;
    iVar4 = g_sound_volume;
    *(int *)&pSVar7->field_0x68 = iVar8;
    *(int *)&pSVar7->field_0x74 = param_1 + 0x14;
    *(int *)&pSVar7->field_0x70 = param_1 + 0x14;
    *(int *)&pSVar7->field_0x54 = (((iVar3 * 0x7fff) / 100) * iVar4) / 0x7fff;
    if (iVar2 != 2) {
      pSVar7->field_0x58 = pSVar7->field_0x58 | 2;
    }
    g_playing_samples = (undefined4)((Menu *)lists_push_front((void *)g_playing_samples,pSVar7));
    sounds_sound_confused();
  }
  return pSVar7;
}

extern char * PTR_s_futility_rac_00102f8c;
/** @brief Play an SFX **by VM sound id** ([§2](#2-the-vm-sound-id-table)) and wait for it (Esc cancels)
 *  @see docs/engine/sound.md
 *  @note DOS VA 0x23b58, 116 bytes. */
void sounds_futility_rac(int param_1)

{
  bool bVar1;
  int iVar2;
  Menu *self;
  uint uVar3;
  
  iVar2 = 0;
  while (param_1 != *(int *)((int)&g_sound_futility_codes + iVar2)) {
    iVar2 = iVar2 + 8;
    if (0x1df < iVar2) {
      return;
    }
  }
  self = (Menu *)sound_play_sample(*(int *)((int)&g_sound_futility_codes + iVar2), *(undefined4 *)((int)&PTR_s_futility_rac_00102f8c + iVar2),0,0, g_sound_volume);
  if (self != (Menu *)0x0) {
    do {
      newwins_run_window_events(&g_main_window,9);
      sprite_2769f();
      uVar3 = key_read();
      if (uVar3 == 0x1b) break;
      bVar1 = sound_is_playing(self);
    } while (bVar1);
    sound_free_sample(self);
  }
  return;
}
