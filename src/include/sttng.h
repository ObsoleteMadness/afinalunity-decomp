/** @file sttng.h
 *  @brief Functions of main/sttng.cpp. */
#ifndef TREK_STTNG_H
#define TREK_STTNG_H
#include "types.h"

void startup_init(void);
void sttng_fatal_error(int code, char *message, int unused);
void sttng_shutdown(void);

#endif
