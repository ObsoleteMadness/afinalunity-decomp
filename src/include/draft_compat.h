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

/* Ghidra's CONCATnm(hi, lo): hi (n bytes) above lo (m bytes).  The 32-bit forms are what the original computes with shifts and byte moves. */
#ifndef CONCAT31
#define CONCAT31(h, l) ((unsigned long)(h) << 8 | (unsigned char)(l))
#endif
#ifndef CONCAT22
#define CONCAT22(h, l) ((unsigned long)(h) << 16 | (unsigned short)(l))
#endif
#ifndef CONCAT13
#define CONCAT13(h, l) ((unsigned long)(unsigned char)(h) << 24 | ((unsigned long)(l) & 0xffffffUL))
#endif
#ifndef CONCAT21
#define CONCAT21(h, l) ((unsigned long)(unsigned short)(h) << 8 | (unsigned char)(l))
#endif
#ifndef CONCAT12
#define CONCAT12(h, l) ((unsigned long)(unsigned char)(h) << 16 | (unsigned short)(l))
#endif
#ifndef CONCAT11
#define CONCAT11(h, l) ((unsigned short)((unsigned char)(h) << 8 | (unsigned char)(l)))
#endif

/* Ghidra's flag pseudo-functions.  draft_trek.py lowers the common `SBORROW4(a,b) != (a - b) < 0` (a signed `a < b`) itself; these
   cover what is left, as the flag the instruction computes (overflow / unsigned carry of a + b, a - b). */
#define SCARRY4(a, b)  ((long)((~((unsigned long)(a) ^ (unsigned long)(b))) & ((unsigned long)(a) ^ ((unsigned long)(a) + (unsigned long)(b)))) < 0)
#define SBORROW4(a, b) ((long)(((unsigned long)(a) ^ (unsigned long)(b)) & ((unsigned long)(a) ^ ((unsigned long)(a) - (unsigned long)(b)))) < 0)
#define SCARRY2(a, b)  ((short)((~((unsigned short)(a) ^ (unsigned short)(b))) & ((unsigned short)(a) ^ (unsigned short)((a) + (b)))) < 0)
#define SBORROW2(a, b) ((short)(((unsigned short)(a) ^ (unsigned short)(b)) & ((unsigned short)(a) ^ (unsigned short)((a) - (b)))) < 0)
#define SCARRY1(a, b)  ((signed char)((~((unsigned char)(a) ^ (unsigned char)(b))) & ((unsigned char)(a) ^ (unsigned char)((a) + (b)))) < 0)
#define SBORROW1(a, b) ((signed char)(((unsigned char)(a) ^ (unsigned char)(b)) & ((unsigned char)(a) ^ (unsigned char)((a) - (b)))) < 0)
#define CARRY4(a, b)   ((unsigned long)(a) + (unsigned long)(b) < (unsigned long)(a))
#define CARRY2(a, b)   ((unsigned short)((a) + (b)) < (unsigned short)(a))
#define CARRY1(a, b)   ((unsigned char)((a) + (b)) < (unsigned char)(a))

/* x87 leftovers draft_trek.py cannot lower to source: compile-only placeholders, so the rest of the function is measured.
   NAN(x): Ghidra's unordered test from `fcom; fnstsw ax` (the status word is usually only stale upper bytes of EAX).
   SUB84(d, 0): the low dword of a double's bits.  CONCAT44(hi, lo): two dwords (EDX:EAX) read as a double. */
#ifndef NAN
#define NAN(x) ((x) != (x))
#endif
inline unsigned long SUB84(double d, int) { return *(unsigned long *)&d; }
inline double CONCAT44(unsigned long hi, unsigned long lo) { unsigned long q[2]; q[0] = lo; q[1] = hi; return *(double *)q; }

/* DOS register blocks (int386 / int386x) */
#ifdef PLATFORM_DOS
#include <i86.h>
#include <conio.h>
#endif

/* Ghidra printed `__CHP()` (truncate the value on the x87 stack) without tracking which value that was: the draft compiles against this
   placeholder, and the function cannot match until the operand is recovered from the disassembly by hand. */
extern double g_x87_lost;

/* The game's debug `new(__FILE__, __LINE__)`: util_alloc_zeroed(size, file, line) is this operator (draft_trek.py new_exprs()). */
void *operator new(size_t size, const char *file, int line);

#endif /* TREK_DRAFT_COMPAT_H */
