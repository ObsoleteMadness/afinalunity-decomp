/** @file units.h
 *  @brief Functions of engineer/units.cpp. */
#ifndef TREK_UNITS_H
#define TREK_UNITS_H
#include "types.h"

struct EngineeringUnit;
struct Gauge;
struct ListNode;

void reactor_warning(int side, int countdown, unsigned int stage);
void sound_cue_play(int cue, unsigned char flags);
char *units_control_audio(char *resource, int mode, int speaker, unsigned char priority, unsigned long volume);
ListNode *units_filter_by_zone(ListNode *units,int zone);
EngineeringUnit *units_pick_random_target(ListNode *self);
void units_update_power_gauge(EngineeringUnit *unit, Gauge *gauge);
void units_update_request_gauge(EngineeringUnit *unit, Gauge *gauge);

#endif
