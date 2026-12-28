/** @file sounds_opt.cpp
 *  @brief Sound mixer on top of the HMI SOS driver: effects, voices, the ambient track, and the volume/palette fades.
 *  @note [asm] DOS STTNG.OVL 0x21c24..0x23bcc (..\lib\sounds.cpp).
 *  @compile optimised
 *  @cflags -5s -onatx -s -j
 *
 *  A sample is a AudioSample followed by its data. Up to four play at once, one per driver slot. Each slot has two 64 KB buffers that the
 *  mixer (sounds_service, called from the game's loops) fills and the driver's callback submits in turn, so a voice file is read and
 *  decoded while it plays. The ambient track is a normal stream, or one looping driver sample ("Direct") when it fits in memory.
 */

#include "exit_codes.h"
#include "minmax.h"
#include "codes.h"
#include "keys.h"
#include "clock.h"
#include "platform.h"
#include "types.h"
#include "dos_audio.h"
#include "trace.h"
#include "newwins.h"
#include "palette.h"
#include <ctype.h>
#include <string.h>
#include "lists.h"
#include "awaycurs.h"
#include "cpputils.h"
#include "crt.h"
#include "lowlevel.h"
#include "resmgr.h"
#include "sounds.h"
#include "sprite.h"
#include "sttng.h"
#include "util.h"
#define BITS_8 8
#define BITS_16 16
#define SILENCE_8 0x80                   /**< the middle of an 8 bit sample */
#define SPRITE_SOUND_HEADER 0x1c         /**< a sound inside a sprite file: bytes before its samples */
enum SoundSetup { MixerBufferBytes = 0x1000, MixerRate = 22050, AmbientSampleId = 0x14, AmbientStreamId = 601, AdpcmRatio = 4 /* an ADPCM byte is two 16 bit samples */, SilenceBytes = 0x80 };
#define PAN_LAST 0xffff
#define PAN_CENTRED 0x7fff
#define SOUND_CUE_SLOTS 60              /**< entries of g_sound_cues */
#define ADPCM_FIRST_STEP 7             /**< the smallest quantiser step of IMA ADPCM */

/** A sample known to the mixer; its data buffer usually follows it. */
struct AudioSample {
    int   slot;                         /**< +0x00 driver slot, -1 = none (a Direct sample: its driver handle) */
    SampleDecoderState decode;          /**< +0x04 */
    SampleDecoderState decode_copy;     /**< +0x14 the second channel's state (stereo) */
    SampleDecoderState loop_decode;     /**< +0x24 both states at the loop point */
    SampleDecoderState loop_decode_copy;
    int   resource;                     /**< +0x44 open file, -1 = all of it is in memory */
    int   length;                       /**< +0x48 bytes in the file */
    int   buffered;                     /**< +0x4c bytes of it handed to the driver */
    int   loop_offset;                  /**< +0x50 where a loop starts again */
    int   volume;                       /**< +0x54 */
    int   format;                       /**< +0x58 SampleFormat bits */
    char  state;                        /**< +0x5c SampleState */
    char  _pad5d[3];
    int   buffer_size;                  /**< +0x60 */
    int   remaining;                    /**< +0x64 bytes in the buffer not yet handed on */
    int   position;                     /**< +0x68 */
    int   reserved6c;
    char *read;                         /**< +0x70 next byte in the buffer */
    char *buffer;                       /**< +0x74 */
    char  filename[16];                 /**< +0x78 */
};
typedef char CheckDosSampleSize[DOS_SIZE(AudioSample, 0x88) ? 1 : -1];

enum SampleFormat { FormatAdpcm = 1, FormatMono = 2, FormatVoice = 4 };
enum SampleState {
    Stopped = 0, Ready = 1, Playing = 2, Queued = 3,
    LoopReady = 4, LoopPlaying = 5, LoopQueued = 6,
    Direct = 7                          /* one looping driver sample, not mixed */
};
enum {
    SlotCount = 4,
    SlotBufferBytes = 0x10000,          /* decoded bytes per driver buffer */
    VoiceBufferBytes = 0x8000,          /* read-ahead of sound_open_stream */
    AmbientBufferBytes = 0x10000,
    MaxResidentAmbient = 0x510e0,       /* a longer ambient track is streamed */
    MaxVolume = 0x7fff,
    FadeSteps = 0x11
};

/** List node of g_playing_samples. */
struct SoundNode { AudioSample *sample; ListNode *prev; ListNode *next; };
/** A one-off sound of the script VM: id and file name. */
struct SoundCue { int id; char *name; };

extern "C" int g_game_clock;   /* used by CLOCK_NOW */
/* ---- settings from STTNG.INI ---- */
extern int g_sound_port;  /**< DOS 0x102aac: Port= */
extern int g_sound_irq;  /**< DOS 0x102ab0: IRQ= */
extern int g_sound_dma;  /**< DOS 0x102ab4: DMA= */
extern int g_music_volume;  /**< DOS 0x102ac0: VolMusic=, 0..0x7fff */
extern int g_sound_volume;  /**< DOS 0x102ac4: VolSound=, 0..0x7fff */
extern int g_sound_driver_id;  /**< DOS 0x189554: HMI driver id of Audio=, 0 = none */
extern char g_sound_enabled;  /**< DOS 0x189558: Sound= and a working driver */
extern char g_ambient_enabled;  /**< DOS 0x189559: Music= */
extern char g_voices_on;  /**< DOS 0x18955a: Voices= */
extern char g_install_path[];  /**< DOS 0x189560: Path= */
extern char g_cd_path[];  /**< DOS 0x1895f0: CD= */
extern NewwinsWindow g_main_window;  /* ---- variables of this module ---- */
typedef void (__far *FarFunction)(void);
extern int   g_pan_enabled;             /**< DOS 0x102f80: new voices get the pan below */
extern int   g_next_pan;                /**< DOS 0x102f84: pan of the next voice; 0x7fff = centre */
extern SoundCue g_sound_cues[SOUND_CUE_SLOTS];       /**< DOS 0x102f88: script VM sounds 500-559 */
extern int   g_mixer_busy;              /**< DOS 0x18ee74: guards sounds_service against itself */
extern ListNode *g_playing_samples;    /**< DOS 0x18ee78: every sample that plays or waits */
extern char  g_ambient_name[14];        /**< DOS 0x18ee7c: file of the ambient track, kept while it is switched off */
extern signed char g_ambient_loops;     /**< DOS 0x18ee8a */
extern int   g_ambient_loop_offset;     /**< DOS 0x18ee8c */
extern int   g_ambient_volume;          /**< DOS 0x18ee90 */
extern AudioSample *g_ambient_sample;     /**< DOS 0x18ee94 */
extern AudioSample *g_sprite_samples[2];  /**< DOS 0x18ee98: the two channels for sounds inside sprites */
extern byte  g_timer_lock_start;        /**< DOS 0x18eea0 */
extern byte  g_sound_driver_up;         /**< DOS 0x18eea1: sounds_timer_tick may call the driver */
extern byte  g_timer_lock_end;          /**< DOS 0x18eea2 */
extern byte  g_streamer_lock_start;     /**< DOS 0x18eea3 */
extern _SOS_CAPABILITIES g_sound_caps;    /**< DOS 0x18eea4 */
extern int   g_sound_driver;            /**< DOS 0x18ef10: HMI driver handle */
extern char  g_slot_buffers[4][2][0x10000]; /**< DOS 0x18ef14 */
extern int   g_slot_handles[4];         /**< DOS 0x20ef14: driver sample of each slot, -1 = none */
extern signed char g_free_slots[4];     /**< DOS 0x20ef24: stack of free slot numbers */
extern int   g_free_slot_count;         /**< DOS 0x20ef28 */
extern FarFunction g_driver_fill;           /**< DOS 0x20ef2c: the driver's fill handler */
extern int   g_movie_sound_driver;      /**< DOS 0x20ef34: copy of g_sound_driver for the movie player */
extern _SOS_START_SAMPLE g_slot_requests[4][2]; /**< DOS 0x20ef38: one per slot buffer */
extern char  g_silence[0x100];          /**< DOS 0x20f2d8: played when no data is ready */
extern byte  g_streamer_lock_end;       /**< DOS 0x20f3d8 */
extern int   g_volume_fade;             /**< DOS 0x20f3dc: 0 none, 1 in, 2 out */
extern int   g_volume_level;            /**< DOS 0x20f3e0: 0..FadeSteps */
extern int   g_palette_level;           /**< DOS 0x20f3e4: 0..FadeSteps */
extern byte  g_faded_palette[0x300];    /**< DOS 0x20f3e8 */
extern "C" int   g_display_busy;         /**< DOS 0x151358: nonzero while lowlevel.asm draws or writes the palette */
extern "C" int   g_palette_fade;            /**< DOS 0x15135c: 0 none, 1 in, 2 out */

