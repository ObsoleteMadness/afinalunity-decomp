/** @file converse.h
 *  @brief Functions of newobj/converse.cpp. */
#ifndef TREK_CONVERSE_H
#define TREK_CONVERSE_H
#include <stdio.h>
#include "types.h"

struct Conversation;
class Object;

void converse_apply_change_act(int world, int conversation, int situation, int response, int state);
void converse_copy_response_text(char *text, char **buffer, int *used, int *capacity);
void converse_free_situation(Conversation *conv);
void converse_load_situation(Conversation *conv, int first);
int converse_open_situation(Conversation *conv, int situation, int speaker, char run, int *first);
void converse_replay_add_line(Object *speaker, char *text);
void converse_replay_begin(int);
void converse_replay_close(void);
void converse_replay_free_all(void);
void converse_replay_last_voices(void);
char *converse_replay_text(int index);
Conversation *converse_run(int world, int conversation, int situation, int speaker, char record, char *ran);
int converse_run_situation(Conversation **conv_ref, int situation, int speaker, int *first);
int saveio_conversations(FILE *file, int mode);
int saveio_globals(FILE *file, int mode);

#endif
