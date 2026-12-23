/** @file hail.h
 *  @brief The hail that waits for the captain's answer. */
#pragma once

/** The hail that waits for an answer: who calls, and which conversation answers it. */
struct PendingHail {
    int object_id;                 /**< +0x00 -1 for none */
    short conversation;            /**< +0x04 -1 for none */
    short situation;               /**< +0x06 */
    signed char type;              /**< +0x08 HailType, -1 for none */
};
extern PendingHail g_pending_hail;  /**< DOS 0x21157c */
