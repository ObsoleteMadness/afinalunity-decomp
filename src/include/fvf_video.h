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
  short field_0e;
  short stride;
  short bpp;
  void *blit_callback;
  short palette_entries;  /**< Requested palette size when nonzero. */
  short reserved1a;
  void *palette_data;
  short audio_irq;
  short audio_dma;
  short audio_port;
  short field_26;
  short audio_vol;
  short buffer_chunks;   /**< Requested number of queued movie chunks. */
};

typedef char CheckFvfVideoParamsSize[sizeof(FvfVideoParams) == 0x2c ? 1 : -1];

unsigned long fvf_open(char *filename, FvfVideoParams *params);

#endif
