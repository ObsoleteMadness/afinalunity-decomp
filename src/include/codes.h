/** @file codes.h  Names for the code numbers that several modules share.
 *
 *  The tactics words come from the original's own token table (DOS 0x165b6c, 24 bytes per word) and its operator tables
 *  after it [data].  The other names are ours, from what the code does with each number. */
#ifndef TREK_CODES_H
#define TREK_CODES_H

/** What main_loop runs next; also a bridge hotspot's action and the result of a screen. */
enum Screen {
    SCREEN_NONE = -1,            /**< taken for the bridge */
    SCREEN_BRIDGE = 0,           /**< bridge_loop 0x61d75 */
    SCREEN_TRANSPORTER = 1,      /**< transporter_room_loop 0x696db; result 0x0b = beam down */
    SCREEN_VIEWSCREEN = 2,       /**< bridge_viewscreen_session 0x63278 */
    SCREEN_ASTRO = 4,            /**< astro 0x4828f */
    SCREEN_COMPUTER = 5,         /**< computer 0x55723 */
    SCREEN_TACTICAL = 7,         /**< the tactical screen: space_run_combat then mech_check_game_over */
    SCREEN_ENGINEERING = 9,      /**< mech_engineering_frame then mech_check_game_over */
    SCREEN_HOLODECK = 10,        /**< holodeck_run */
    SCREEN_ENDING = 0xfe,        /**< game ended; entrance = ending code (cpputils_run_ending) */
    SCREEN_QUIT = 0xff,
    SCREEN_AWAY_RESUME = 0xff00  /**< re-enter the away mission */
};

/** A next screen with an argument for it in the second byte: for SCREEN_ASTRO 1 = show the course that waits
 *  (g_course_*), for SCREEN_ENDING the ending code. */
#define SCREEN_WITH_ARG(screen, arg) ((arg) << 8 | (screen))
#define SCREEN_CODE(next) ((next) & 0xff)
#define SCREEN_ARG_BITS(next) ((next) & 0xff00)

#define SCREEN_ARG_RESUME 0xff          /**< the argument of SCREEN_AWAY_RESUME */

/** Bridge hotspots that are not screens. */
enum HotspotCode {
    HOTSPOT_READY_ROOM_DOOR = 0x30, HOTSPOT_TURBOLIFT_DOOR = 0x31, HOTSPOT_ADVICE = 0x32,
    HOTSPOT_CREW_1 = 0x33, HOTSPOT_CREW_2 = 0x34, HOTSPOT_CREW_3 = 0x35, HOTSPOT_CREW_4 = 0x36
};

/** g_difficulty. */
enum Difficulty { DIFFICULTY_EASY = 0, DIFFICULTY_NORMAL = 1, DIFFICULTY_HARD = 2 };

#endif
