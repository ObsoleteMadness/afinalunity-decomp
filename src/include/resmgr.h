/** @file resmgr.h
 *  @brief A .mrg resource archive (lib/resmgr.cpp, 0x10 bytes), as the game code creates it.
 *  Allocated with `new (__FILE__, __LINE__) MrgFile(name)` (util_alloc_zeroed, DOS 0x279a8). */
#ifndef TREK_RESMGR_H
#define TREK_RESMGR_H
#include "types.h"

void *util_alloc_zeroed(unsigned size, const char *file, int line);   /**< DOS 0x279a8 */
void util_free(void *data);

/** An open .MRG archive, the data of an MrgFile. */
struct MrgArchive {
  uint32_t vtbl_or_flags;
  short entry_count;
  short pad_06;
  uint32_t unused_08;
  int *offsets;
};

class MrgFile {
public:
    MrgFile(const char *name);                          /**< DOS 0x21aa9 resmgr_mrg_open */
    ~MrgFile();                                         /**< DOS 0x21b24 resmgr_mrg_close */
    void *operator new(size_t size, const char *file, int line) { return util_alloc_zeroed(size, file, line); }
    void operator delete(void *p) { util_free(p); }
    byte data[0x10];
};

#endif
