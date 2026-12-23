#ifndef TREK_FVF_VIDEO_H
#define TREK_FVF_VIDEO_H

/** DOS movie setup parameters shared by the movie player and FVF driver. */
struct FvfVideoParams {
  short mode;
  short x;
  short y;
  short width;
  short height;
  short option_flags;
  short frame_delay_override;
  short bank_switch_mode;
  short stride;
  short bpp;
  void *blit_callback;
  short palette_entries;  /**< Requested palette size when nonzero. */
  short reserved1a;
  void *palette_data;
  short audio_dma;
  short audio_irq;
  short audio_port;
  short unused_audio_value;
  short audio_vol;
  short buffer_chunks;   /**< Requested number of queued movie chunks. */
};

typedef char CheckFvfVideoParamsSize[sizeof(FvfVideoParams) == 0x2c ? 1 : -1];

short fvf_open(char *filename, FvfVideoParams *params);

#endif
