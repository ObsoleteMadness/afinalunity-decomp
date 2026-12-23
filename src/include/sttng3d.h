/** @file sttng3d.h
 *  @brief Functions of 3d/sttng3d.cpp. */
#ifndef TREK_STTNG3D_H
#define TREK_STTNG3D_H
#include "types.h"

extern "C" {
void sttng3d_mono_print_wrapper(const char *message);
void sttng3d_debug_enter_stub(void);
void sttng3d_debug_leave_stub(void);
void *sttng3d_alloc(unsigned size);
void sttng3d_free(void *p);
unsigned sttng3d_getc(void);
void sttng3d_strcpy_wrapper(char *dst, char *src);
void sttng3d_strcat_wrapper(char *dst, char *src);
int sttng3d_compare_names(char *a, char *b);
void sttng3d_close(void);
int sttng3d_open(char *path, char *mode);
unsigned sttng3d_read(void *dest, unsigned count);
unsigned sttng3d_seek(unsigned offset, unsigned whence);
}

#endif
