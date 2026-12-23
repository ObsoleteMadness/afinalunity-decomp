/** @file keyboard_bios.h
 *  @brief Functions of platform/dos/keyboard_bios.cpp. */
#ifndef TREK_KEYBOARD_BIOS_H
#define TREK_KEYBOARD_BIOS_H
#include "types.h"

int bios_key_poll(void);
extern "C" {
extern "C" int bios_key_wait(void);
}

#endif
