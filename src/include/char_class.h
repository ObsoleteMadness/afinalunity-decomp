/** @file char_class.h
 *  @brief Tests of a character's class.  The original's code for them is not what Watcom 10.0a's <ctype.h> macros give, so on DOS they read
 *  the C library's table themselves. */
#ifndef TREK_CHAR_CLASS_H
#define TREK_CHAR_CLASS_H
#include <ctype.h>

#if defined(PLATFORM_DOS)
struct CharClass {
    unsigned char other_classes : 3;
    unsigned char printable : 1;
};
#define IS_PRINTABLE(c) ((const CharClass *)_IsTable)[(unsigned char)((c) + 1)].printable
#define IS_LETTER_OR_DIGIT(c) (((const signed char *)_IsTable)[(unsigned char)((c) + 1)] & (_LOWER | _UPPER | _DIGIT))
#else
#define IS_PRINTABLE(c) isprint((unsigned char)(c))
#define IS_LETTER_OR_DIGIT(c) isalnum((unsigned char)(c))
#endif

#endif
