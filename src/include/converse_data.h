/** @file converse_data.h
 *  @brief A conversation in memory: situations, responses, texts and what a response changes (newobj/converse.cpp; the tests read it too). */
#ifndef CONVERSE_DATA_H
#define CONVERSE_DATA_H
#include "types.h"
#include "file_layout.h"

/** The voice of a line: `.vac` id, group and subgroup. */
struct ConvVoice {
    int id;                      /**< +0x00 */
    int group;                   /**< +0x04 */
    short subgroup;              /**< +0x08 */
};
#define CONV_VOICE_FIELDS "i2 h"

/** A change-act of a response: sets the state of another response of the same conversation. */
struct ChangeAct {
    short situation;             /**< +0x00 */
    short response;              /**< +0x02 */
    ChangeAct *next;             /**< +0x04 */
};

/** One possible reply (TEXT block). */
struct ConvText {
    char *text;                  /**< +0x00 */
    ConvVoice voice;             /**< +0x04 */
    short _pad0e;
    ConvText *next;              /**< +0x10 */
};

/** A response of a loaded situation. */
struct Response {
    int id;                      /**< +0x00 response number in the situation, index of its state */
    char *text;                  /**< +0x04 the choice-list line; empty or " " for an automatic response */
    ConvVoice voice;             /**< +0x08 voice of the choice line */
    short _pad12;
    dword who;                   /**< +0x14 WHOCANSAY bits of the speakers; -1 anyone */
    int unused_who_value;                /**< +0x18 */
    int next_situation;          /**< +0x1c -1 ends the conversation */
    ChangeAct *disables;         /**< +0x20 CHANGEACT 0x1130: state 3 */
    ChangeAct *sets;             /**< +0x24 CHANGEACT 0x1131: state 1 */
    ChangeAct *enables;          /**< +0x28 CHANGEACT 0x1132: state 2 */
    ChangeAct *locks;            /**< +0x2c CHANGEACT 0x1133: state 4 */
    void *results;               /**< +0x30 RESULT entry list */
    int responder;               /**< +0x34 who answers (object id, 0x10 the selected crew member, 0x20/0x30 + crew id) */
    int unused_responder_value;                /**< +0x38 */
    ConvText *texts;             /**< +0x3c */
    Response *next;              /**< +0x40 */
};

/** A situation: its response states and, while loaded, its responses. */
struct ConvSituation {
    short response_count;        /**< +0x00 */
    short state_offset;          /**< +0x02 index of the states in g_response_states, once unloaded */
    signed char *states;         /**< +0x04 */
    Response *responses;         /**< +0x08 */
};
RECORD_FIELDS(ConvSituation, "h2 p2")

/** A conversation seen in this game. */
struct Conversation {
    signed char world;           /**< +0x00 */
    signed char id;              /**< +0x01 */
    short situation_count;       /**< +0x02 */
    short first_situation;       /**< +0x04 index in g_situations, -1 while the situations are its own allocation */
    short _pad06;
    ConvSituation *situations;   /**< +0x08 */
};
RECORD_FIELDS(Conversation, "b2 h3 p")

#endif
