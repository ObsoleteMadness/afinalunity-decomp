#ifndef TREK_DOS_AUDIO_H
#define TREK_DOS_AUDIO_H

#if defined(PLATFORM_DOS)
/* The HMI routines in the DOS overlay take a selector alongside the sample pointer. */
unsigned dos_audio_data_selector(void);
#pragma aux dos_audio_data_selector = "xor eax,eax" "mov ax,ds" value [eax] modify exact [eax];
unsigned dos_audio_code_selector(void);
#pragma aux dos_audio_code_selector = "xor eax,eax" "mov ax,cs" value [eax] modify exact [eax];

int runtime_b37ac(...);  /* Start a sample. */
int runtime_b3dc0(...);  /* Stop a sample. */
int runtime_b3e6d(...);  /* Submit the next buffer to a running sample. */
int runtime_b5167(...);  /* Query the sample's playback position. */
int runtime_b5231(...);  /* Set sample volume. */
int runtime_b6c6f(...);  /* Query whether playback has stopped. */
#endif

#endif
