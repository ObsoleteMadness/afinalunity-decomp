/** @file palette.h
 *  @brief The screen palette: 256 colours of three 6-bit VGA components. */
#ifndef TREK_PALETTE_H
#define TREK_PALETTE_H

/** One palette colour. */
struct PaletteRgb {
  unsigned char r, g, b;
};
extern PaletteRgb g_palette[256];  /**< DOS 0x20f6e8: what the screen shows; STANDARD.PAL holds the upper half */

#define PALETTE_COLORS 256
/** The size of the whole palette. */
#define PALETTE_BYTES sizeof(g_palette)
/** The colours STANDARD.PAL and the space screens replace. */
#define PALETTE_UPPER_HALF 128
/** The colour of the shield flash on the view screen. */
#define PALETTE_SHIELD 0xac
/** The first of the eight colours of the credits' blue ramp. */
#define PALETTE_CREDITS_RAMP 120

#endif
