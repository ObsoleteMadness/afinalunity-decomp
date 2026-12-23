/** @file sttng3d.h
 *  @brief Functions of 3d/sttng3d.cpp. */
#ifndef TREK_STTNG3D_H
#define TREK_STTNG3D_H
#include "types.h"

extern "C" {
void sttng3d_close(void);
int sttng3d_open(char *path, char *mode);
unsigned sttng3d_read(void *dest, unsigned count);
unsigned sttng3d_seek(unsigned offset, unsigned whence);
}

#endif
