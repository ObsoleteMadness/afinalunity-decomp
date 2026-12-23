/** @file panel.h  The controls of the tactical, engineering and away screens: a panel is a list of items, each of which
 *  shows one control.  panel_draw (DOS 0x31144) draws them, screenio_add_* (0x29621...) build the tactical panels and
 *  mech_build_panel_items the engineering ones. */
#ifndef TREK_PANEL_H
#define TREK_PANEL_H
#include "types.h"
struct AudioSample;
struct EngineeringUnit;
struct ListNode;
/** Operands of the tactics actions MENU and BUTTON, which add or remove a heading or a button of the open one. */
struct TacticMenu {
    int untouched_at_start;   /**< +0x00 */
    int id;                        /**< +0x04 of a button: the number of the page that it runs */
    int offset;                    /**< +0x08 of a button: the place of that page in the script */
    int shown;                     /**< +0x0c add it, or remove it */
    char label[1];                 /**< +0x10 */
};
/** A row of the drop-down menus: a heading with the list of the buttons under it, or a button (allocator tags Menu and Button). */
enum MenuRowKind { MENU_ROW_BUTTON = 1, MENU_ROW_HEADING = 2 };
struct MenuHeading {
    int kind;                      /**< +0x00 MenuRowKind */
    int open;                      /**< +0x04 its buttons are shown */
    TacticMenu *item;              /**< +0x08 what it stands for: the operands of the tactics action that added it */
    ListNode *buttons;                 /**< +0x0c list of its buttons */
};
#pragma pack(1)

/** What an item shows (PanelItem::type). */
enum PanelItemType {
    PANEL_BUTTON = 1,              /**< PanelButton */
    PANEL_LABEL = 2,               /**< PanelLabel */
    PANEL_FRAME = 3,               /**< ShortRect */
    PANEL_GAUGE = 4,               /**< Gauge */
    PANEL_LAMP = 5,                /**< PanelLamp; the page tabs are lamps */
    PANEL_IMAGE = 6,               /**< PanelImage */
    PANEL_TOGGLE = 7,              /**< PanelToggle */
    PANEL_ANIMATION = 8,           /**< PanelAnimation */
    PANEL_SENSOR = 9,              /**< PanelSensor */
    PANEL_CHECKBOX = 10,           /**< PanelCheckbox */
    PANEL_TEXT_BUTTON = 11,        /**< PanelTextButton */
    PANEL_SMALL_LABEL = 12         /**< PanelLabel */
};

struct PanelButton;
struct PanelLabel;
struct ShortRect;
struct Gauge;
struct PanelLamp;
struct PanelImage;
struct PanelToggle;
struct PanelAnimation;
struct PanelSensor;
struct PanelCheckbox;
struct PanelTextButton;
/** The place of a picture or of a click area on the screen, with its size.  The original's static tables fill in all
 *  six numbers: width is right - left and height bottom - top. [data: 0x166f04, 0x166934, 0x166b1c, 0x167604] */
#define PANEL_RECT_FIELDS int left, top, right, bottom, width, height
struct PanelRect { PANEL_RECT_FIELDS; };   /* 0x18 bytes */
/** Gives a panel item the click area of the control it shows. */
#define TAKE_CLICK_AREA(ITEM, CONTROL) \
    ITEM.left = CONTROL.area.left; \
    ITEM.top = CONTROL.area.top; \
    ITEM.right = CONTROL.area.right; \
    ITEM.bottom = CONTROL.area.bottom

/** What a panel item runs: on_over gets the item, the others its control. */
typedef int PanelHandler(void *control);

