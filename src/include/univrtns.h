/** @file univrtns.h
 *  @brief Functions of astro/univrtns.cpp. */
#ifndef TREK_UNIVRTNS_H
#define TREK_UNIVRTNS_H
#include "types.h"

struct TriggerHandler;

void univrtns_append_number(short v, char *out);
void univrtns_call_handler(TriggerHandler *handler);
char *univrtns_class_letter(signed char c);
char *univrtns_format_fixed(short v);
void univrtns_free_lines(char **lines);
char **univrtns_wrap_text(char *text, short unused, short width);

#endif
