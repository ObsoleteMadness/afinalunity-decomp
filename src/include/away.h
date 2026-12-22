/** @file away.h
 *  @brief The away-mission screen (objects/awayteam.cpp): its HUD windows, verb buttons, inventory row and status line. */
#ifndef TREK_AWAY_H
#define TREK_AWAY_H
#include "newwins.h"
#include "object.h"
#include "resmgr.h"

/** The verb the next click performs (g_away_verb; keys L, W, T, U). */
enum AwayVerb { VERB_LOOK = 0, VERB_WALK = 1, VERB_TALK = 2, VERB_USE = 3 };   /* Watcom stores it in one byte */

/** Object ids the HUD treats specially. */
#define LAST_CREW_ID 0x10
#define TOOL_TRICORDER 0x7001
#define TOOL_COMMBADGE 0x7002
#define TOOL_PHASER 0x7003

/** One tool of the inventory row (0xc bytes). */
struct AwayItem {
    int id;                        /**< +0x00 object id */
    int unknown_04;                /**< +0x04 always 0 */
    Sprite *sprite;                /**< +0x08 its icon */
};

/** One of the four verb buttons (0xc bytes). */
struct AwayVerbButton {
    NewwinsWindow *window;
    void *image;                   /**< +0x04 */
    void *selected_image;          /**< +0x08 drawn for the current verb */
};

/** The parts of the combat and engineering panels, drawn by the first functions of awayteam.cpp. */
struct ImageItem { int x, y, right, bottom, unknown_10, unknown_14; void *image; };
struct LampItem {
    char lit;                      /**< +0x00 */
    byte pad_01[3];
    void *lit_image, *unlit_image; /**< +0x04 */
    int unknown_0c;
    int x, y, right, bottom;       /**< +0x10 */
};
struct ImagePair { int unknown_00[12]; void *left_image, *right_image; };
struct PanelButton {
    char unknown_00;
    signed char pressed;           /**< +0x01 */
    byte pad_02[2];
    int unknown_04;
    int x, y, right, bottom;       /**< +0x08 */
    int unknown_18[8];
    void *image, *pressed_image;   /**< +0x38 */
    int unknown_40[2];
    int has_icon;                  /**< +0x48 leaves room before the text */
    char *text;                    /**< +0x4c */
    int text_x, text_y;            /**< +0x50 */
};
struct PanelSlider {
    char dragging;                 /**< +0x00 [inf] */
    byte pad_01[3];
    int offset;                    /**< +0x04 [inf] */
    int x, y, right, bottom;       /**< +0x08 */
    int knob_x, knob_y;            /**< +0x18 */
    int unknown_20[10];
    void *image;                   /**< +0x48 */
    int unknown_4c[5];
    void *knob_image;              /**< +0x60 */
};
struct ShortRect { short left, top, right, bottom; };
struct LabelItem { int x, y, right, bottom; char *text; };
struct ColorBox { char selected; byte pad_01[3]; int x, y, right, bottom, color; };

/** A panel: a list of widgets, drawn by panel_draw (DOS 0x31144). */
#define PANEL_BUTTON        1   /* PanelButton */
#define PANEL_LABEL         2   /* LabelItem */
#define PANEL_FRAME         3   /* ShortRect */
#define PANEL_GAUGE         4   /* Gauge */
#define PANEL_LAMP          5   /* LampItem */
#define PANEL_IMAGE         6   /* ImageItem */
#define PANEL_SLIDER        7   /* PanelSlider */
#define PANEL_ANIMATION     8   /* AnimatedImage */
#define PANEL_IMAGE_PAIR    9   /* ImagePair */
#define PANEL_COLOR_BOX    10   /* ColorBox */
#define PANEL_TEXT_BUTTON  11   /* PanelButton */
#define PANEL_SMALL_LABEL  12   /* LabelItem */
struct PanelItem {
    signed char visible;           /**< +0x00 */
    byte unknown_01[0x1b];
    int type;                      /**< +0x1c PANEL_* */
    void *widget;                  /**< +0x20 */
    byte unknown_24[0x30];
};
struct Panel { unsigned count; PanelItem *items; };

/** A HUD gauge: a bar for a value with a pointer at a second one.  Drawn by gauge_draw (DOS 0x3228c). */
#define GAUGE_WIDE 0x40            /* ten wide boxes */
#define GAUGE_ICONS 0x100          /* one icon a point, 0..10 */
#define GAUGE_TARGET 0x200         /* a second bar for Gauge::target */
#define GAUGE_SEGMENTS 0x400       /* twenty segments, both values in per cent */
#define GAUGE_TEN 0x1000           /* ten boxes */
struct GaugeTarget {
    byte unknown_00[0x78];
    int value;                     /**< +0x78 per cent */
};
struct Gauge {
    int marker;                    /**< +0x00 */
    int value;                     /**< +0x04 */
    int unknown_08[2];
    int x, y;                      /**< +0x10 */
    unsigned long flags;           /**< +0x18 GAUGE_* */
    int unknown_1c[3];
    void *image;                   /**< +0x28 the bar at its full length, or the icon */
    GaugeTarget *target;           /**< +0x2c */
};

/** An image with three frames.  Drawn by awayteam_draw_animated_image (DOS 0x314cc). */
struct AnimatedImage {
    int x, y, right, bottom;
    int unknown_10[8];
    void *frames[3];               /**< +0x30 */
    unsigned frame;                /**< +0x3c */
};

