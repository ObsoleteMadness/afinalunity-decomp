/** @file sos_driver.h
 *  @brief The digital sound driver of the builds without HMI's Sound Operating System: the part of the SOS interface that the game's mixer
 *  (lib/sounds_opt.cpp) and movie player (platform/dos/fvfaudio_opt.cpp) call, under SOS's names.  platform/sdl/audio.cpp implements it.
 *
 *  A sample is a block of 22050 Hz PCM.  When it has been played the driver calls the sample's callback, which may submit the next block
 *  with sosDIGIContinueSample; without a new block the sample ends.  (The Mac build does the same with Sound Manager callbacks.) */
#ifndef TREK_SDL_SOS_DRIVER_H
#define TREK_SDL_SOS_DRIVER_H

typedef unsigned int WORD;
typedef WORD *LPWORD;
typedef unsigned char *LPSTR;

/** _SOS_START_SAMPLE::wChannel. */
enum { _LEFT_CHANNEL, _RIGHT_CHANNEL, _CENTER_CHANNEL, _INTERLEAVED };
/** _SOS_START_SAMPLE::wSampleFlags. */
enum { _STEREOTOMONO = 0x0010, _VOLUME = 0x0100, _PANNING = 0x0200, _LOOPING = 0x4000 };
/** Why a callback is called. */
enum { _SAMPLE_PROCESSED, _SAMPLE_LOOPING, _SAMPLE_DONE };

/** What the sound card can do. */
typedef struct {
  WORD wBitsPerSample;
  WORD wChannels;             /**< 0: mono only */
} _SOS_CAPABILITIES;
typedef _SOS_CAPABILITIES *LPSOSDEVICECAPS;

/** The card's settings of STTNG.INI, which SDL does not need. */
typedef struct {
  WORD wPort;
  WORD wIRQ;
  WORD wDMA;
  WORD wParam;
} _SOS_HARDWARE;

typedef struct {
  WORD  wBufferSize;
  LPSTR lpBuffer;
  WORD  wAllocateBuffer;
  WORD  wSampleRate;
  void (*lpFillHandler)(void);
  LPSTR lpDriverMemory;
  LPSTR lpTimerMemory;
  WORD  wTimerID;
} _SOS_INIT_DRIVER;

/** A block of samples to play. */
typedef struct {
  LPSTR lpSamplePtr;
  WORD  dwSampleSize;         /**< bytes */
  WORD  wLoopCount;           /**< with _LOOPING and no callback: how often it repeats, -1 = for ever */
  WORD  wChannel;
  WORD  wVolume;              /**< with _VOLUME: 0..0x7fff */
  WORD  wSampleID;
  void (__cdecl *lpCallback)(WORD driver, WORD reason, WORD sample);
  WORD  wSamplePort;
  WORD  wSampleFlags;
  WORD  wSamplePanLocation;   /**< with _PANNING: 0 left .. 0xffff right */
  WORD  wSamplePanSpeed;
  WORD  dwSampleTemp2;        /**< the game's own: see sampleIsLast */
} _SOS_START_SAMPLE;

WORD sosDIGIInitSystem(LPSTR driver_directory, WORD flags);
WORD sosDIGIUnInitSystem(void);
WORD sosDIGIInitDriver(WORD device, _SOS_HARDWARE *hardware, _SOS_INIT_DRIVER *init, LPWORD driver);
WORD sosDIGIUnInitDriver(WORD driver, WORD free_buffer, WORD free_driver);
WORD sosDIGIGetDeviceCaps(WORD driver, LPSOSDEVICECAPS caps);
WORD sosDIGILockMemory(void);
WORD sosDIGIUnLockMemory(void);
/** Starts a sample and returns its handle, or (WORD)-1 when every voice is busy. */
WORD sosDIGIStartSample(WORD driver, _SOS_START_SAMPLE *sample);
/** Gives a sample its next block; a callback calls it. */
WORD sosDIGIContinueSample(WORD driver, WORD handle, _SOS_START_SAMPLE *sample);
WORD sosDIGIStopSample(WORD driver, WORD handle);
WORD sosDIGISampleDone(WORD driver, WORD handle);
/** Bytes of the sample that have been played, over all its blocks. */
WORD sosDIGIGetBytesProcessed(WORD driver, WORD handle);
WORD sosDIGISetMasterVolume(WORD driver, WORD volume);
WORD sosDIGISetPanLocation(WORD driver, WORD handle, WORD location);

#endif