/* ---- globals ---- */
class NewwinsWindow;
void  sttng_fatal_error(int code, ...);

void streamer_code_start(void);
void streamer_code_end(void);
void timer_code_start(void);
void __far __cdecl sounds_stream_callback(WORD driver, WORD reason, WORD sample);

/** @brief Locks the streaming code and data (0x18eea3-0x20f3d8) in physical memory for the interrupt handler.
 *  @note [asm] DOS VA 0x21c24, 49 bytes. */
void sounds_lock_streamer(void)
{
    lock_code_region((void *)streamer_code_start, (char *)streamer_code_end - (char *)streamer_code_start);
    lock_data_region(&g_streamer_lock_start, &g_streamer_lock_end - &g_streamer_lock_start);
}

/** @brief Undoes sounds_lock_streamer.
 *  @note [asm] DOS VA 0x21c58, 49 bytes. */
void sounds_unlock_streamer(void)
{
    unlock_code_region((void *)streamer_code_start, (char *)streamer_code_end - (char *)streamer_code_start);
    unlock_data_region(&g_streamer_lock_start, &g_streamer_lock_end - &g_streamer_lock_start);
}

/** @brief Sample format from the file extension: xxC is ADPCM, Mxx an effect (mono), Vxx a voice (mono, half volume).
 *  @note [asm] DOS VA 0x21c8c, 100 bytes. Mac 0x100000. */
char sounds_format_of_name(char *name)
{
    char format = 0;
    int last = strlen(name) - 1;
    int first;                          /* of the extension */

    if (tolower(name[last]) == 'c')
        format = FormatAdpcm;
    first = last - 2;
    if (tolower(name[first]) == 'm')
        format |= FormatMono;
    first = last - 2;
    if (tolower(name[first]) == 'v')
        format |= FormatVoice | FormatMono;
    return format;
}

/** @brief Starts the HMI digital driver configured in STTNG.INI at 22050 Hz and marks the four sample slots free.
 *  The driver file is looked for in the install directory, then on the CD.
 *  @return 0, or -1 without a sound card.
 *  @note [asm] DOS VA 0x21cf0, 501 bytes. */
int sounds_init(void)
{
  int i;
  _SOS_HARDWARE hardware;
  _SOS_INIT_DRIVER init;
  int error;

  sounds_lock_timer();
  g_sound_driver_up = 0;
  timer_set_callback(sounds_timer_tick);
  if (!g_sound_driver_id) {
    g_sound_enabled = 0;
    g_ambient_enabled = 0;
    g_voices_on = 0;
    return -1;
  }
  sounds_lock_streamer();
  hardware.wPort = g_sound_port;
  init.wBufferSize = MixerBufferBytes;
  init.lpBuffer = 0;
  init.wAllocateBuffer = 1;
  init.wSampleRate = MixerRate;
  hardware.wIRQ = g_sound_irq;
  hardware.wDMA = g_sound_dma;
  init.lpFillHandler = 0;
  init.lpDriverMemory = 0;
  init.lpTimerMemory = 0;
  init.wTimerID = 0;
  sosDIGIInitSystem((LPSTR)g_install_path, 0);
  error = sosDIGIInitDriver(g_sound_driver_id, (_SOS_HARDWARE __far *)&hardware, (_SOS_INIT_DRIVER __far *)&init, (LPWORD)&g_sound_driver);
  if (error != 0) {
    sosDIGIUnInitSystem();
    sosDIGIInitSystem((LPSTR)g_cd_path, 0);
    error = sosDIGIInitDriver(g_sound_driver_id, (_SOS_HARDWARE __far *)&hardware, (_SOS_INIT_DRIVER __far *)&init, (LPWORD)&g_sound_driver);
    if (error != 0) {
      sttng_fatal_error(EXIT_SOUND_ERROR, "sosDIGIInitDriver", error);
    }
  }
  g_movie_sound_driver = g_sound_driver;
  if (sosDIGIGetDeviceCaps(g_sound_driver, (LPSOSDEVICECAPS)&g_sound_caps) != 0) {
    return -1;
  }
  sosDIGILockMemory();
  g_driver_fill = init.lpFillHandler;
  g_sound_driver_up = 1;
  for (i = 0; i < SlotCount; i++) {
    g_free_slots[i] = i;
    g_slot_handles[i] = -1;
  }
  g_free_slot_count = SlotCount;
  if (g_sound_caps.wBitsPerSample == BITS_8) {
    memset(g_silence, SILENCE_8, sizeof(g_silence));
  }
  else {
    memset(g_silence, 0, sizeof(g_silence));
  }
  return 0;
}

/** @brief Stops the sound driver and unlocks its memory.
 *  @note [asm] DOS VA 0x21ee8, 107 bytes. */
void sounds_shutdown(void)
{
    int error;

    timer_set_callback(0);
    sounds_unlock_timer();
    if (g_sound_driver_up && g_sound_driver_id != 0) {
        sosDIGIUnLockMemory();
        error = sosDIGIUnInitDriver(g_sound_driver, 1, 1);
        if (error != 0)
            sttng_fatal_error(EXIT_SOUND_ERROR, "sosDIGIUnInitDriver", error);
        if (error != 0)
            sttng_fatal_error(EXIT_SOUND_ERROR, "sosDIGIUnInitSystem", error);
        sounds_unlock_streamer();
    }
}

/** @brief Loads a whole sound file into memory, ready for sound_play.
 *  @param decode nonzero: expand ADPCM now (4 times the size) instead of while playing. @param loop nonzero: it repeats when played.
 *  @return the sample, or 0.
 *  @note [asm] DOS VA 0x21f54, 610 bytes. */
