/** @file script_host.cpp
 *  @brief What a script (platform/shared/script/script.h) needs of every platform with today's C++ library. */
#include "clock.h"
#include "platform/shared/script/script.h"

unsigned script_milliseconds(void) { return (unsigned)(clock_ns() / 1000000); }
void script_hold_time(int hold) { if (hold) clock_hold(); else clock_release(); }
void script_set_speed(int times) { clock_set_speed(times); }
void script_seed(int seed) { crt_srand((unsigned)seed); }
void script_quit(int code) { crt_exit(code); }
