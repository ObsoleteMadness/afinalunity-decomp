#ifndef TREK_SCREEN_POINT_H
#define TREK_SCREEN_POINT_H

/** A point on the 640x480 screen (phasanim.cpp): two shorts. Its members are out of line: the default constructor
 *  (DOS 0x42e6c) zeroes both, get_x is 0x42e30, get_y 0x42e10.  The destructor is trivial and written in the class: that
 *  makes Watcom keep each constructor's returned `this` in a frame temp, as the original does (astro_draw_course_line,
 *  astro_draw_space_map), and arrays of it use the array constructor with type signature DOS 0x42d20 but no destructor call. */
class ScreenPoint {
public:
    short x;
    short y;
    ScreenPoint();                                      /**< DOS 0x42e6c screen_point_ctor */
    ScreenPoint(short px,short py);                     /**< DOS 0x50b28 astromap_coord2_init */
    ScreenPoint(const ScreenPoint &source);           /**< DOS 0x50960 */
#if defined(__WATCOMC__)          /* other compilers would keep the count of a new[] for it, which util_free does not know */
    ~ScreenPoint() {}                                   /**< trivial, see above */
#endif
    ScreenPoint &operator=(const ScreenPoint &source);  /**< DOS 0x42da0 */
    void set_x(short value);                            /**< DOS 0x42df4 */
    void set_y(short value);                            /**< DOS 0x42dd8 */
    short get_x();                                      /**< DOS 0x42e30 */
    short get_y();                                      /**< DOS 0x42e10 */
};

#endif
