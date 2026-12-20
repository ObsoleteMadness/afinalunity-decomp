/** @file resmgr.h
 *  @brief A .mrg resource archive (lib/resmgr.cpp, 0x10 bytes), as the game code creates it.
 *  Allocated with `new (__FILE__, __LINE__) MrgFile(name)` (util_alloc_zeroed, DOS 0x279a8). */
#ifndef TREK_RESMGR_H
#define TREK_RESMGR_H
#include "types.h"

void *util_alloc_zeroed(unsigned size, const char *file, int line);   /**< DOS 0x279a8 */
void util_free(void *data);

class MrgFile {
public:
    MrgFile(const char *name);                          /**< DOS 0x21aa9 resmgr_21aa9 */
    ~MrgFile();                                         /**< DOS 0x21b24 resmgr_free_entry_data */
    void *operator new(size_t size, const char *file, int line) { return util_alloc_zeroed(size, file, line); }
    void operator delete(void *p) { util_free(p); }
    byte data[0x10];
};

#endif