struct ScreenPoint { short x, y; };
struct PathPoint { int x, y, unknown_08, unknown_0c; };
struct ClipRect { int left, top, right, bottom; };

/** The walk regions of a screen (WorldObj::screenData). */
#pragma pack(1)
struct RegionPoint { short x, y, unknown_04; };
struct RegionShape {
    byte unknown_00[3];
    signed char count;             /**< +0x03 */
    RegionPoint points[1];         /**< +0x04 */
};
struct ScreenRegion {
    int id;
    RegionShape *shape;
};
struct ScreenRegions {
    short count;
    ScreenRegion regions[1];       /**< +0x02 */
};
#pragma pack()

/** An entry of the object queue (g_away_object_list): something a crew member is still doing. */
struct QueuedAction {
    unsigned char type;            /**< +0x00 4: walking */
    byte unknown_01[0xb];
    int object;                    /**< +0x0c who */
    short x;                       /**< +0x10 where to */
    short unknown_12;
    short y;                       /**< +0x14 */
};

/** The combat state as the debug menu reads it. */
struct CombatControl { byte unknown_00[0x1c]; int debug; };
struct CombatShip { byte unknown_000[0x550]; CombatControl *control; };
struct CombatShips { unsigned count; int unknown_04[3]; CombatShip *ships[1]; };

extern int g_away_person;                    /**< DOS 0x20fda4 id of the crew member the player controls */
extern AwayVerb g_away_verb;                 /**< DOS 0x20fda8 */
extern AwayItem *g_away_selected_item;       /**< DOS 0x20fdac the tool in hand (an entry of g_away_items), 0 for none */
extern int g_away_items_size;                /**< DOS 0x20fdb0 entries allocated */
extern int g_away_first_item;                /**< DOS 0x20fdb4 first item on show */
extern int g_away_items_used;                /**< DOS 0x20fdb8 */
extern AwayItem *g_away_items;               /**< DOS 0x20fdbc */
extern int g_away_phaser_row;                /**< DOS 0x20fdc8 position of the phaser slider, 0..15; four rows a setting */
extern int g_away_phaser_frame;              /**< DOS 0x20fcac animation frame of the slider, 0..2 */
extern int g_away_in_world_tick;             /**< DOS 0x20fcb0 guards awayteam_world_tick against re-entry */
extern int g_away_in_tick;                   /**< DOS 0x20fcb4 guards awayteam_screen_tick against re-entry */
extern int g_away_phaser_redraw_time;        /**< DOS 0x20fcb8 */
extern AwayVerbButton g_away_verb_buttons[4];   /**< DOS 0x20fce0 indexed by VERB_* */
extern NewwinsWindow *g_away_item_windows[6];   /**< DOS 0x20fd10 the slots of the inventory row */
extern NewwinsWindow *g_away_screen_window;  /**< DOS 0x20fd28 the playfield */
extern NewwinsWindow *g_away_status_window;  /**< DOS 0x20fd2c the line under the picture */
extern NewwinsWindow *g_away_person_window;  /**< DOS 0x20fd30 portrait and health bar */
extern NewwinsWindow *g_away_hud_window;     /**< DOS 0x20fd34 parent of the HUD windows */
extern char *g_away_status_text;             /**< DOS 0x20fd38 what the status line shows, or 0 */
extern char g_away_status_buffer[80];        /**< DOS 0x20fd3c */
extern NewwinsWindow *g_away_phaser_slider;  /**< DOS 0x20fd70 0 without a phaser */
extern NewwinsWindow *g_away_phaser_panel;   /**< DOS 0x20fd74 */
extern NewwinsWindow *g_away_small_window;   /**< DOS 0x20fd78 the portrait: a click steps to the next crew member */
extern NewwinsWindow *g_away_scroll_up;      /**< DOS 0x20fd7c */
extern NewwinsWindow *g_away_scroll_down;    /**< DOS 0x20fd80 */
extern unsigned char g_away_use_started;     /**< DOS 0x20fd84 [inf] USE was pressed on an object and not released yet */
extern void *g_away_combadge_sound;          /**< DOS 0x20fd88 */
extern void *g_away_tricorder_sound;         /**< DOS 0x20fd8c */
extern void *g_away_sound_90;                /**< DOS 0x20fd90 never loaded [inf] */
extern MrgFile *g_away_images;               /**< DOS 0x20fd94 */
extern Sprite *g_away_person_sprite;         /**< DOS 0x20fd98 portrait of g_away_person */
extern short g_away_drag_x;                  /**< DOS 0x20fd9c where USE was pressed, -1 for nowhere */
extern short g_away_drag_y;                  /**< DOS 0x20fd9e */
extern unsigned char g_away_dragging;        /**< DOS 0x20fda0 an object is being dragged onto another */
extern unsigned char g_away_can_call_ship;   /**< DOS 0x20fda1 */
extern int g_away_locked_cursor;             /**< DOS 0x1597cc id of the object that holds the cursor, -1 for none */
extern int g_away_hover_id;                  /**< DOS 0x1597d0 object the status line describes, -1 for none */
extern char *g_away_verb_names[4];           /**< DOS 0x1597d4 "Look at", ... */

#endif
