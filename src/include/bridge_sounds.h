/** @file bridge_sounds.h
 *  @brief The button sounds, loaded by bridge_load_sounds and used by every screen of the ship. */
#ifndef BRIDGE_SOUNDS_H
#define BRIDGE_SOUNDS_H

struct AudioSample;
enum BridgeSound {
    SOUND_CLICK,                   /**< beep14.mac */
    SOUND_BEEP_11,                 /**< beep11.mac */
    SOUND_BUTTON,                  /**< softbop.mac */
    SOUND_SELECT,                  /**< beep7.mac */
    SOUND_TACTICAL,                /**< tactical.mac */
    SOUND_LEVEL,                   /**< level21.mac */
    SOUND_BEEP_1,                  /**< beep1.mac */
    BRIDGE_SOUND_COUNT
};
extern AudioSample *g_bridge_sounds[BRIDGE_SOUND_COUNT];   /**< DOS 0x210924 */

#endif