AudioSample *sound_load_sample(char *filename, char decode, signed char loop)
{
  int size;
  int format;
  AudioSample *sample;
  int resource;
  SampleDecoderState state[2];  /* the decoder expects the second channel's after the first */
  void *packed;

  if (g_sound_enabled == (char)0) {
    return 0;
  }
  resource = resmgr_stream_open(filename, &size);
  if (resource < 0) {
    return 0;
  }
  format = sounds_format_of_name(filename);
  if (decode && (format & FormatAdpcm)) {
    sample = (AudioSample *)mem_alloc(size * 4 + sizeof(AudioSample), filename, "..\\lib\\sounds.cpp", 0x231);
    if (sample == 0) {
      return 0;
    }
    sample->buffer = (char *)(sample + 1);
    packed = mem_alloc(size, "tmp", "..\\lib\\sounds.cpp", 0x236);
    if (packed == 0) {
      mem_free(sample, "..\\lib\\sounds.cpp", 0x238);
      return 0;
    }
    resmgr_stream_read(resource, packed, size);
    size *= AdpcmRatio;
    state[0].step_index = 0;
    state[0].step = ADPCM_FIRST_STEP;
    state[0].predictor = 0;
    state[0].on_low_nibble = 0;
    state[0].sample_bits = g_sound_caps.wBitsPerSample == BITS_8 ? BITS_8 : BITS_16;
    if (format & FormatMono) {
      adpcm_decode_mono(packed, sample->buffer, size, state);
    }
    else {
      state[1] = state[0];
      adpcm_decode_stereo(packed, sample->buffer, size, state);
    }
    mem_free(packed, "..\\lib\\sounds.cpp", 0x250);
  }
  else {
    sample = (AudioSample *)mem_alloc(size + sizeof(AudioSample), filename, "..\\lib\\sounds.cpp", 0x256);
    if (sample == 0) {
      return 0;
    }
    sample->buffer = (char *)(sample + 1);
    resmgr_stream_read(resource, sample->buffer, size);
  }
  resmgr_stream_close(resource);
  sample->slot = -1;
  sample->resource = -1;
  sample->format = format;
  sample->length = size;
  sample->buffered = 0;
  sample->loop_offset = 0;
  sample->state = loop ? LoopReady : Ready;
  if (sample->format & FormatVoice) {
    sample->volume = g_sound_volume >> 1;
  }
  else {
    sample->volume = g_sound_volume;
  }
  sample->buffer_size = size;
  sample->remaining = size;
  sample->position = 0;
  sample->read = sample->buffer;
  strcpy(sample->filename, filename);
  return sample;
}

/** @brief Stops a sample, returns its driver slot, closes its resource and frees it.
 *  @note [asm] DOS VA 0x221b8, 370 bytes. */
void sound_free_sample(AudioSample *handle)
{
    AudioSample *sample;

    if (g_sound_enabled == (char)0)
        return;
    if (handle == 0) {
        mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Tried to unload null sound ptr.\n", "..\\lib\\sounds.cpp", 0x285);
        return;
    }
    sample = handle;
    if (sample == g_sprite_samples[0])
        g_sprite_samples[0] = 0;
    else if (sample == g_sprite_samples[1])
        g_sprite_samples[1] = 0;
    if (sample->state == (char)Direct) {
        sosDIGIStopSample(g_sound_driver, sample->slot);
        unlock_data_region(sample, sample->length + sizeof(AudioSample) + sizeof(_SOS_START_SAMPLE));
    } else if (sample->slot != -1) {
        sosDIGIStopSample(g_sound_driver, g_slot_handles[sample->slot]);
        g_slot_requests[sample->slot][0].wSampleID = -1;
        g_slot_requests[sample->slot][0].sampleIsLast = 1;
        g_slot_requests[sample->slot][1].wSampleID = -1;
        g_slot_requests[sample->slot][1].sampleIsLast = 1;
        g_free_slots[g_free_slot_count++] = sample->slot;
        g_slot_handles[sample->slot] = -1;
    }
    g_playing_samples = lists_remove(g_playing_samples, sample);
    if (sample->resource != -1)
        resmgr_stream_close(sample->resource);
    mem_free(sample, "..\\lib\\sounds.cpp", 0x2ad);
}

/** @brief File name of a sample.
 *  @note [asm] DOS VA 0x2232c, 8 bytes; [dec] Mac 0x1007a0. */
char *sound_name(AudioSample *sample)
{
#if defined(PLATFORM_MAC)
    return (char *)sample + 0x8c;
#else
    return sample->filename;
#endif
}

/** @brief Starts a loaded sample from its beginning at the given volume (queued for the mixer, or directly for a Direct sample).
 *  @note [asm] DOS VA 0x22350, 289 bytes. */
void sound_play(AudioSample *handle, int volume)
{
    AudioSample *sample;

    if (g_sound_enabled == (char)0)
        return;
    if (handle == 0) {
        mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Tried to play null sound ptr.\n", "..\\lib\\sounds.cpp", 0x2c5);
        return;
    }
    sample = handle;
    sample->volume = volume;
    WATCH_SOUND(sample->filename, volume);
    switch (sample->state) {
    case Playing:
        sound_stop(handle);
        sample->state = Ready;
    case Ready:
        sample->position = 0;
        {
            int left = sample->length;
            if (left != sample->buffer_size)
                left = 0;
            sample->remaining = left;
        }
        sample->state = Queued;
        g_playing_samples = lists_push_front(g_playing_samples, handle);
        break;
    case LoopPlaying:
        sound_stop(handle);
        sample->state = LoopReady;
    case LoopReady:
        sample->position = 0;
        {
            int left = sample->length;
            if (left != sample->buffer_size)
                left = 0;
            sample->remaining = left;
        }
        sample->state = LoopQueued;
        g_playing_samples = lists_push_front(g_playing_samples, handle);
        break;
    case Direct:
        sample->slot = sosDIGIStartSample(g_sound_driver, (_SOS_START_SAMPLE __far *)(sample + 1));
        break;
    }
    if (sample->resource != -1)
        resmgr_stream_seek(sample->resource, sample->loop_offset, 0);
    sounds_service();
}

/** @brief Stops a sample, returns its driver slot and leaves it ready to play again.
 *  @note [asm] DOS VA 0x22474, 321 bytes. */
void sound_stop(AudioSample *handle)
{
    AudioSample *sample;

    if (g_sound_enabled == (char)0)
        return;
    if (handle == 0) {
        mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Tried to stop a NULL sound ptr.\n", "..\\lib\\sounds.cpp", 0x30e);
        return;
    }
    sample = handle;
    if (sample->state == (char)Direct) {
        sosDIGIStopSample(g_sound_driver, sample->slot);
        sample->slot = -1;
    } else {
        if (sample->slot != -1) {
            sosDIGIStopSample(g_sound_driver, g_slot_handles[sample->slot]);
            g_slot_requests[sample->slot][0].wSampleID = -1;
            g_slot_requests[sample->slot][0].sampleIsLast = 1;
            g_slot_requests[sample->slot][1].wSampleID = -1;
            g_slot_requests[sample->slot][1].sampleIsLast = 1;
            g_free_slots[g_free_slot_count++] = sample->slot;
            g_slot_handles[sample->slot] = -1;
            sample->slot = -1;
        }
        switch (sample->state) {
        case Ready: case Playing: case Queued:
            sample->state = Ready;
            break;
        case LoopReady: case LoopPlaying: case LoopQueued:
            sample->state = LoopReady;
            break;
        }
    }
    g_playing_samples = lists_remove(g_playing_samples, sample);
}

