#ifndef TREK_ASTRO_COURSE_H
#define TREK_ASTRO_COURSE_H

#include "astro.h"

/** A named destination: where it is in space and inside its system. */
class AstroCourse {
public:
  /** DOS 0x5223d (astromap_desc_init) */
  AstroCourse(char *name,AstroPoint from,AstroPoint to,long type_value,long reserved_0b,short sector,signed char kind,
              short system,short planet,signed char flag,signed char reserved_0c);
  ~AstroCourse();                                     /**< DOS 0x522e0 */
  void *operator new(size_t size,const char *file,int line) { return util_alloc_zeroed((size_t)size,(int)file,(int)line); }
  void operator delete(void *p) { util_free((ListNode *)p); }
  char *name;                                         /**< +0x00 */
  char reserved_04[0x2c];
};

#endif
