/** @file phaser_beam.h
 *  @brief The phaser beam of an away mission (movement/phasanim.cpp). */
#ifndef TREK_PHASER_BEAM_H
#define TREK_PHASER_BEAM_H

#include "types.h"
#include "screen_point.h"
#include "clip_rect.h"

struct ListNode;

/** Screen coordinates and animation state for an active phaser beam. */
struct PhaserBeam {
  PhaserBeam();                   /**< DOS 0x41eb9 */
  ~PhaserBeam();                  /**< DOS 0x42d34 */
  byte is_active();               /**< DOS 0xabca4: whether the beam is still being drawn */
  short start_x;                  /**< +0x00 source end of the beam */
  short start_y;
  short end_x;                    /**< +0x04 target end */
  short end_y;
  short offset_x;                 /**< +0x08 step to the parallel side lines: one pixel across the longer axis */
  short offset_y;
  short _pad0c;
  short sample_count;             /**< +0x0e points on the line less one: 8 to 0x40 by length */
  char image_initialized;         /**< +0x10 */
  char _pad11[3];
  void **impact_images;
  short impact_image_count;
  bool active;
  unsigned char _pad1b;
  ScreenPoint source;
  ScreenPoint target;
  ScreenPoint *samples;
  unsigned int start_tick;
  int pulse;
  int cycle;
  int dirty_left;
  int dirty_top;
  int dirty_bottom;
  int dirty_right;
  int dirty_width;
  int dirty_height;
  int impact_blend;
  char untouched_after_impact_blend[8];   /**< +0x50 */
  ClipRect clipping_bounds;
  bool skip_next_draw;
  void load_impact_images();   /**< DOS 0x41f14: Loads the impact images from phaser.anm, once. */
  void start(ScreenPoint *from,ScreenPoint *to);   /**< DOS 0x4201e: Aims the phaser beam: stores both ends, the dirty rectangle, the side-line offset and... */
  void draw(char defer_next_draw);   /**< DOS 0x423a9:  */
};
typedef char CheckPhaserBeamSize[sizeof(PhaserBeam) == 0x69 ? 1 : -1];

/** The one beam that can be drawn at a time. */
extern PhaserBeam g_phaser_beam;  /**< DOS 0x2101c0 */

#endif