/** @brief Whether a sample is still playing; a sample whose data has run out is stopped (and still reported as playing once).
 *  @note [asm] DOS VA 0x225b8, 194 bytes. */
char sound_is_playing(AudioSample *handle)
{
    AudioSample *sample;
    char playing;

    if (g_sound_enabled == (char)0 || handle == 0)
        return 0;
    sample = handle;
    playing = 0;
    if (sample->state == (char)Direct) {
        playing = sosDIGISampleDone(g_sound_driver, sample->slot) == 0;
    } else if (sample->slot != -1) {
        playing = sosDIGISampleDone(g_sound_driver, g_slot_handles[sample->slot]) == 0;
        if (playing && sample->state == (char)Playing) {
            int position = sosDIGIGetBytesProcessed(g_sound_driver, g_slot_handles[sample->slot]);
            if (position >= ((sample->format & FormatAdpcm) ? sample->length * AdpcmRatio : sample->length))
                sound_stop(sample);
        }
    }
    return playing;
}

/** @brief Pans new voices by the speaker's place on the screen from now on.
 *  @note [asm] DOS VA 0x2267c, 25 bytes. */
void sounds_enable_pan(void)
{
    g_pan_enabled = 1;
    g_next_pan = PAN_CENTRED;
}

/** @brief Plays new voices centred.
 *  @note [asm] DOS VA 0x22698, 22 bytes. */
void sounds_disable_pan(void)
{
    g_pan_enabled = 0;
    g_next_pan = PAN_CENTRED;
}

/** @brief Sets a playing sample's pan (0 left .. 0xffff right), or that of the next voice when no sample is given.
 *  @note [asm] DOS VA 0x226b0, 86 bytes. */
void sound_set_pan(AudioSample *handle, uint pan)
{
    AudioSample *sample;
    int id;

    if (g_sound_enabled == (char)0)
        return;
    if (pan > PAN_LAST)
        pan = PAN_LAST;
    if (handle == 0) {
        g_next_pan = pan;
        return;
    }
    sample = handle;
    if (sample->state == (char)Direct) {
        id = sample->slot;
    }
    else {
        if (sample->slot == -1)
            return;
        id = g_slot_handles[sample->slot];
    }
    sosDIGISetPanLocation(g_sound_driver, id, pan);
}

/** @brief Opens a sound file and plays it while it is read (32 KB at a time): every voice line and most effects.
 *  @param cue not used. @param loop nonzero: repeat from loop_offset. @param volume 0..0x7fff.
 *  @return the sample, or 0.
 *  @note [asm] DOS VA 0x22708, 285 bytes. */
AudioSample *sound_open_stream(int cue, char *name, signed char loop, int loop_offset, int volume)
{
    AudioSample *sample;
    int resource;
    int size;
    int length;

    if (*(byte *)&g_sound_enabled == (byte)0)   /* the cast keeps the original's registers: every plain form compiles differently */
        return 0;
    resource = resmgr_stream_open(name, &length);
    if (resource < 0)
        return 0;
    size = MIN(length, VoiceBufferBytes);
    size += sizeof(AudioSample);
    sample = (AudioSample *)mem_alloc(size, name, "..\\lib\\sounds.cpp", 0x3a5);
    if (sample == 0)
        return 0;
    sample->slot = -1;
    sample->resource = resource;
    sample->length = length;
    sample->buffered = 0;
    sample->state = loop ? LoopQueued : Queued;
    sample->format = sounds_format_of_name(name);
    sample->position = 0;
    sample->buffer_size = size - sizeof(AudioSample);
    sample->volume = volume;
    sample->buffer = (char *)(sample + 1);
    sample->remaining = 0;
    sample->read = (char *)(sample + 1);
    strcpy(sample->filename, name);
    sample->loop_offset = loop_offset;
    WATCH_SOUND(name, volume);
    g_playing_samples = lists_push_front(g_playing_samples, sample);
    sounds_service();
    sounds_service();           /* the first call fills the first buffers, this one reads on */
    return sample;
}

/** @brief Changes the ambient track; nothing happens when the same file is already playing.
 *  @param repeat nonzero: loop from loop_offset. @param volume 0..0x7fff, scaled by the music volume.
 *  @note [asm] DOS VA 0x22828, 1212 bytes. */
void sounds_load_ambient_track(char *filename, char repeat, int loop_offset, int volume)
{
  void *handle;  /* the sample, as the other functions take it */
  long size;
  int sample_bytes;
  void *packed;
  int resource;
  long format;
  _SOS_START_SAMPLE *request;
  int bytes;
  AudioSample *sample;
  int file_size;

  if (strcmp(g_ambient_name, filename) == 0 && sounds_ambient_playing()) {
    return;
  }
  strcpy(g_ambient_name, filename);
  g_ambient_loops = repeat;
  g_ambient_loop_offset = loop_offset;
  g_ambient_volume = volume;
  if (*filename == (char)0 || g_ambient_enabled == (char)0 || g_sound_enabled == (char)0) {
    return;
  }
  if (g_ambient_sample) {
    sound_free_sample(g_ambient_sample);
    g_ambient_sample = 0;
  }
  resource = resmgr_stream_open(filename, &file_size);
  if (resource < 0) {
    return;
  }
  WATCH_SOUND(filename, volume);
  format = sounds_format_of_name(filename);
  size = file_size * ((format & FormatAdpcm) ? AdpcmRatio : 1);
  if (size > MaxResidentAmbient) {
    bytes = file_size;
    if (bytes >= AmbientBufferBytes) {
      bytes = AmbientBufferBytes;
    }
    bytes += sizeof(AudioSample);
    handle = mem_alloc(bytes, filename, "..\\lib\\sounds.cpp", 0x3f6);
    sample = (AudioSample *)handle;
    if (handle == 0) {
      return;
    }
    sample->slot = -1;
    sample->resource = resource;
    sample->length = file_size;
    sample->buffered = 0;
    sample->state = repeat ? LoopQueued : Queued;
    sample->format = sounds_format_of_name(filename);
    sample->position = 0;
    sample->remaining = 0;
    sample->volume = volume * g_music_volume / MaxVolume;
    sample->buffer = (char *)(sample + 1);
    sample->read = (char *)(sample + 1);
    sample->buffer_size = bytes - sizeof(AudioSample);
    strcpy(sample->filename, filename);
    sample->loop_offset = loop_offset;
    g_playing_samples = lists_push_front(g_playing_samples, sample);
    sounds_service();
    g_ambient_sample = sample;
    return;
  }
  sample_bytes = size + sizeof(AudioSample);
  handle = mem_alloc(size + sizeof(AudioSample) + sizeof(_SOS_START_SAMPLE), filename, "..\\lib\\sounds.cpp", 0x415);
  sample = (AudioSample *)handle;
  if (handle == 0) {
    return;
  }
  sample->slot = -1;
  sample->resource = -1;
  sample->length = size;
  sample->state = Direct;
  sample->buffered = size;
  sample->format = format;
  sample->volume = volume * g_music_volume / MaxVolume;
  sample->buffer_size = sample_bytes - sizeof(AudioSample);
  sample->buffer = (char *)(sample + 1) + sizeof(_SOS_START_SAMPLE);
  sample->position = 0;
  sample->remaining = 0;
  sample->read = (char *)(sample + 1) + sizeof(_SOS_START_SAMPLE);
  strcpy(sample->filename, filename);
  sample->loop_offset = loop_offset;
  if (format & FormatAdpcm) {
    packed = mem_alloc(file_size, filename, "..\\lib\\sounds.cpp", 0x42c);
    if (packed == 0) {
      mem_free(handle, "..\\lib\\sounds.cpp", 0x42e);
      return;
    }
    resmgr_stream_read(resource, packed, file_size);
    sample->decode.step_index = 0;
    sample->decode.step = ADPCM_FIRST_STEP;
    sample->decode.predictor = 0;
    sample->decode.on_low_nibble = 0;
    sample->decode.sample_bits = g_sound_caps.wBitsPerSample == BITS_8 ? BITS_8 : BITS_16;
    if (format & FormatMono) {
      adpcm_decode_mono(packed, sample->buffer, size, &sample->decode);
    }
    else {
      sample->decode_copy = sample->decode;
      adpcm_decode_stereo(packed, sample->buffer, size, &sample->decode);
    }
    mem_free(packed, "..\\lib\\sounds.cpp", 0x442);
  }
  else {
    resmgr_stream_read(resource, sample->buffer, size);
  }
  lock_data_region(sample, sample_bytes + sizeof(_SOS_START_SAMPLE));
  resmgr_stream_close(resource);
  request = (_SOS_START_SAMPLE *)(1 + sample);
  memset(request, 0, sizeof(_SOS_START_SAMPLE));
  if (sample->format & FormatMono) {
    request->wChannel = _CENTER_CHANNEL;
    request->wSampleFlags |= _VOLUME;
  }
  else {
    request->wChannel = _INTERLEAVED;
    request->wSampleFlags |= _VOLUME;
    if (g_sound_caps.wChannels == 0) {
      request->wSampleFlags = request->wSampleFlags | _STEREOTOMONO;
    }
  }
  request->wVolume = sample->volume;
  if (repeat) {
    request->wLoopCount = -1;
    request->wSampleFlags |= _LOOPING;
  }
  else {
    request->wLoopCount = 0;
  }
  request->lpCallback = 0;
  request->wSamplePort = 0;
  request->wSampleID = AmbientSampleId;
  request->lpSamplePtr = (LPSTR)sample->buffer;
  request->dwSampleSize = g_sound_caps.wBitsPerSample == BITS_8 ? sample->buffer_size / 2 : sample->buffer_size;
  sample->slot = sosDIGIStartSample(g_sound_driver, (_SOS_START_SAMPLE __far *)request);
  g_ambient_sample = sample;
}

