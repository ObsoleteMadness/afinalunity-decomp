/** @file fvflock.h
 *  @brief Functions of platform/dos/fvflock.c. */
#ifndef TREK_FVFLOCK_H
#define TREK_FVFLOCK_H
#include "types.h"

extern "C" {
short fvf_lock_memory(void);
short fvf_unlock_memory(void);
int svga_select_bank_switch(int chipset);
}

#endif
