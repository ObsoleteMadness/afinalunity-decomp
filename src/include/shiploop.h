/** @file shiploop.h
 *  @brief Functions of main/shiploop.cpp. */
#ifndef TREK_SHIPLOOP_H
#define TREK_SHIPLOOP_H
#include "types.h"

void boot_legal_pump(int unused);
void boot_main(int argc, int argv);
void boot_sequence(void);
void main_loop(void);
int shiploop_default_body(void);
int shiploop_default_moon(void);
int shiploop_default_planet(void);
int shiploop_default_sector(void);
int shiploop_default_station(void);
int shiploop_default_subtopic(void);
int shiploop_default_system(void);
int shiploop_default_topic(void);
int shiploop_get_sound_volume(void);

#endif
