#ifndef TREK_VEC3F_H
#define TREK_VEC3F_H

/* No typedefs: in C, each one changes the order in which Watcom lays out a file's variables.  The 3D library's own is in lib3d.h. */

/** A point, direction or corner in space: world axes, or the renderer's (x, -z, y). */
struct Vec3f { float x, y, z; };

/** Three angles of 14 bits (0x4000 = 360 degrees). */
struct Angles { int yaw, pitch, roll; };

/** How hard a ship turns about each of its axes, -100 to 100. */
struct TurnRates { float yaw, pitch, roll; };

#endif
