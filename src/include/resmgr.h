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
    int untouched_at_start;   /**< +0x00 */
    short entry_count;
    short _pad06;
    int unused_zero;
    int *offsets;                                       /**< from the start of the file; the file has 2 bytes (the count) before the table */
    MrgFile(const char *name);                          /**< DOS 0x21aa9 */
    ~MrgFile();                                         /**< DOS 0x21b24 */
    void *entry(short index);                           /**< DOS 0x21b52 */
    short count();                                      /**< DOS 0x42d80 */
    void *operator new(size_t size, const char *file, int line) { return util_alloc_zeroed(size, file, line); }
    void operator delete(void *p) { util_free(p); }
};


/* functions of resmgr */
void resmgr_background_finish(void);
int resmgr_background_read(int target_ticks, int *bytes_loaded_out);
void *resmgr_background_start(char *res_name);
void resmgr_close_archive(void);
bool resmgr_exists(char *res_name);
void resmgr_free(void *res_buf);
void resmgr_init(void (*pump)(int));
void *resmgr_load(const char *res_name, int *out_size);
void resmgr_stream_close(int handle);
int resmgr_stream_open(char *res_name, int *out_size);
uint resmgr_stream_read(int handle, void *dst_buf, int byte_count);
void resmgr_stream_seek(int handle, int offset, int origin);
#endif
