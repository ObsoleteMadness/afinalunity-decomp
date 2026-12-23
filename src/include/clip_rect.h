/** @file clip_rect.h
 *  @brief The rectangle that drawing is limited to. */
#ifndef CLIP_RECT_H
#define CLIP_RECT_H

/** The whole screen as a rectangle: left, top, right, bottom. */
#define WHOLE_SCREEN 0, 0, 0x27f, 0x1df

struct ClipRect { int left, top, right, bottom; };

#endif
