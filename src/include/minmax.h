/** @file minmax.h
 *  @brief The smaller and the larger of two values.
 *
 *  Written with these macros the functions compile to the original's bytes (both arguments are evaluated twice, as in the
 *  original), so the original source had them as macros too. */
#ifndef MINMAX_H
#define MINMAX_H

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

#endif
