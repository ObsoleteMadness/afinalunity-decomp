/** @file fvfaudio_opt.cpp
 *  @brief DOS movie frame queue, decoder scheduling and audio start.
 *  @compile optimised
 */

#include "platform.h"
#include "types.h"
#include "dos_audio.h"
#include "fvd_codec.h"
#include "fvf_video.h"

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
    MovieAudioSample *sample = (MovieAudioSample *)DAT_001897b8;
    if (!sample)
        return 1;
    sample->dataSelector = 0;
    sample->data = 0;
    DAT_00189740 = DAT_00189744 ? AudioRingSamples * 2 : AudioRingSamples;
    DAT_001897a8 = (dword)sprite_alloc(DAT_00189740, "audio_hook", "..\\lib\\fvfaudio.cpp", 0x1c6);
    if (!DAT_001897a8)
        return 1;
    awayteam_359be(DAT_001897a8, DAT_00189740);
    DAT_001897c4 = 0;
    sample->bytes = AudioBlockSamples;
    sample->callbackOffset = (dword)fvfaudio_177bc;
    DAT_001897b0 = 0;
    sample->dataSelector = dos_audio_data_selector();
    DAT_001897ac = 0;
    sample->data = (byte *)DAT_001897a8;
    DAT_001897b4 = AudioRingSamples;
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
    bool continuing = DAT_001897d4 != 0;
    if (!continuing) {
        DAT_001897c8 = movie->writer->buffer->followingChunkBytes;
        if (!DAT_001897c8 || DAT_001897c8 > MaxChunkBytes) {
            next->state = ChunkEnd;
            return;
        }
    }

    dword offset = continuing ? DAT_001897cc : 0;
    dword bytes = DAT_001897c8 - offset;
    if (bytes > ReadBlockBytes)
        bytes = ReadBlockBytes;
    DAT_001897d0 = bytes;
    if (bytes && resmgr_216d2(movie->file, (dword)next->buffer + offset, bytes) != bytes) {
        next->state = ChunkEnd;
        DAT_001897d4 = 0;
        return;
    }
    DAT_001897cc = offset + bytes;
    if (continuing && DAT_001897cc == DAT_001897c8) {
        next->state = ChunkReady;
        next->frame = (FrameHeader *)((byte *)next->buffer + ChunkHeaderBytes);
        movie->writer = next;
        DAT_001897d4 = 0;
    } else {
        DAT_001897d4 = 1;
    }
}

/** [asm] 0x17110. Start the movie's HMI sample using a protected-mode selector. */
void fvfaudio_17110(void)
{
    if (DAT_001897a8) {
        MovieAudioSample *sample = (MovieAudioSample *)DAT_001897b8;
        sample->volume = DAT_00102ac4;
        sample->flags |= 1;
        DAT_001897c0 = runtime_b37ac(DAT_001897bc, sample, dos_audio_data_selector());
        ++DAT_001897c4;
    }
}

/** [asm] 0x172bc. Start immediately unless the first decoded frame is pending. */
void fvfaudio_172bc(void)
{
    if (!DAT_0018979c) {
        *(word *)&DAT_0018979e = 1;
        return;
    }
    if (!DAT_00189798)
        fvfaudio_17110();
    *(word *)&DAT_0018979e = 0;
}

/** [asm] 0x172e8. Request stop and delegate active playback cleanup. */
void fvfaudio_172e8(void)
{
    *(word *)&DAT_0018979e = 1;
    if (DAT_0018979c)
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
    ++DAT_00102cec;
    DAT_00189758 = (dword)frame + frame->videoOffset;
    *(dword *)&DAT_00189764 = frame->auxiliaryOffset && DAT_001897a0 ? (dword)frame + frame->auxiliaryOffset : 0;
    DAT_00189788 = frame->audioOffset ? (dword)frame + frame->audioOffset : 0;
    if (DAT_00189754 != AudioReady || !DAT_00189788)
        return;

    dword *audio = (dword *)DAT_00189788;
    if (DAT_00189794 < *audio) {
        DAT_00189794 = (word)(*audio + 0x800);
        *(word *)&DAT_00189796 = (word)(*audio - 0x800);
        if (DAT_00189794 > 0xa800) {
            *audio = 0x9800;
            DAT_00189794 = 0xa800;
            *(word *)&DAT_00189796 = 0x9800;
        }
    }
    if (DAT_001897b4 >= *audio)
        fvf_queue_pcm((word)*audio, (char *)(audio + 1));
    else if (DAT_001897c4)
        DAT_00189754 = AudioWaitingForSpace;
}

