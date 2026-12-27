/** @file colors.h
 *  @brief Colours of STANDARD.PAL, which every screen loads at 0x80..0xff, and the fonts [data].
 *  @details The palette is made of ramps, each from dark to bright.  Colours below 0x80 belong to the picture of the screen. */
#ifndef COLORS_H
#define COLORS_H

enum StandardColor {
    COLOR_BLACK = 0x80,
    COLOR_GREY_1, COLOR_GREY_2, COLOR_GREY_3, COLOR_GREY_4, COLOR_GREY_5, COLOR_GREY_6, COLOR_GREY_7, COLOR_GREY_8, COLOR_GREY_9,
    COLOR_GREY_10, COLOR_GREY_11, COLOR_GREY_12, COLOR_GREY_13, COLOR_GREY_14,
    COLOR_WHITE = 0x8f,
    COLOR_CYAN = 0x90, COLOR_PINK, COLOR_MINT, COLOR_PALE_GREEN,
    COLOR_LEAF_0 = 0x94, COLOR_LEAF_1, COLOR_LEAF_2, COLOR_LEAF_3, COLOR_LEAF_4,       /**< green to yellow-green */
    COLOR_RED_0 = 0xa0, COLOR_RED_1, COLOR_RED_2, COLOR_RED_3, COLOR_RED_4, COLOR_RED_5, COLOR_RED_6, COLOR_RED_7,
    COLOR_BLUE_0 = 0xa8, COLOR_BLUE_1, COLOR_BLUE_2, COLOR_BLUE_3, COLOR_BLUE_4,
    COLOR_BLUE_5,                  /**< 0xad: text and frames of the ship's displays */
    COLOR_BLUE_6, COLOR_BLUE_7,
    COLOR_SKIN_0 = 0xb0, COLOR_SKIN_1, COLOR_SKIN_2, COLOR_SKIN_3, COLOR_SKIN_4, COLOR_SKIN_5, COLOR_SKIN_6, COLOR_SKIN_7,
    COLOR_GREEN_0 = 0xc0, COLOR_GREEN_1, COLOR_GREEN_2, COLOR_GREEN_3, COLOR_GREEN_4, COLOR_GREEN_5, COLOR_GREEN_6, COLOR_GREEN_7,
    COLOR_FIRE_0 = 0xc8, COLOR_FIRE_1, COLOR_FIRE_2, COLOR_FIRE_3, COLOR_FIRE_4, COLOR_FIRE_5, COLOR_FIRE_6, COLOR_FIRE_7,   /**< yellow to red */
    COLOR_VIOLET_0 = 0xd0, COLOR_VIOLET_1, COLOR_VIOLET_2, COLOR_VIOLET_3, COLOR_VIOLET_4, COLOR_VIOLET_5, COLOR_VIOLET_6, COLOR_VIOLET_7,   /**< bright to dark */
    COLOR_WHITE_LAST = 0xff        /**< white again, the palette's last entry */
};

/** FONT0.FON .. FONT9.FON (screen_select_font).  0 and 1 take the colours of screen_set_text_colors, the others have their own.
 *  A lit menu row or answer uses the font after the window's own: blue becomes grey. */
enum Font {
    FONT_SMALL = 0,                /**< 8 pixels high */
    FONT_TINY = 1,                 /**< 5 pixels, capitals only: its file ends after 'a', though its header says 0x7f [data] */
    FONT_BLUE = 2, FONT_GREY = 3,  /**< 16 pixels, the usual text */
    FONT_LARGE_BLUE = 4, FONT_LARGE_GREY = 5,   /**< 19 pixels */
    FONT_RED = 6, FONT_GREEN = 7,  /**< 16 pixels */
    FONT_CREDITS = 8,              /**< 21 pixels, in colours 0x79..0x7d of the credits' own palette */
    FONT_CREDITS_LARGE = 9         /**< 27 pixels */
};
/** Colours of the engineering picture's own palette (eng00a.pic, colours 0..0x7f), for its graph, gauges and labels. */
enum EngineeringColor { ENG_BLUE = 0xd, ENG_RED = 0x10, ENG_ORANGE = 0x14, ENG_GREEN = 0x23 };

/** The see-through colour of sprites and pictures. */
#define TRANSPARENT_COLOR 0xd

#endif
