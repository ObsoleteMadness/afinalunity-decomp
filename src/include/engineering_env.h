/** @file engineering_env.h  The engineering screen's record (g_engineering_env, DOS 0x1896a0). */
#ifndef ENGINEERING_ENV_H
#define ENGINEERING_ENV_H

#define MOST_POWER_STEP 5                /**< a unit charges by at most this much at a time */
#include "panel.h"
#include "mouse_state.h"
#pragma pack(1)

struct AudioSample;
/** The sounds of the engineering screen (EngEnv::sounds); the other three stay 0. */
enum EngineeringSound { ENG_SOUND_PANEL_CHANGE, ENG_SOUND_BUTTON };

/** The class name is the original's (allocator tag "EngEnv"). */
class EngEnv {   /* 0xcc bytes */
public:
    char open;                     /**< +0x00 */
    byte _pad01[3];
    MouseState mouse;          /**< +0x04 */
    Panel panels[5];               /**< +0x34 */
    void **images;                 /**< +0x84 the entries of eng01b.mrg */
    AudioSample *sounds[5];               /**< +0x88 EngineeringSound */
    byte untouched_after_sounds[0x10];   /**< +0x9c */
    signed char delegate_on;       /**< +0xac power is shared out automatically */
    byte _padad[3];
    PanelImage *pictures;          /**< +0xb0 */
    PanelLamp *tabs;               /**< +0xb4 one per panel */
    ShortRect *frames;             /**< +0xb8 */
    PanelLabel *labels;            /**< +0xbc */
    Gauge *gauges;                 /**< +0xc0 */
    PanelButton *buttons;          /**< +0xc4 */
    PanelToggle *delegate_switch;  /**< +0xc8 */
};
#pragma pack()
extern EngEnv *g_engineering_env;   /**< DOS 0x1896a0 */
#endif
