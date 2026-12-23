/** @file space_env.h  The space-combat screen's shared record (g_space_env, DOS 0x1896a4).  Layout from spcutil_init_panels
 *  (0x83436), which binds every part to its art. [asm] */
#ifndef SPACE_ENV_H
#define SPACE_ENV_H
#include "combat.h"
#include "panel.h"
#pragma pack(1)

struct AudioSample;
/** The class name is the original's (allocator tag "SpcEnv"). */
class SpcEnv {   /* 0xac bytes */
public:
    int open;                      /**< +0x00 */
    byte untouched_after_open[8];   /**< +0x04 */
    void **art;                    /**< +0x0c pictures of the panels, by number */
    int untouched_after_art;   /**< +0x10 */
    Panel panels[6];               /**< +0x14 the first 29 items are common to all */
    signed char full_view;         /**< +0x74 the view takes the whole screen */
    signed char delegate_on;       /**< +0x75 tactical is delegated */
    byte _pad76[2];
    PanelImage *pictures;          /**< +0x78 */
    PanelLamp *tabs;               /**< +0x7c */
    void *unused_art;
    PanelLabel *labels;            /**< +0x84 21 text rows */
    Gauge *gauges;                 /**< +0x88 */
    PanelButton *buttons;          /**< +0x8c */
    PanelToggle *toggles;          /**< +0x90 */
    PanelAnimation *animations;    /**< +0x94 */
    PanelSensor *sensors;          /**< +0x98 the target's and the player's */
    PanelCheckbox *checkboxes;     /**< +0x9c */
    PanelTextButton *text_buttons; /**< +0xa0 the seven lines of the menu */
    AudioSample **sounds;                 /**< +0xa4 */
    byte signature;                /**< +0xa8 SPACE_ENV_SIGNATURE while the record is valid */
    byte _pada9[3];
};
/** SpcEnv::signature of a valid record. */
#define SPACE_ENV_SIGNATURE 0xcf
#pragma pack()
extern SpcEnv *g_space_env;   /**< DOS 0x1896a4 */
#endif