/** One item of a panel. */
struct PanelItem {   /* 0x54 bytes */
    signed char visible;           /**< +0x00 */
    byte _pad01[3];
    int left, top, right, bottom;  /**< +0x04 where a click hits it */
    int width, height;             /**< +0x14 set by nothing: the items keep only the four edges */
    int type;                      /**< +0x1c PanelItemType */
    union {                        /**< +0x20 the control, by type */
        void *widget;
        PanelButton *button;
        PanelLabel *label;
        ShortRect *frame;
        Gauge *gauge;
        PanelLamp *lamp;
        PanelImage *image;
        PanelToggle *toggle;
        PanelAnimation *animation;
        PanelSensor *sensor;
        PanelCheckbox *checkbox;
        PanelTextButton *text_button;
    };
    AudioSample *sound;                   /**< +0x24 played by a click, or 0 */
    int next_click;                /**< +0x28 game clock before which clicks are ignored */
    signed char enabled;           /**< +0x2c the control's state at the start, from the difficulty */
    byte unused_flag;
    byte _pad2e[2];
    const char *help_text;         /**< +0x30 */
    PanelHandler *on_over;                 /**< +0x34 */
    PanelHandler *on_press;                /**< +0x38 */
    PanelHandler *on_click;                /**< +0x3c before on_press */
    PanelHandler *on_release;              /**< +0x40 after on_press */
    void *next_in_ring;            /**< +0x44 the next of a group of which only one can be on */
    char has_draw;                 /**< +0x48 draw is set */
    byte _pad49[3];
    PanelHandler *draw;                    /**< +0x4c drawn while the pointer is on it */
    short unused_value;
    short _pad52;
    void init();   /**< DOS 0x28834: Clears a panel control and enables it. */
};

/** A panel: its items, counted. */
struct Panel {   /* 0x10 bytes */
    unsigned count;
    PanelItem *items;              /**< +0x04 */
    int untouched_after_items[2];   /**< +0x08 */
};

/** The fields of a button with two pictures. */
#define PANEL_BUTTON_FIELDS \
    char locked;                   /**< +0x00 stays lit, or blinks */ \
    signed char pressed;           /**< +0x01 */ \
    byte _pad02[2]; \
    int time;                      /**< +0x04 clock time of the next change */ \
    PanelRect picture;             /**< +0x08 */ \
    PanelRect area;                /**< +0x20 takes the clicks */ \
    void *image;                   /**< +0x38 */ \
    void *pressed_image            /**< +0x3c */

/** A button with two pictures. */
struct PanelButton { PANEL_BUTTON_FIELDS; };   /* 0x40 bytes */

/** A button with a text, for the tactical menu.  (Not derived from PanelButton: a table of them is initialised with a list.) */
struct PanelTextButton {   /* 0x58 bytes */
    PANEL_BUTTON_FIELDS;
    MenuHeading *menu;             /**< +0x40 the heading it opens */
    int item;                      /**< +0x44 becomes g_menu_selected */
    int selectable;                /**< +0x48 0: it only opens its menu; else an icon stands before the text */
    char *text;                    /**< +0x4c */
    int text_x, text_y;            /**< +0x50 */
};

struct PanelLabel { int left, top, right, bottom; char *text; };                                     /* 0x14 bytes */
struct ShortRect { short left, top, right, bottom; };
struct PanelImage { PANEL_RECT_FIELDS; void *image; };                                               /* 0x1c bytes */
struct PanelCheckbox { char on; byte _pad01[3]; int left, top, right, bottom; int color; int time; };   /* 0x1c bytes */

/** A lamp or page tab: one picture lit, another unlit. */
struct PanelLamp {   /* 0x40 bytes */
    char lit;                      /**< +0x00 */
    byte _pad01[3];
    void *lit_image, *unlit_image; /**< +0x04 */
    int panel;                     /**< +0x0c the page a tab stands for */
    PanelRect picture;             /**< +0x10 */
    PanelRect area;                /**< +0x28 takes the clicks */
};

/** A button with a lamp of its own. */
struct PanelToggle {   /* 0x68 bytes */
    char pressed;                  /**< +0x00 */
    byte _pad01[3];
    int time;                      /**< +0x04 clock time of the release */
    int left, top, right, bottom;  /**< +0x08 the picture */
    int light_x, light_y, light_right, light_bottom;   /**< +0x18 */
    int width, height;             /**< +0x28 of the picture */
    PanelRect area;                /**< +0x30 takes the clicks */
    void *image, *pressed_image;   /**< +0x48 */
    int light_width, light_height;                     /**< +0x50 the sizes of the two light pictures */
    int pressed_light_width, pressed_light_height;     /**< +0x58 */
    void *light, *pressed_light;   /**< +0x60 */
};

