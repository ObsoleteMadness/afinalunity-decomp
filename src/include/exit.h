/** @file exit.h
 *  @brief Functions of space/exit.cpp. */
#ifndef TREK_EXIT_H
#define TREK_EXIT_H
#include "types.h"

/** exit_engage_command. */
enum EngageCommand { ENGAGE_OFF = 0, ENGAGE_ON = 1, ENGAGE_LOCK = 2, ENGAGE_UNLOCK = 3 };

bool exit_esc_menu(void);

#endif
