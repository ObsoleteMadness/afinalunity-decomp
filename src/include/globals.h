/** @file globals.h
 *  @brief Game-wide variables of the DOS image that several modules share, with their DOS addresses.
 *  A variable that one module (or a module with its own typed view) uses is declared in that module instead. */
#ifndef TREK_GLOBALS_H
#define TREK_GLOBALS_H
#include "hail.h"
#include "types.h"

/** The screen palette g_palette: red, green and blue of 256 colours.  STANDARD.PAL holds its upper half. */
#define PALETTE_BYTES (256 * 3)
/** The screen buffer g_frame_buffer. */
#define FRAME_BYTES (640 * 480)

struct AstroStat;
class Sprite;
class NewwinsWindow;
extern dword g_game_clock;                 /**< DOS 0x159554: the game clock, 0x123 units a second */
extern int g_mouse_buttons;          /**< DOS 0x158394: the mouse buttons held down */
extern WorldObj *g_vmstate;                 /**< DOS 0x2115b8: the script VM's world state (screen, world, inventory, flags) */
extern AstroStat *g_ast_stat;               /**< DOS 0x210764: the astrogation state record */
extern int g_difficulty;             /**< DOS 0x18955c: the difficulty level */
extern int g_ui_mode;                /**< DOS 0x167744: which engineering or tactical page is open */
extern int g_savegame_index;         /**< DOS 0x189508: the save slot in use */
extern byte g_install_path;           /**< DOS 0x189560: Path= of STTNG.INI, the game's directory */
extern byte g_mission_crew;           /**< DOS 0x16119c: the crew the away team starts with */
extern byte g_location_table;         /**< DOS 0x159f38: the places the astrogation list names */
extern void * g_bridge_hotspots;            /**< DOS 0x160a94: the bridge's hotspots, 11 records of 0x24 bytes */
struct MovieEntry;
extern MovieEntry *g_movie_table;        /**< DOS 0x18a630: the movie name table */
extern int g_fvf_state;              /**< DOS 0x1897a4: the FVF player's state */
extern int g_playing_samples;        /**< DOS 0x18ee78: every sample that plays or waits */
extern int g_current_voice;          /**< DOS 0x210750: the voice sample that is being spoken */
extern int g_hail_target;            /**< DOS 0x210974: the object the ship is hailing */
extern int g_space_mode;             /**< DOS 0x210ae8: which part of the space screen is active */
extern int g_countdown_deadline;     /**< DOS 0x210d8c: game time at which the ship is lost */
extern int g_life_support_last;      /**< DOS 0x164bdc: game time of the last life-support check */
extern int g_life_support_timer;     /**< DOS 0x210d40: the time the crew survive without life support */
extern int g_ai_active;              /**< DOS 0x210dc0: the enemy ships' computer pilots are running */
extern Camera *g_camera;                    /**< DOS 0x211344: the space camera */
extern Combat *g_combat_state;              /**< DOS 0x211380: the battle's shared record */
extern Doab *g_tricord_topics;              /**< DOS 0x210088: the lines the tricorder window lists */
struct MenuHeading;
extern MenuHeading *g_combat_menu;                 /**< DOS 0x2113c8: the open pop-up menu of the space screen */
extern MonoScreen *g_mono_screen;        /**< DOS 0x20fc58: the monochrome debug screen (lib/win.cpp) */
extern MonoWindow *g_mono_print_window;      /**< DOS 0x20fc5c: the debug window mono_print writes to */
extern int g_mono_stdio_buf;         /**< DOS 0x20fc60: text buffer of mono_print */
extern byte g_mono_modal_flag;        /**< DOS 0x20fc54: nonzero while a debug dialog takes the input */
#endif
