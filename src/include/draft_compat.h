/** @file draft_compat.h
 *  @brief Included last by the decompiler drafts (`*_exact.cpp`, `*_near.cpp`): lets Ghidra's argument types reach the C string functions.
 *
 *  Ghidra passes `&DAT_xxx` of an `undefined1` global (unsigned char *) or an `undefined4` where the library wants `char *` / `void *`.
 *  C++ refuses the conversion; the casts below are no-ops for the code generator (same width, same calling sequence).  Hand-merged modules
 *  never include this header: they use real types. */
#ifndef TREK_DRAFT_COMPAT_H
#define TREK_DRAFT_COMPAT_H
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

#endif /* TREK_DRAFT_COMPAT_H */