/** @brief Turns the ambient track off (0) or on again (1) at the current music volume.
 *  @note [asm] DOS VA 0x22ce4, 362 bytes. */
void sounds_enable_ambient(char enable)
{
    if (!g_ambient_enabled)
        return;
    switch (enable) {
    case AMBIENT_OFF:
        if (g_ambient_sample != 0) {
            if (g_ambient_sample->state == (char)Direct) {
                sound_stop(g_ambient_sample);
                g_ambient_sample->slot = -1;
            }
            else {
                sound_free_sample(g_ambient_sample);
                g_ambient_sample = 0;
            }
        }
        break;
    case AMBIENT_ON:
        if (g_ambient_name[0] != (char)0) {
            if (g_ambient_sample != 0) {
                if (g_ambient_sample->state == (char)Direct) {
                    _SOS_START_SAMPLE *request = (_SOS_START_SAMPLE *)(g_ambient_sample + 1);
                    request->wSampleFlags |= _VOLUME;
                    request->wVolume = g_ambient_volume * g_music_volume / MaxVolume;
                    WATCH_SOUND(g_ambient_name, g_ambient_volume);
                    g_ambient_sample->slot = sosDIGIStartSample(g_sound_driver, (_SOS_START_SAMPLE __far *)request);
                }
                else {
                    sound_free_sample(g_ambient_sample);
                    g_ambient_sample = sound_open_stream(AmbientStreamId, g_ambient_name, g_ambient_loops, g_ambient_loop_offset,
                                                         g_ambient_volume * g_music_volume / MaxVolume);
                }
            }
            else {
                g_ambient_sample = sound_open_stream(AmbientStreamId, g_ambient_name, g_ambient_loops, g_ambient_loop_offset,
                                                     g_ambient_volume * g_music_volume / MaxVolume);
            }
        }
        break;
    }
}

/** @brief Whether the ambient track is playing.
 *  @note [asm] DOS VA 0x22e50, 32 bytes. Mac 0x1010c4. */
char sounds_ambient_playing(void)
{
    if (g_ambient_enabled == (char)0 || g_ambient_sample == 0)
        return 0;
    return sound_is_playing(g_ambient_sample);
}

/** @brief Decodes the sample's next data into its free driver buffer, then reads the next part of the file (going back to the loop
 *         offset at the end of a looping sample). A plain sample that has finished gives its slot back.
 *  @return 1 while the sample goes on, 0 when no buffer is free or it has ended.
 *  @note [asm] DOS VA 0x22e70, 954 bytes. */
