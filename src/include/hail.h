/** @file hail.h
 *  @brief The hail that waits for the captain's answer. */
#ifndef TREK_HAIL_H
#define TREK_HAIL_H

#include "file_layout.h"

/** PendingHail::conversation: open the viewscreen and say nothing. */
#define HAIL_CONVERSATION_NONE 99

/** The kind of a hail (COMMUNICATE result, g_pending_hail.type). */
enum HailType {
    HAIL_FROM_SHIP = 0,            /**< "Captain, we are being hailed." */
    HAIL_SUBSPACE = 1,             /**< "...something on a subspace frequency." */
    HAIL_FROM_PLANET = 2,
    HAIL_FROM_BEACON = 3,
    HAIL_BRIDGE_SCREEN_OFF = 4,    /**< a bridge conversation with the viewscreen switched off */
    HAIL_BRIDGE_SCREEN_ON = 5,
    HAIL_NO_CONVERSATION = 6,      /**< the prompt only: the conversation is dropped */
    HAIL_ON_VIEWSCREEN = 7,        /**< in combat: repeated until it is answered */
    HAIL_BRIDGE_LINE = 8,          /**< a line on the bridge; in combat an audio cue */
    HAIL_SKIP = 9,
    HAIL_TO_TACTICAL = 10,         /**< go to the tactical screen */
    HAIL_NEXT_BATTLE = 11,         /**< chain to another battle screen */
    HAIL_AI_OFF = 12,              /**< release the story's combat lock */
    HAIL_END_COMBAT = 13,          /**< back to the bridge */
    HAIL_NOTHING = 14,
    HAIL_AI_ON = 15,               /**< set the story's combat lock */
    HAIL_SHIPS_WARP_OUT = 16,      /**< every ship warps out, 5 s apart; elsewhere like 10 */
    HAIL_SET_TRIGGER = 17          /**< elsewhere than combat: like 11 */
};

/** The hail that waits for an answer: who calls, and which conversation answers it. */
struct PendingHail {
    int object_id;                 /**< +0x00 -1 for none */
    short conversation;            /**< +0x04 -1 for none */
    short situation;               /**< +0x06 */
    signed char type;              /**< +0x08 HailType, -1 for none */
};
/** The block of converse.cpp that a saved game keeps whole: the hail is its last part. */
struct SavedHail {
    unsigned char unused[0x14];
    PendingHail pending;
    unsigned char _pad1d[3];
};
RECORD_FIELDS(SavedHail, "b20 i h2 b4")
extern SavedHail g_saved_hail;     /**< DOS 0x211568 */
#define g_pending_hail g_saved_hail.pending

#endif
