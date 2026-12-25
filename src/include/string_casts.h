/** @file string_casts.h
 *  @brief Include it last: lets the C library's string functions take `byte *` and other pointers.
 *
 *  C++ refuses to turn an `unsigned char *` into the `char *` that they want.  The casts below make no code: same width, same calls. */
#ifndef TREK_STRING_CASTS_H
#define TREK_STRING_CASTS_H
#include <string.h>
#define strcpy(d, s)       strcpy((char *)(d), (const char *)(s))
#define strcat(d, s)       strcat((char *)(d), (const char *)(s))
#define strncpy(d, s, n)   strncpy((char *)(d), (const char *)(s), (n))
#define strncat(d, s, n)   strncat((char *)(d), (const char *)(s), (n))
#define strcmp(a, b)       strcmp((const char *)(a), (const char *)(b))
#define strncmp(a, b, n)   strncmp((const char *)(a), (const char *)(b), (n))
#define strlen(s)          strlen((const char *)(s))
#define strchr(s, c)       strchr((const char *)(s), (c))
#define strrchr(s, c)      strrchr((const char *)(s), (c))
#define memcpy(d, s, n)    memcpy((void *)(d), (const void *)(s), (n))
#define memmove(d, s, n)   memmove((void *)(d), (const void *)(s), (n))
#define memset(d, c, n)    memset((void *)(d), (c), (n))
#define memcmp(a, b, n)    memcmp((const void *)(a), (const void *)(b), (n))

#endif /* TREK_STRING_CASTS_H */
