/** @file fvfaudio.h
 *  @brief Functions of platform/dos/fvfaudio.cpp, platform/dos/fvfaudio_opt.cpp, platform/dos/fvfcodec.asm. */
#ifndef TREK_FVFAUDIO_H
#define TREK_FVFAUDIO_H
#include "types.h"

struct FvfVideoParams;

void fonts_free(void);
void fonts_load(void);
int fvf_pump_frame(void);
int fvf_set_video_mode(FvfVideoParams *params);
void fvf_start(void);
void fvf_stop(void);
int *resource_size_unused(void);
void string_fit_width(char *text, int max_width);
void string_to_upper(char *text);
extern "C" {
void fvf_queue_pcm(uint samples, char *pcm);
}

#endif
