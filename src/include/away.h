/** @file away.h
 *  @brief The away-mission screen (objects/awayteam.cpp): its HUD windows, verb buttons, inventory row and status line. */
#ifndef TREK_AWAY_H
#define TREK_AWAY_H
#include "newwins.h"
#include "object.h"
#include "resmgr.h"
#include "panel.h"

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
    int unused_04;                /**< +0x04 always 0 */
    Sprite *sprite;                /**< +0x08 its icon */
};

/** One of the four verb buttons (0xc bytes). */
struct AwayVerbButton {
    NewwinsWindow *window;
    void *image;                   /**< +0x04 */
    void *selected_image;          /**< +0x08 drawn for the current verb */
};

struct ScreenPoint { short x, y; };
struct PathPoint { int x, y, reserved_08, reserved_0c; };
struct ClipRect { int left, top, right, bottom; };

#include "regions.h"

/** An entry of the object queue (g_away_object_list): something a crew member is still doing. */
struct QueuedAction {
    unsigned char type;            /**< +0x00 4: walking */
    byte reserved_01[0xb];
    int object;                    /**< +0x0c who */
    short x;                       /**< +0x10 where to */
    short reserved_12;
    short y;                       /**< +0x14 */
};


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
extern void *g_away_unused_sound;                /**< DOS 0x20fd90 never loaded [inf] */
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
