/** @file globals.h
 *  @brief Game-wide variables of the DOS image that several modules share, with their DOS addresses.
 *  A variable that one module (or a module with its own typed view) uses is declared in that module instead. */
#ifndef TREK_GLOBALS_H
#define TREK_GLOBALS_H
#include "types.h"

extern undefined4 g_game_clock;             /**< DOS 0x159554: the game clock, 0x123 units a second */
extern undefined4 g_mouse_buttons;          /**< DOS 0x158394: the mouse buttons held down */
extern WorldObj *g_vmstate;                 /**< DOS 0x2115b8: the script VM's world state (screen, world, inventory, flags) */
extern undefined4 g_ast_stat;               /**< DOS 0x210764: the astrogation state record */
extern undefined4 g_difficulty;             /**< DOS 0x18955c: the difficulty level */
extern undefined4 g_ui_mode;                /**< DOS 0x167744: which engineering or tactical page is open */
extern undefined4 g_savegame_index;         /**< DOS 0x189508: the save slot in use */
extern undefined1 g_install_path;           /**< DOS 0x189560: Path= of STTNG.INI, the game's directory */
extern undefined1 g_mission_crew;           /**< DOS 0x16119c: the crew the away team starts with */
extern undefined1 g_location_table;         /**< DOS 0x159f38: the places the astrogation list names */
extern void * g_bridge_hotspots;            /**< DOS 0x160a94: the bridge's hotspots, 11 records of 0x24 bytes */
extern undefined4 g_movie_table;            /**< DOS 0x18a630: the movie name table */
extern undefined4 g_fvf_state;              /**< DOS 0x1897a4: the FVF player's state */
extern undefined4 g_playing_samples;        /**< DOS 0x18ee78: every sample that plays or waits */
extern undefined4 g_current_voice;          /**< DOS 0x210750: the voice sample that is being spoken */
extern undefined4 g_hail_target;            /**< DOS 0x210974: the object the ship is hailing */
extern undefined4 g_space_mode;             /**< DOS 0x210ae8: which part of the space screen is active */
extern undefined4 g_countdown_deadline;     /**< DOS 0x210d8c: game time at which the ship is lost */
extern undefined4 g_life_support_last;      /**< DOS 0x164bdc: game time of the last life-support check */
extern undefined4 g_life_support_timer;     /**< DOS 0x210d40: the time the crew survive without life support */
extern undefined4 g_ai_active;              /**< DOS 0x210dc0: the enemy ships' computer pilots are running */
extern Camera *g_camera;                    /**< DOS 0x211344: the space camera */
extern Combat *g_combat_state;              /**< DOS 0x211380: the battle's shared record (typed view: g_combat) */
extern Doab *g_tricord_topics;              /**< DOS 0x210088: the lines the tricorder window lists */
extern Menu *g_combat_menu;                 /**< DOS 0x2113c8: the open pop-up menu of the space screen */
extern WinSCREEN *g_mono_screen_raw;        /**< DOS 0x20fc58: the monochrome debug screen (typed view: g_mono_screen) */
extern undefined4 g_mono_print_window;      /**< DOS 0x20fc5c: the debug window mono_print writes to */
extern undefined4 g_mono_stdio_buf;         /**< DOS 0x20fc60: text buffer of mono_print */
extern undefined1 g_mono_modal_flag;        /**< DOS 0x20fc54: nonzero while a debug dialog takes the input */
#endif