int sounds_fill_playback_buffer(AudioSample *sample)
{
  _SOS_START_SAMPLE *request;
  char *buffer;
  int out_bytes;
  int in_bytes;
  int before_loop;

  void (*decode)(void *from, void *to, int bytes, void *state);
  if (sample->slot == -1) {
    return 0;
  }
  if (g_slot_requests[sample->slot][0].wSampleID == -1) {
    request = &g_slot_requests[sample->slot][0];
    buffer = g_slot_buffers[sample->slot][0];
  }
  else {
    if (g_slot_requests[sample->slot][1].wSampleID != -1) {
      return 0;
    }
    request = &g_slot_requests[sample->slot][1];
    buffer = g_slot_buffers[sample->slot][1];
  }
  if (sample->remaining > 0) {
    if (sample->format & FormatAdpcm) {
      out_bytes = MIN(SlotBufferBytes, sample->remaining * AdpcmRatio);
      in_bytes = out_bytes / AdpcmRatio;
      if (sample->format & FormatMono) {
        decode = adpcm_decode_mono;
      }
      else {
        decode = adpcm_decode_stereo;
      }
      if (sample->state == (char)LoopPlaying || sample->state == (char)LoopQueued) {
        before_loop = sample->loop_offset - sample->buffered;
        if (before_loop >= 0 && sample->buffered + in_bytes > sample->loop_offset) {
          /* the loop point is in this part: keep the decoder's state there */
          if (!before_loop) {
            sample->loop_decode = sample->decode;
            sample->loop_decode_copy = sample->decode_copy;
            decode(sample->read, buffer, out_bytes, &sample->decode);
          }
          else {
            decode(sample->read, buffer, before_loop * AdpcmRatio, &sample->decode);
            sample->loop_decode = sample->decode;
            sample->loop_decode_copy = sample->decode_copy;
            decode(sample->read + before_loop, buffer + before_loop * AdpcmRatio, out_bytes - before_loop * AdpcmRatio, &sample->decode);
          }
        }
        else {
          decode(sample->read, buffer, out_bytes, &sample->decode);
        }
      }
      else {
        decode(sample->read, buffer, out_bytes, &sample->decode);
      }
    }
    else {
      in_bytes = MIN(SlotBufferBytes, sample->remaining);
      out_bytes = in_bytes;
      memcpy(buffer, sample->read, in_bytes);
    }
    sample->remaining -= in_bytes;
    sample->read += in_bytes;
    sample->buffered += in_bytes;
    request->sampleIsLast = (char)(sample->buffered >= sample->length);
    if (g_sound_caps.wBitsPerSample == BITS_8) {
      request->dwSampleSize = out_bytes / 2;
    }
    else {
      request->dwSampleSize = out_bytes;
    }
    request->wVolume = sample->volume;
    request->wSampleFlags |= _VOLUME;
    request->wSampleID = sample->slot;
  }
  if (sample->remaining <= 0) {
    if (sample->buffered == sample->length) {
      if (sample->state == (char)LoopPlaying) {
        if (sample->resource != -1) {
          resmgr_stream_seek(sample->resource, sample->loop_offset, 0);
        }
        else {
          sample->buffer_size = sample->length;
          sample->remaining = sample->length;
        }
        sample->read = sample->buffer;
        sample->buffered = sample->loop_offset;
        sample->decode = sample->loop_decode;
        sample->decode_copy = sample->loop_decode_copy;
      }
      else {
        if (sample->state == (char)Playing) {
          if ((g_slot_requests[sample->slot][0].wSampleID == -1 && g_slot_requests[sample->slot][1].wSampleID == -1)
                        || sosDIGISampleDone(g_sound_driver, g_slot_handles[sample->slot])) {
            sosDIGIStopSample(g_sound_driver, g_slot_handles[sample->slot]);
            g_slot_handles[sample->slot] = -1;
            g_free_slots[g_free_slot_count++] = sample->slot;
            sample->slot = -1;
            sample->state = Ready;
            g_playing_samples = lists_remove(g_playing_samples, sample);
          }
        }
        return 0;
      }
    }
    if (sample->resource != -1) {
      int bytes = MIN(sample->buffer_size, sample->length - sample->buffered);
      resmgr_stream_read(sample->resource, sample->buffer, bytes);
      sample->remaining = bytes;
      sample->read = sample->buffer;
    }
  }
  return 1;
}

/** @brief Gives a queued sample a driver slot, fills both of its buffers and starts it. Does nothing when all four slots are busy.
 *  @param state the state to enter: Playing, or LoopPlaying to loop.
 *  @note [asm] DOS VA 0x2322c, 632 bytes. */
void sounds_start_stream(AudioSample *sample, char state)
{
    ListNode *node;
    _SOS_START_SAMPLE *request;

    if (g_free_slot_count < 1) {
        node = g_playing_samples;
        while (node != 0) {
            AudioSample *other = (AudioSample *)node->data;
#if defined(FIX_1995_BUGS)
            node = node->next;      /* sound_is_playing can stop the sample, which frees its node */
            if (!sound_is_playing(other))
                sound_stop(other);
#else
            if (!sound_is_playing(other)) {
                node = node->next;
                sound_stop(other);
            }
            else {
                node = node->next;
            }
#endif
        }
        if (g_free_slot_count < 1)
            return;
    }
    sample->slot = g_free_slots[--g_free_slot_count];
    sample->buffered = 0;
    sample->read = sample->buffer;
    memset(g_slot_requests[sample->slot], 0, sizeof(_SOS_START_SAMPLE) * 2);
    request = &g_slot_requests[sample->slot][0];
    request->wSampleFlags |= _VOLUME;
    if (sample->format & FormatMono) {
        request->wChannel = _CENTER_CHANNEL;
        if (g_pan_enabled != 0) {
            request->wSamplePanSpeed = 0;
            request->wSamplePanLocation = g_next_pan;
            request->wSampleFlags |= _PANNING;
            g_next_pan = PAN_CENTRED;
        }
    }
    else {
        request->wChannel = _INTERLEAVED;
        if (g_sound_caps.wChannels == 0)
            request->wSampleFlags |= _STEREOTOMONO;
    }
    request->wVolume = sample->volume;
    if (state == (char)LoopPlaying) {
        request->wLoopCount = -1;
        request->wSampleFlags |= _LOOPING;
    }
    else {
        request->wLoopCount = 0;
    }
    request->lpCallback = sounds_stream_callback;
    request->wSamplePort = 0;
    if (sample->format & FormatAdpcm) {
        sample->decode.step_index = 0;
        sample->decode.step = ADPCM_FIRST_STEP;
        sample->decode.predictor = 0;
        sample->decode.on_low_nibble = 0;
        sample->decode.sample_bits = g_sound_caps.wBitsPerSample == BITS_8 ? BITS_8 : BITS_16;
        if (!(sample->format & FormatMono))
            sample->decode_copy = sample->decode;
        sample->loop_decode = sample->decode;
        sample->loop_decode_copy = sample->decode_copy;
    }
    request->lpSamplePtr = 0;
    request->wSampleID = -1;
    request->sampleIsLast = 1;
    g_slot_requests[sample->slot][1] = g_slot_requests[sample->slot][0];
    if (g_sound_caps.wBitsPerSample == BITS_8)
        memset(g_slot_buffers[sample->slot][0], SILENCE_8, SlotBufferBytes);
    sounds_fill_playback_buffer(sample);
    request->wSampleID = sample->slot;
    request->lpSamplePtr = (LPSTR)g_slot_buffers[sample->slot][0];
    sounds_fill_playback_buffer(sample);
    VOICE_START_BEGIN
    g_slot_handles[sample->slot] = sosDIGIStartSample(g_sound_driver, (_SOS_START_SAMPLE __far *)request);
    VOICE_START_END
    sample->state = state;
}

/** @brief Mixer service: starts queued samples and refills the buffers of playing ones. A plain sample waits while another copy of the same name plays.
 *  @note [asm] DOS VA 0x234a4, 277 bytes. */
void sounds_service(void)
{
    ListNode *node;
    ListNode *other;
    AudioSample *sample;
    char *name;

    if (g_mixer_busy != 0)
        return;
    awaycurs_idle_cursor_timer(2);
    g_mixer_busy = 1;
    node = g_playing_samples;
    while (node != 0) {
        sample = (AudioSample *)node->data;
        node = node->next;
        switch (sample->state) {
        case Stopped:
        case Ready:
        case LoopReady:
            break;
        case Queued:
            name = sound_name(sample);
            for (other = g_playing_samples; other != 0; other = other->next) {
                AudioSample *playing = (AudioSample *)other->data;
                if (playing != sample && strcmp(sound_name(playing), name) == 0) {
                    if (playing->state == (char)Playing) {
                        g_playing_samples = lists_remove(g_playing_samples, sample);
                        break;
                    }
                    if (playing->state == (char)LoopPlaying)
                        break;
                }
            }
            if (other == 0)
                sounds_start_stream(sample, Playing);
            break;
        case LoopQueued:
            sounds_start_stream(sample, LoopPlaying);
            break;
        case Playing:
        case LoopPlaying:
            if (sample->slot == -1)
                mono_print("sound confused\n");
            sounds_fill_playback_buffer(sample);
            break;
        }
#if defined(FIX_1995_BUGS)
        /* sounds_start_stream stops samples that have ended when it needs a slot.  When the next one was among them, its node is freed: the
         * rest is served the next time. */
        for (other = g_playing_samples; other != 0 && other != node; other = other->next) {}
        node = other;
#endif
    }
    g_mixer_busy = 0;
}

