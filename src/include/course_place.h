/** @file course_place.h
 *  @brief The place that a course leads to. */
#ifndef COURSE_PLACE_H
#define COURSE_PLACE_H

/** Where "engage" or "set course" leads (0xa bytes); g_course_pending says that the astrogation screen should go there. */
struct CoursePlace {
    short sector;
    short system;                  /**< +0x02 */
    short planet;                  /**< +0x04 */
    short kind;                    /**< +0x06 (kind & 0xf0) == 0x40: index is a body, else a station */
    short index;                   /**< +0x08 */
};
extern CoursePlace g_course_place;  /**< DOS 0x210344 */

#endif
