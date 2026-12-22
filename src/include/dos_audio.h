#ifndef TREK_DOS_AUDIO_H
#define TREK_DOS_AUDIO_H

#if defined(PLATFORM_DOS)
enum { SosCallback = 0x100 };           /**< SosSample::flags: call SosSample::callback when the block has played */

/** Start/continue record of the HMI Sound Operating System digital driver (as the game uses it). The pointers are 48-bit. */
struct SosSample {
    void __far  *data;                  /**< +0x00 PCM to play */
    short        unknown_06;
    int          length;                /**< +0x08 bytes */
    int          loop_count;            /**< +0x0c */
    int          channel;               /**< +0x10 [inf] output channel selector, 2 = both */
    int          volume;                /**< +0x14 0..0x7fff */
    int          sample_id;             /**< +0x18 [inf] */
    void (__far __pascal *callback)(void);     /**< +0x1c called from the driver's interrupt */
    short        unknown_22[3];
    unsigned     flags;                 /**< +0x28 SosCallback, ... */
    unsigned char unknown_2c[0x48];
};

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