/** One of three pictures. */
struct PanelAnimation {   /* 0x40 bytes */
    PANEL_RECT_FIELDS;             /**< +0x00 the picture */
    PanelRect area;                /**< +0x18 takes the clicks */
    void *frames[3];               /**< +0x30 */
    unsigned frame;                /**< +0x3c */
};
enum { PANEL_FRAME_OFF = 2 };      /**< PanelAnimation::frame of the sensor lamps: nothing in that direction */

/** The sensor view of a ship: two pictures side by side. */
struct PanelSensor {   /* 0x68 bytes */
    PanelRect picture;             /**< +0x00 */
    PanelRect area;                /**< +0x18 takes the clicks */
    void *left_image, *right_image;   /**< +0x30 */
    void *units[12];               /**< +0x38 the engineering units it lights up (camera_map_scanner_units) */
};

/** A bar for a value with a pointer at a second one.  Drawn by gauge_draw (DOS 0x3228c). */
struct Gauge {   /* 0x30 bytes */
    int marker;                    /**< +0x00 the value asked for */
    int value;                     /**< +0x04 the bar */
    int drawn_marker, drawn_value; /**< +0x08 what is drawn, -1 for nothing */
    int left, top;                 /**< +0x10 */
    int flags;                     /**< +0x18 GAUGE_* */
    int unused_table_values[2];            /**< +0x1c not read; the original's table holds 1, then 18 (0 for some) */
    int unused_timer;                 /**< +0x24 cleared by gl_reset_timers, never read */
    void *image;                   /**< +0x28 the bar at its full length, or the icon */
    EngineeringUnit *unit;         /**< +0x2c the unit it shows */
    void draw_icons();   /**< DOS 0x319a4: Draws a gauge of ten icons (GAUGE_ICONS): the image once a point, a border, and a... */
    void draw_wide();   /**< DOS 0x31c7e: Draws a gauge of ten wide boxes (GAUGE_WIDE): those past the marker are greyed, those... */
    void draw_ten();   /**< DOS 0x31e3a: Draws a gauge of ten boxes (GAUGE_TEN) over its image: the boxes past the value are... */
    void draw_segments();   /**< DOS 0x32116: Draws a per cent gauge of twenty segments (GAUGE_SEGMENTS): the value behind, the... */
    void draw();   /**< DOS 0x3228c: Draws a gauge in the style its flags ask for. The plain one is a 120 pixel per cent... */
    void init_tenths(int unit);   /**< DOS 0x86f39:  */
    void init_percent(int unit);   /**< DOS 0x888b2:  */
};
/** Gauge::flags. */
enum {
    GAUGE_SETS_UNIT = 0xf,         /**< mask: not 0 when dragging the gauge changes its unit [inf] */
    GAUGE_SMALL_KNOB = 0x10, GAUGE_LARGE_KNOB = 0x20,
    GAUGE_KNOB_SIZE = 0xf0,        /**< mask of the two */
    GAUGE_WIDE = 0x40,             /**< ten wide boxes */
    GAUGE_ICONS = 0x100,           /**< one icon a point, 0..10 */
    GAUGE_TARGET = 0x200,          /**< a second bar for the unit's stability */
    GAUGE_SEGMENTS = 0x400,        /**< twenty segments, both values in per cent */
    GAUGE_FIXED = 0x800,           /**< cannot be dragged */
    GAUGE_TEN = 0x1000             /**< ten boxes */
};
#pragma pack()
#define GAUGE_COUNT 70                  /**< the gauges of the engineering panels */
extern Gauge g_unit_gauges[GAUGE_COUNT];   /**< DOS 0x161364 */

#endif
