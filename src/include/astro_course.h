#ifndef TREK_ASTRO_COURSE_H
#define TREK_ASTRO_COURSE_H

#include "astro.h"

/** A named destination: where it is in space and inside its system. */
class AstroCourse {
public:
  /** DOS 0x5223d */
  AstroCourse(char *name,AstroPoint from,AstroPoint to,long type_value,long unused_1c,short sector,signed char kind,
              short system,short planet,signed char flag,signed char unused_24);
  AstroCourse &operator=(const AstroCourse &source);  /**< DOS 0x5846c */
  ~AstroCourse();                                     /**< DOS 0x522e0 */
  void *operator new(size_t size,const char *file,int line) { return util_alloc_zeroed((size_t)size,(int)file,(int)line); }
  void operator delete(void *p) { util_free(p); }
  char *name;                                         /**< +0x00 */
  AstroPoint from;                                    /**< +0x04 the cell of the space grid */
  AstroPoint to;                                      /**< +0x10 the cell of the sector grid */
  long unused_1c;                                     /**< +0x1c */
  short sector;                                       /**< +0x20 */
  signed char kind, flag;                             /**< +0x22 */
  signed char unused_24;                              /**< +0x24 */
  char reserved_25;
  short system, planet;                               /**< +0x26 -1 where the destination is not that specific */
  short reserved_2a;
  long type_value;                                    /**< +0x2c of a special body */
};

#endif
