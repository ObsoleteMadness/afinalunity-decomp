/** @file map_picture.h
 *  @brief The planet map (fractal.cpp, encountr.cpp) and the picture numbers of planets. */
#ifndef MAP_PICTURE_H
#define MAP_PICTURE_H

/** Offset of a row of the planet map, which is 256 cells wide. */
#define MAP_ROW(y) ((y) << 8)
/** The star system that a picture number belongs to; its low byte is the picture within the system. */
#define PICTURE_SYSTEM(picture) (((picture) & 0xf00) >> 8)
#define PICTURE_NUMBER(picture) ((picture) & 0xff)

#endif
