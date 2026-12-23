/** @file angles.h
 *  @brief Fractions of a turn: every angle of the game and of the 3D library is a number of 14 bits. */
#ifndef ANGLES_H
#define ANGLES_H

#define FULL_TURN 0x4000
#define THREE_QUARTER_TURN 0x3000
#define HALF_TURN 0x2000
#define QUARTER_TURN 0x1000
#define ANGLE_MASK 0x3fff                /**< brings an angle back into one turn */

#endif
