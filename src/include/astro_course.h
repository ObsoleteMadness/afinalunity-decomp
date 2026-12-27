#ifndef TREK_ASTRO_COURSE_H
#define TREK_ASTRO_COURSE_H

#include "platform.h"
#include "astro.h"

/** A named destination: where it is in space and inside its system. */
class AstroCourse {
public:
  /** DOS 0x5223d */
  AstroCourse(char *name,AstroPoint from,AstroPoint to,TriggerHandlerFunction encounter,long unused_id,short sector,signed char kind,
              short system,short planet,signed char is_known,signed char has_effect);
  AstroCourse &operator=(const AstroCourse &source);  /**< DOS 0x5846c */
  ~AstroCourse();                                     /**< DOS 0x522e0 */
  void *operator new(size_t size,const char *file,int line) { return util_alloc_zeroed((size_t)size,file,(int)line); }
  void operator delete(void *p) { util_free(p); }
  char *name;                                         /**< +0x00 */
  AstroPoint from;                                    /**< +0x04 the cell of the space grid */
  AstroPoint to;                                      /**< +0x10 the cell of the sector grid */
  long unused_id;                                     /**< +0x1c */
  short sector;                                       /**< +0x20 */
  signed char kind, is_known;                           /**< +0x22 */
  signed char has_effect;                             /**< +0x24 the special body there does something to the ship, unless it is known */
  char _pad25;
  short system, planet;                               /**< +0x26 -1 where the destination is not that specific */
  short _pad2a;
#if defined(FIX_1995_BUGS)
  /** Sets the pointers of a course from a saved game: MS-DOS keeps the old ones. */
  void restore(char *name);
#endif
  TriggerHandlerFunction encounter;                   /**< +0x2c what happens when the ship meets a special body: TriggerHandler::run */
};

RECORD_FIELDS(AstroCourse, ASTRO_COURSE_FIELDS)

#endif