/** @brief Marks the start of the interrupt-time code sounds_lock_streamer locks.
 *  @note [asm] DOS VA 0x234ec: the compiler merged both markers with the `ret` of sounds_service, so the original locks 0 bytes. */
void streamer_code_start(void)
{
}

/** @brief HMI driver callback (interrupt time): when a buffer has started or finished, submits the slot's other buffer, or silence at the end of the data.
 *  @param reason 0/1 a buffer is needed, 2 the sample ended.
 *  @note [asm] DOS VA 0x235bc, 357 bytes. */
void __far __cdecl sounds_stream_callback(WORD driver, WORD reason, WORD sample)
{
    int slot;
    int i;
    _SOS_START_SAMPLE *next;
    _SOS_START_SAMPLE *done;

    for (i = 0; i < SlotCount; i++) {
        if (sample == g_slot_handles[i]) {
            slot = i;
            break;
        }
    }
    if (i == SlotCount)
        return;
    switch (reason) {
    case _SAMPLE_PROCESSED:
    case _SAMPLE_LOOPING:
        if (g_slot_requests[slot][0].lpSamplePtr == 0) {
            next = &g_slot_requests[slot][0];
            done = &g_slot_requests[slot][1];
            next->lpSamplePtr = (LPSTR)g_slot_buffers[slot][0];
            if (next->wSampleID != -1) {
                done->lpSamplePtr = 0;
                done->wSampleID = -1;
            }
        }
        else {
            next = &g_slot_requests[slot][1];
            done = &g_slot_requests[slot][0];
            next->lpSamplePtr = (LPSTR)g_slot_buffers[slot][1];
            if (next->wSampleID != -1) {
                done->lpSamplePtr = 0;
                done->wSampleID = -1;
            }
        }
        if (next->wSampleID != -1) {
            sosDIGIContinueSample(g_sound_driver, sample, (_SOS_START_SAMPLE __far *)next);
        }
        else if (done->sampleIsLast == 0) {
            if (g_sound_caps.wBitsPerSample == BITS_8) {
                done->dwSampleSize = SilenceBytes;
                done->lpSamplePtr = (LPSTR)g_silence;
            } else {
                done->dwSampleSize = 2 * SilenceBytes;
                done->lpSamplePtr = (LPSTR)g_silence;
            }
            sosDIGIContinueSample(g_sound_driver, sample, (_SOS_START_SAMPLE __far *)done);
        }
        else {
            done->lpSamplePtr = 0;
            done->wSampleID = -1;
        }
        break;
    case _SAMPLE_DONE:
        break;
    default:
        mono_print("fatal\n");
        break;
    }
}

/** @brief Marks the end of the interrupt-time code. @note [asm] DOS VA 0x234ec, see streamer_code_start. */
void streamer_code_end(void)
{
}

/** @brief Locks the timer callback (0x23788-0x2379c) and its flag in physical memory.
 *  @note [asm] DOS VA 0x23724, 49 bytes. */
void sounds_lock_timer(void)
{
    lock_code_region((void *)timer_code_start, (char *)sounds_timer_tick_end - (char *)timer_code_start);
    lock_data_region(&g_timer_lock_start, &g_timer_lock_end - &g_timer_lock_start);
}

/** @brief Undoes sounds_lock_timer.
 *  @note [asm] DOS VA 0x23758, 49 bytes. */
void sounds_unlock_timer(void)
{
    unlock_code_region((void *)timer_code_start, (char *)sounds_timer_tick_end - (char *)timer_code_start);
    unlock_data_region(&g_timer_lock_start, &g_timer_lock_end - &g_timer_lock_start);
}

/** @brief Marks the start of the code sounds_lock_timer locks; shares the `ret` of sounds_unlock_timer.
 *  @note [asm] DOS VA 0x23788, 1 byte. */
void timer_code_start(void)
{
}

/** @brief Called by the game's timer interrupt: lets the driver mix.
 *  @note [asm] DOS VA 0x2378c, 16 bytes. */
void sounds_timer_tick(void)
{
    if (g_sound_driver_up)
        g_driver_fill();
}

/** @brief Marks the end of the code sounds_lock_timer locks.
 *  @note [asm] DOS VA 0x2379c, 1 byte. */
void sounds_timer_tick_end(void)
{
}

/** @brief Sets the driver's master volume (0..0x7fff).
 *  @note [asm] DOS VA 0x237a0, 53 bytes. */
void sounds_set_master_volume(int volume)
{
    if (g_sound_enabled) {
        mono_print("SetMasterVolume to %x.\n", volume);
        sosDIGISetMasterVolume(g_sound_driver, (short)volume);
    }
}

/** @brief One step of the volume fade; clears g_volume_fade at the end.
 *  @note [asm] DOS VA 0x237d8, 177 bytes. */
void sounds_fade_volume_step(void)
{
    int volume;

    if (!g_sound_enabled) {
        g_volume_fade = 0;
    }
    else {
        if (g_volume_fade == FADE_IN) {
            g_volume_level++;
            if (g_volume_level > FadeSteps) {
                g_volume_fade = 0;
                return;
            }
        }
        else {
            g_volume_level--;
            if (g_volume_level < 0) {
                g_volume_fade = 0;
                return;
            }
        }
        if (g_sound_enabled) {
            if (g_sound_volume < g_music_volume)
                volume = g_sound_volume;
            else
                volume = g_music_volume;
            sosDIGISetMasterVolume(g_sound_driver, (short)(volume * g_volume_level / FadeSteps));
        }
    }
}

/** @brief One step of the palette fade: scales g_palette by the fade level and sets it.
 *  @return 1 while the fade is running, 0 when it is disabled or has just ended.
 *  @note [asm] DOS VA 0x2388c, 177 bytes. */
int sounds_fade_palette_step(void)
{
    byte *src;
    byte *dst;
    int i;

    if (g_display_busy != 0)
        return 0;
    if (g_palette_fade == FADE_IN) {
        if (++g_palette_level > FadeSteps) {
            g_palette_fade = 0;
            return 0;
        }
    }
    else if (--g_palette_level < 0) {
        g_palette_fade = 0;
        return 0;
    }
    src = &g_palette[0].r;
    dst = g_faded_palette;
    for (i = 0; i < (int)PALETTE_BYTES; i++)
        *dst++ = *src++ * g_palette_level / FadeSteps;
    cpputils_set_palette(g_faded_palette, PALETTE_COLORS, 0, 1);
    return 1;
}

/** @brief Fades sound and/or screen in or out and waits until done.
 *  @param direction 1 in, 2 out. @param what bit 0 the volume, bit 1 the palette.
 *  @note [asm] DOS VA 0x23940, 150 bytes. */
