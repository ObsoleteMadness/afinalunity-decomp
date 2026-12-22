/** @file space_env.h  The space-combat screen's shared record (g_space_env, DOS 0x1896a4).  Layout from spcutil_init_panels
 *  (0x83436), which binds every part to its art. [asm] */
#ifndef SPACE_ENV_H
#define SPACE_ENV_H
#pragma pack(1)

/** One control of a combat panel. */
struct PanelControl {
    byte reserved_00[0x20];
    byte *indicator;               /**< +0x20 lamp state byte; cleared for the five toggles of panel 3 */
    void *image;                   /**< +0x24 */
    byte reserved_28[4];
    byte state;                    /**< +0x2c */
    byte reserved_2d[0x27];
};
/** One of the six combat panels: the first 29 controls are common to all. */
struct CombatPanel {
    unsigned control_count;
    PanelControl *controls;        /**< +0x04 */
    byte reserved_08[8];
};
struct PanelTextRow { byte reserved_00[0x10]; char *text; };                                      /**< 0x14 bytes */
struct PanelButton { byte reserved_00[0x38]; void *released, *pressed; };                         /**< 0x40 bytes */
struct PanelTab { byte state; byte reserved_01[3]; void *released, *pressed; int panel; byte reserved_10[0x30]; };  /**< 0x40 bytes */
struct PanelGauge { byte reserved_00[0x28]; void *image; int reserved_2c; };                       /**< 0x30 bytes */
struct PanelPicture { byte reserved_00[0x18]; void *image; };                                     /**< 0x1c bytes */
struct PanelTabButton { byte reserved_00[0x38]; void *released, *pressed; byte reserved_40[0x18]; };   /**< 0x58 bytes */
struct PanelCycler { byte reserved_00[0x30]; void *states[3]; int state; };                       /**< 0x40 bytes; three pictures and the one shown (+0x3c) */
struct PanelLight { void *off, *on; byte reserved_08[0x10]; };                                     /**< 0x18 bytes */
struct PanelScanner { byte reserved_00[0x98]; void *frame, *grid; void *combat_picture; };
/** The record itself. */
struct SpaceEnv {
    byte reserved_00[0xc];
    void **art;                    /**< +0x0c pictures of the panels, by number */
    int reserved_10;
    CombatPanel panels[6];         /**< +0x14 */
    byte drawn;
    byte delegate_on;               /**< +0x75 initial state of a control of panel 3 */
    byte reserved_76[2];
    PanelPicture *pictures;        /**< +0x78 */
    PanelTab *tabs;                /**< +0x7c */
    void *unused_80;
    PanelTextRow *scanner_rows;    /**< +0x84 21 text rows */
    PanelGauge *gauges;            /**< +0x88 */
    PanelButton *buttons;          /**< +0x8c */
    PanelLight *lights;            /**< +0x90 */
    PanelCycler *cyclers;          /**< +0x94 */
    PanelScanner *scanner;         /**< +0x98 */
    void *unused_9c;
    PanelTabButton *tab_buttons;   /**< +0xa0 */
    void **images;                 /**< +0xa4 */
};
#pragma pack()
extern SpaceEnv *g_space_env;   /**< DOS 0x1896a4 */
#endif
