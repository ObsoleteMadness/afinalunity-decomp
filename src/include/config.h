/** @file config.h
 *  @brief Functions of main/config.cpp. */
#ifndef TREK_CONFIG_H
#define TREK_CONFIG_H
#include "types.h"

void adminmnu_bind_doubling_option(void);
int config_error_exit_code(void);
void config_read(void);
void config_return_to_ship(int world);
void config_write_defaults(void);

#endif