/** [asm] 0x177bc. HMI calls this far callback after consuming one audio block. */
void __far fvfaudio_177bc(void)
{
    MovieAudioSample *sample = (MovieAudioSample *)DAT_001897b8;
    ++DAT_001897c4;
    unsigned stride = DAT_00189744 ? 2 : 1;
    int consumed = sample->bytes / stride;
    DAT_001897b4 += consumed;
    int available = AudioRingSamples - DAT_001897b4;
    if (available > 0) {
        DAT_001897ac += consumed;
        if (DAT_001897ac >= AudioRingSamples)
            DAT_001897ac = 0;
        int next = AudioRingSamples - DAT_001897ac;
        if (next > AudioBlockSamples)
            next = AudioBlockSamples;
        if (next > available)
            next = available;
        sample->dataSelector = dos_audio_data_selector();
        sample->data = (byte *)DAT_001897a8 + DAT_001897ac * stride;
        sample->bytes = next * stride;
    } else {
        DAT_001897b4 -= consumed;
        if (consumed <= 1)
            return;
    }
    runtime_b3e6d(DAT_001897bc, DAT_001897c0, sample, dos_audio_data_selector());
}

/** [asm] 0x17918. Decode the next frame and start deferred audio after the first frame. */
uint fvfaudio_17918(undefined4 skipBlit)
{
    MoviePlayback *movie = (MoviePlayback *)g_fvf_state;
    uint result = movie->reader->state;
    if (result == ChunkReading) {
        *(word *)&DAT_0018975c = (word)skipBlit;
        DAT_00189758 = 0;
        fvfaudio_17698();
        if (DAT_00189758) {
            result = FvdProcessVideoFrame((FvfChunk *)&DAT_00189758, (long *)&DAT_00189750);
            if (DAT_00189748 && !(word)skipBlit)
                result = awayteam_36320();
            if (DAT_00189798) {
                fvfaudio_17110();
                DAT_00189798 = 0;
            }
        }
    }
    return result;
}

/** [asm] 0x17fd0. Time frames from the sample position, or from the game clock for silent movies. */
void fvfaudio_17fd0(void)
{
    dword target;
    if (DAT_001897a8) {
        target = (dword)runtime_b5167(DAT_001897bc, DAT_001897c0) / DAT_0018974c;
    } else {
        target = (g_game_clock - DAT_00189790) * 15 / 0x123;
    }
    long ahead = (long)(target - DAT_00102cec);
    if (ahead > 0)
        fvfaudio_17918(ahead > 1);
}

/** [asm] 0x17304. Return zero while playback continues. */
undefined4 fvf_pump_frame(void)
{
    if (!DAT_0018979c)
        return 1;
    MoviePlayback *movie = (MoviePlayback *)g_fvf_state;
    fvfaudio_17fd0();
    fvfaudio_16cec((Menu *)movie);
    fvfaudio_17fd0();
    if (DAT_00189554 && DAT_00189754 == AudioWaitingForSpace)
        fvfaudio_16f70();
    return movie->totalFrames - DAT_00102cec <= 1 || movie->reader->state == ChunkEnd;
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
    DAT_00189774 = 0;
    DAT_001897a0 = 1;
    break;
  case 0xf:
    DAT_00189774 = 1;
    DAT_001897a0 = 0;
    break;
  case 0x10:
    DAT_00189774 = 3;
    DAT_001897a0 = 0;
    break;
  case 0x18:
    DAT_00189774 = 6;
    DAT_001897a0 = 0;
    break;
  }
  *(ushort *)&DAT_00189770 = param_1[3];
  DAT_00189772 = param_1[4];
  DAT_00189780 = 0;
  DAT_00189780 = (undefined4)(*(undefined **)(param_1 + 10));
  if (DAT_00189780 == 0) {
    DAT_00189780 = (undefined4)(puVar2);
  }
  *(undefined **)(param_1 + 10) = (undefined *)(DAT_00189780);
  *(ushort *)&DAT_0018977e = param_1[8];
  if (DAT_00189774 == 6) {
    DAT_00189774 = 5;
  }
  return 0;
}

