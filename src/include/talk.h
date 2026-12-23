/** @file talk.h
 *  @brief Functions of newobj/talk.cpp. */
#ifndef TREK_TALK_H
#define TREK_TALK_H
#include "types.h"

class Object;

void talk_dispatch_line(int world, Object *actor, int speaker_id, char *str, int voice_group, int voice_subgroup, int voice_id);
char *talk_format_voice_name(int prefix_char, uint speaker_id, int group, int subgroup, int line_id);
void talk_parse_reference(char *str, int *out_conv, int *out_resp);
void talk_show_text_overlay(int world, int screen, int text_id);
char *talk_stock_fail_line(int action, int obj_id, uint flags);

#endif
