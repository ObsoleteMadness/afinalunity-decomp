/** @file resmgr.h
 *  @brief A .mrg resource archive (lib/resmgr.cpp, 0x10 bytes), as the game code creates it.
 *  Allocated with `new (__FILE__, __LINE__) MrgFile(name)` (util_alloc_zeroed, DOS 0x279a8). */
#ifndef TREK_RESMGR_H
#define TREK_RESMGR_H
#include "types.h"

void *util_alloc_zeroed(unsigned size, const char *file, int line);   /**< DOS 0x279a8 */
void util_free(void *ptr);

/** An open .MRG archive: a table of offsets followed by the entries, mostly images. */
class MrgFile {
public:
    int reserved_00;
    short entry_count;
    short reserved_06;
    int unused_08;
    int *offsets;                                       /**< from the start of the file; the file has 2 bytes (the count) before the table */
    MrgFile(const char *name);                          /**< DOS 0x21aa9 */
    ~MrgFile();                                         /**< DOS 0x21b24 */
    void *entry(short index);                           /**< DOS 0x21b52 */
    short count();                                      /**< DOS 0x42d80 */
    void *operator new(size_t size, const char *file, int line) { return util_alloc_zeroed(size, file, line); }
    void operator delete(void *p) { util_free(p); }
};

#endif