void sounds_fade(int direction, uint what)
{
    int next;

    if ((what & FADE_SOUND) != 0) {
        g_volume_fade = direction;
        if (direction == FADE_IN)
            g_volume_level = 0;
        else
            g_volume_level = FadeSteps;
    }
    if ((what & FADE_SCREEN) != 0) {
        g_palette_fade = direction;
        if (direction == FADE_IN)
            g_palette_level = 0;
        else
            g_palette_level = FadeSteps;
    }
    next = CLOCK_NOW();
    while (g_palette_fade != 0 || g_volume_fade != 0) {
        if (g_palette_fade != 0)
            sounds_fade_palette_step();
        if (g_volume_fade != 0)
            sounds_fade_volume_step();
        while (CLOCK_NOW() < next + 2) {
        }
        next = next + 2;
    }
}

/** Header of a sound chunk inside a sprite; the ADPCM data follows. */
struct SpriteSoundChunk { int tag; int channels; int volume; int loop; int unread_value; };

/** @brief Plays the sound chunk embedded in a sprite, scaled by its volume percentage, on the first free of the two sprite-sound channels.
 *  @param chunk the SpriteSoundChunk. @param size chunk size with its 0x1c-byte header. @param name shown as the sample's file name.
 *  @return the sample, or 0 when both channels are busy.
 *  @note [asm] DOS VA 0x239d8, 383 bytes. */
AudioSample *sounds_play_sprite_sound(int *chunk, int size, char *name)
{
  AudioSample *sample;
  int channels;
  int volume;
  int channel;
  int loop;
  int bytes;
  int *data;
  int length;

  if (g_sound_enabled == (char)0) {
    return 0;
  }
  data = chunk;
  data++;
  channels = FILE_32(*data++);
  volume = FILE_32(*data++);
  volume = volume * MaxVolume;
  volume = volume / 100;
  loop = FILE_32(*data);
  data += 2;
  bytes = sizeof(AudioSample);
  channel = -1;
  if (g_sprite_samples[0] == 0) {
    channel = 0;
  }
  else if (g_sprite_samples[1] == 0) {
    channel = 1;
  }
  else {
    if (!sound_is_playing(g_sprite_samples[0])) {
      channel = 0;
    }
    if (!sound_is_playing(g_sprite_samples[1])) {
      channel = 1;
    }
  }
  if (channel == -1) {
    return 0;
  }
  sample = (AudioSample *)mem_alloc(bytes, "sprite sound", "..\\lib\\sounds.cpp", 0x99c);
  if (sample == 0) {
    return 0;
  }
  g_sprite_samples[channel] = sample;
  sample->slot = -1;
  sample->resource = -1;
  sample->buffered = 0;
  sample->loop_offset = 0;
  length = size - SPRITE_SOUND_HEADER;
  sample->length = length;
  sample->state = loop ? LoopQueued : Queued;
  sample->format = FormatAdpcm;
  strcpy(sample->filename, name);
  sample->buffer_size = length;
  sample->remaining = length;
  sample->position = length;
  sample->volume = volume * g_sound_volume / MaxVolume;
  sample->buffer = (char *)data;
  sample->read = (char *)data;
  if (channels != 2) {
    sample->format |= FormatMono;
  }
  WATCH_SOUND(name, volume);
  g_playing_samples = lists_push_front(g_playing_samples, sample);
  sounds_service();
  return sample;
}

/** @brief Plays the script VM's sound with the given id (g_sound_cues, first entry futility.rac) and waits for its end or Esc.
 *  @note [asm] DOS VA 0x23b58, 116 bytes. */
void sounds_play_cue_blocking(int cue)
{
    int i;
    AudioSample *sample;

    for (i = 0; i < SOUND_CUE_SLOTS; i++) {
        if (g_sound_cues[i].id == cue) {
            sample = sound_open_stream(g_sound_cues[i].id, g_sound_cues[i].name, 0, 0, g_sound_volume);
            if (sample != 0) {
                do {
                    newwins_run_window_events(&g_main_window, RUN_ONCE_SPRITES_6);
                    screen_update_frame();
                } while (key_read() != CHAR_ESC && sound_is_playing(sample));
                sound_free_sample(sample);
            }
            return;
        }
    }
}

/* ---- the globals that this module owns ---- */
int g_pan_enabled = 1;
int g_next_pan = 0x7fff;
SoundCue g_sound_cues[SOUND_CUE_SLOTS] = {{500, "futility.rac"}, {501, "playsnth.rac"}, {502, "wtchstep.rac"}, {503, "pad1-in.mac"},
    {504, "pad2-in.mac"}, {505, "pad3-in.mac"}, {506, "pad4-in.mac"}, {507, "pad5-in.mac"}, {508, "pad6-in.mac"}, {509, "pad7-in.mac"},
    {510, "pad8-in.mac"}, {511, "pad9-in.mac"}, {512, "pad10-in.mac"}, {513, "pad11-in.mac"}, {514, "pad12-in.mac"}, {515,
    "pad13-in.mac"}, {516, "pad14-in.mac"}, {517, "pad15-in.mac"}, {518, "pad16-in.mac"}, {519, "pad17-in.mac"}, {520, "pad18-in.mac"},
    {521, "pad19-in.mac"}, {522, "pad20-in.mac"}, {523, "pad21-in.mac"}, {524, "pad22-in.mac"}, {525, "trns.mac"}, {526, "selblip.mac"},
    {527, "errblip.mac"}, {528, "serrblip.mac"}, {529, "acid.rac"}, {530, "onrobot.mac"}, {531, "offrobot.mac"}, {532, "fileeraz.mac"},
    {533, "footstep.mac"}, {534, "hphaser.rac"}, {535, "dethspin.mac"}, {536, "dethcrwl.mac"}, {537, "feff0501.vac"}, {538,
    "feff0502.vac"}, {539, "feff0503.vac"}, {540, "metlblck.mac"}, {541, "feff101f.vac"}, {542, "probeesc.mac"}, {543, "lifefail.mac"},
    {544, "liferest.mac"}, {545, "corejett.mac"}, {546, "buttbeep.mac"}, {547, "tooluse.mac"}, {548, "klaxon.mac"}, {549,
    "hypospra.mac"}, {550, "c_phaser.mac"}, {551, "extract.mac"}, {552, "rodprog.mac"}, {553, "redalert.mac"}, {554, "buttn.mac"}, {555,
    "buttn2.mac"}, {556, "beep11.mac"}, {557, "beep14.mac"}, {558, "tactical.mac"}, {559, "level21.mac"}};
int g_display_busy;
int g_palette_fade;
int g_sound_driver_id;
char g_sound_enabled;
char g_ambient_enabled;
char g_voices_on;
char g_cd_path[144];
int g_mixer_busy;
ListNode *g_playing_samples;
char g_ambient_name[14];
signed char g_ambient_loops;
int g_ambient_loop_offset;
int g_ambient_volume;
AudioSample *g_ambient_sample;
AudioSample *g_sprite_samples[2];
byte g_timer_lock_start;
byte g_sound_driver_up;
byte g_timer_lock_end;
byte g_streamer_lock_start;
_SOS_CAPABILITIES g_sound_caps;
int g_sound_driver;
char g_slot_buffers[4][2][0x10000];
int g_slot_handles[4];
signed char g_free_slots[4];
int g_free_slot_count;
FarFunction g_driver_fill;
int g_movie_sound_driver;
_SOS_START_SAMPLE g_slot_requests[4][2];
char g_silence[0x100];
byte g_streamer_lock_end;
int g_volume_fade;
int g_volume_level;
int g_palette_level;
byte g_faded_palette[0x300];
PaletteRgb g_palette[256];
