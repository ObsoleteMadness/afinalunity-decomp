/** @file transp_pad.h
 *  @brief The four transporter pads, shared by the transporter room and its speeches. */
#ifndef TREK_TRANSP_PAD_H
#define TREK_TRANSP_PAD_H

class Sprite;

/** One transporter pad and who stands on it (0x20 bytes). */
struct TransporterPad {
  int left, top;             /**< +0x00 its click area */
  int center_x, center_y;    /**< +0x08 where the crew member stands */
  int scale;                 /**< +0x10 the sprite's scale there, 256ths */
  int crew_obj_id;           /**< +0x14 who is assigned to it; -1 = nobody */
  int leaving_obj_id;        /**< +0x18 who is walking off it; -1 = nobody */
  Sprite *sprite;            /**< +0x1c the crew member's sprite, 0 = none */
};
extern TransporterPad g_transp_pads[];  /**< DOS 0x160f6c */

#endif