#define DAT_00189788 (*(int **)&DAT_00189788)
/** @brief (not yet identified)
 *  @note DOS VA 0x16f70, 66 bytes. */
void fvfaudio_16f70(void)

{
  if (DAT_00189754 == 0x21) {
    if ((*DAT_00189788 != 0) && (*DAT_00189788 <= DAT_001897b4)) {
      fvf_queue_pcm((uint)(ushort)*DAT_00189788, (char *)(DAT_00189788 + 1));
      DAT_00189754 = 1;
    }
  }
  return;
}
#undef DAT_00189788

/** @brief (not yet identified)
 *  @note DOS VA 0x1707c, 19 bytes. */
void fvfaudio_1707c(undefined4 param_1,undefined4 param_2)

{
  DAT_001897bc = param_1;
  DAT_001897b8 = param_2;
  return;
}

void fvfaudio_17090(void)

{
  undefined4 uVar1;
  
  *(dword *)&DAT_00102d04 = 2;
  *(dword *)&DAT_00102d1c = 0;
  DAT_0018974c = 0x5be;
  if (8 < DAT_0018eec8) {
    DAT_0018974c = 0xb7c;
  }
  DAT_00189744 = (uint)(8 < DAT_0018eec8);
  fvfaudio_1707c(DAT_0020ef34,&DAT_00102cf4);
  uVar1 = fvfaudio_16fb4();
  if ((short)uVar1 == 1) {
    DAT_00189754 = 99;
  }
  else {
    DAT_00189754 = 1;
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x1715c, 34 bytes. */
void fvfaudio_1715c(void)

{
  if (DAT_001897a8 != 0) {
    runtime_b3dc0(DAT_001897bc,DAT_001897c0);
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x17180, 97 bytes. */
void fvfaudio_17180(void)

{
  undefined4 *puVar1;
  
  if (DAT_001897a8 != 0) {
    awayteam_dpmi_int31(DAT_001897a8,DAT_00189740);
    sprite_free(DAT_001897a8,"..\\lib\\fvfaudio.cpp",0x20d);
    puVar1 = (undefined4 *)(DAT_001897b8);
    *(undefined2 *)(puVar1 + 1) = 0;
    *(undefined2 *)(puVar1 + 8) = 0;
    *puVar1 = 0;
    DAT_001897a8 = (undefined4)((Menu *)0x0);
    puVar1[7] = 0;
    DAT_001897c4 = 0;
    puVar1[2] = 0;
  }
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x171e4, 217 bytes. */
void fvfaudio_171e4(void)

{
  Menu *this_;
  
  if (!!(DAT_0018979c)) {
    DAT_0018979c = '\0';
    if (DAT_001897c4 != 0) {
      runtime_b3dc0(DAT_001897bc,DAT_001897c0);
    }
    awayteam_dpmi_int31(&DAT_00102cf0,0x78);
    awayteam_dpmi_int31(&DAT_0018973c,0x9c);
    awayteam_35979(0x17468,0x534);
    FvdClose();
    if (DAT_00189554 != 0) {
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

  DAT_0018979c = 0;
  DAT_001897d4 = 0;
  fvf_frame_delay = 0xf;
  DAT_00189754 = 99;
  DAT_00189794 = 16000;
  *(word *)&DAT_00189796 = 10000;
  *(word *)&DAT_0018979a = 0;
  *(dword *)&DAT_00189784 = (dword)params;
  DAT_00189798 = 1;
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
  *(word *)&DAT_0018975c = 0;
  if (params->palette_entries != 0) {
    g_fvf_state->field464_0x249 = (byte)params->palette_entries;
  }
  if (0x1f < g_fvf_state->field464_0x249) {
    g_fvf_state->field_0x248 = (signed char)((int)(0xff - (uint)g_fvf_state->field464_0x249) / 2);
  }
  DAT_00189768 = g_fvf_state->field_0x22e;
  // The video setup block takes the full DOS palette address.
  void *palette_data = params->palette_data ? params->palette_data : &DAT_00102cbc;
  if (g_fvf_state->field464_0x249 != 0) {
    fvf_palette_data = palette_data;
  }
  DAT_0018976e = params->option_flags;
  movie = g_fvf_state;
  DAT_00189769 = movie->field_0x230;
  *(word *)&DAT_00189760 = params->x;
  *(word *)&DAT_00189762 = params->y;
  *(word *)&DAT_0018976a = *(word *)&movie->field_0x232;
  *(word *)&DAT_0018975c = 0;
  *(word *)&DAT_0018976c = *(word *)&movie->field_0x234;
  DAT_00189778 = movie->field464_0x249;
  DAT_00189777 = movie->field_0x248;
  DAT_00189769 = 0;
  if (!(DAT_00189768)) {
    *(byte *)&DAT_0018976e |= 2;
  }
  if ((((DAT_0018976e & 2) != 0) || (DAT_00189774 != 0))) {
    DAT_001897a0 = 0;
  }
  else {
    DAT_001897a0 = 1;
  }
  if (DAT_00189774 == 0) {
    if ((DAT_0018976e & 2) != 0) {
      DAT_00189776 = 0xbf;
    }
    else {
      short palette_offset = (0xff - (ushort)g_fvf_state->field464_0x249) + (ushort)(byte)g_fvf_state->field_0x248 * -2;
      if (palette_offset < 0) goto release_movie;
      DAT_00189776 = (undefined1)palette_offset;
    }
  }
  if (params->audio_vol != 0) {
    DAT_00189754 = 0;
  }
  if (DAT_0018976e == 1) {
    switch (DAT_00189772) {
    case 200:
      if (params->x > 159 || params->y > 99) {
        *(word *)&DAT_00189760 = 80;
        *(word *)&DAT_00189762 = 50;
      }
      break;
    case 400:
      if (params->x > 479 || params->y > 299) {
        *(word *)&DAT_00189760 = 240;
        *(word *)&DAT_00189762 = 150;
      }
      break;
    case 480:
      if (params->x > 479 || params->y > 379) {
        *(word *)&DAT_00189760 = 240;
        *(word *)&DAT_00189762 = 180;
      }
      break;
    case 600:
      if (params->x > 639 || params->y > 499) {
        *(word *)&DAT_00189760 = 320;
        *(word *)&DAT_00189762 = 250;
      }
      break;
    }
  }
  else {
    switch (DAT_00189772) {
    case 200:
      *(word *)&DAT_00189760 = 0;
      *(word *)&DAT_00189762 = 0;
      break;
    case 400:
      if (params->x > 319 || params->y > 199) {
        *(word *)&DAT_00189760 = 160;
        *(word *)&DAT_00189762 = 100;
      }
      break;
    case 480:
      if (params->x > 319 || params->y > 279) {
        *(word *)&DAT_00189760 = 160;
        *(word *)&DAT_00189762 = 140;
      }
      break;
    case 600:
      if (params->x > 479 || params->y > 399) {
        *(word *)&DAT_00189760 = 240;
        *(word *)&DAT_00189762 = 200;
      }
      break;
    }
  }
  result = FvdInit((FvfSettings *)&DAT_00189768);
  if ((short)result == 0) {
    if (((DAT_00189554 != 0) && (*(short *)&g_fvf_state->field_0x25a != 0)) && (DAT_00189754 == 0)) {
      fvfaudio_17090();
      fvfaudio_1715c();
    }
    DAT_00102cec = 0xffffffff;
    awayteam_35934(0x17468,0x534);
    awayteam_359be((Menu *)&DAT_0018973c,0x9c);
    awayteam_359be((Menu *)&DAT_00102cf0,0x78);
    DAT_0018979c = 1;
    DAT_00189790 = g_game_clock;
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
