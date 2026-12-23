/** @file config.h
 *  @brief Functions of main/config.cpp. */
#ifndef TREK_CONFIG_H
#define TREK_CONFIG_H
#include "types.h"

/** VideoMode of STTNG.INI (g_video_mode): the mode movies play in. */
enum VideoMode {
    VIDEO_320_8 = 0, VIDEO_640_8 = 1, VIDEO_320_15 = 2, VIDEO_640_15 = 3, VIDEO_320_16 = 4, VIDEO_640_16 = 5,
    VIDEO_320_8_B = 6, VIDEO_320_8_C = 7   /**< treated like VIDEO_320_8 */
};

/** ConfigOption::type. */
enum ConfigType { CONFIG_FLAG = 0, CONFIG_NUMBER = 1, CONFIG_CHOICE = 2, CONFIG_PATH = 3 };

void adminmnu_bind_doubling_option(void);
int config_error_exit_code(void);
void config_read(void);
void config_return_to_ship(int world);
void config_write_defaults(void);

#endif
