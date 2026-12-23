/** @file tactical_controls.h
 *  @brief Numbers of the controls on the six tactical panels: indexes of Panel::items, in the order spcutil_init_panels
 *  adds them (what each does: anim_register_callbacks).  The panels themselves are numbered by SpacePage. */
#ifndef TREK_TACTICAL_CONTROLS_H
#define TREK_TACTICAL_CONTROLS_H

/** A line of the tactical menu. */
enum TacticMenuItem { MENU_ITEM_BUTTON = 1, MENU_ITEM_HEADING = 2 };

#define TACTICAL_PANELS 6
/** The tactical screen\'s own sounds (SpaceEnv::sounds). */
enum SpaceSound {
    SPACE_SOUND_BEEP = 0, SPACE_SOUND_CLICK = 1, SPACE_SOUND_SELECT = 2, SPACE_SOUND_BUTTON = 3,
    SPACE_SOUND_TORPEDO = 4, SPACE_SOUND_KLINGON = 5, SPACE_SOUND_COMPUTER = 6, SPACE_SOUNDS = 7
};
/** The controls that all six panels start with. */
enum CommonControl {
    CONTROL_CLOSE = 0,             /**< hidden while a hail waits */
    CONTROL_FIRE_PHASERS = 16, CONTROL_FIRE_TORPEDO = 17, CONTROL_FIRE_ALL = 18, CONTROL_NEXT_CAMERA = 19, CONTROL_FULL_VIEW = 20,
    CONTROL_GRID_ZOOM_IN = 26, CONTROL_GRID_ZOOM_OUT = 27,
    CONTROL_ANSWER_HAIL = 28,      /**< takes the close button's place */
    COMMON_CONTROLS = 29
};
/** SPACE_PAGE_SHIELDS: the power of the six phaser banks. */
enum { CONTROL_SLIDERS_FULL = 29, CONTROL_SLIDERS_ZERO = 30, FIRST_PHASER_SLIDER = 0x1f, LAST_PHASER_SLIDER = 0x24 };
/** SPACE_PAGE_TORPEDOES: ten buttons for the torpedo spread, 0 to 45 degrees. */
enum { CONTROL_SPREAD_TEXT = 30, FIRST_SPREAD_BUTTON = 0x21, LAST_SPREAD_BUTTON = 0x2a, CONTROL_FORE_TORPEDO_GAUGE = 43, CONTROL_AFT_TORPEDO_GAUGE = 44 };
/** SPACE_PAGE_OVERVIEW. */
enum {
    CONTROL_SHIELDS = 31, CONTROL_WEAPONS = 32, CONTROL_SELF_DESTRUCT = 33, CONTROL_DELEGATE = 0x22,
    FIRST_ALERT_BOX = 0x23, LAST_ALERT_BOX = 0x27   /**< one for each AlertLevel */
};
/** SPACE_PAGE_TACTICS: seven rows of the tactics menu. */
enum { FIRST_MENU_ROW = 0x1e, MENU_ROWS = 7, CONTROL_MENU_UP = 37, CONTROL_MENU_DOWN = 38, CONTROL_MENU_ENGAGE = 39 };
#endif
