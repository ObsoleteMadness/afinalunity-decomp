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
#define SCREEN_ARG_RESUME 0xff          /**< the argument of SCREEN_AWAY_RESUME */
/** adminmnu_run: the menu was closed with nothing chosen. */
#define ADMIN_CLOSED 0xff
/** The world of an object id: its high word. */
#define OBJECT_WORLD(id) ((id) >> 16)

/** Bridge hotspots that are not screens. */
enum HotspotCode {
    HOTSPOT_READY_ROOM_DOOR = 0x30, HOTSPOT_TURBOLIFT_DOOR = 0x31, HOTSPOT_ADVICE = 0x32,
    HOTSPOT_CREW_1 = 0x33, HOTSPOT_CREW_2 = 0x34, HOTSPOT_CREW_3 = 0x35, HOTSPOT_CREW_4 = 0x36
};

/** ShipR::kind. */
enum ShipResultKind { SHIP_RESULT_MOVIE = 0, SHIP_RESULT_COMPUTER = 1 };

/** g_difficulty. */
enum Difficulty { DIFFICULTY_EASY = 0, DIFFICULTY_NORMAL = 1, DIFFICULTY_HARD = 2 };

/** The kind of a hail (COMMUNICATE result, g_pending_hail.type). */
enum HailType {
    HAIL_FROM_SHIP = 0,            /**< "Captain, we are being hailed." */
    HAIL_SUBSPACE = 1,             /**< "...something on a subspace frequency." */
    HAIL_FROM_PLANET = 2,
    HAIL_FROM_BEACON = 3,
    HAIL_BRIDGE_SCREEN_OFF = 4,    /**< a bridge conversation with the viewscreen switched off */
    HAIL_BRIDGE_SCREEN_ON = 5,
    HAIL_NO_CONVERSATION = 6,      /**< the prompt only: the conversation is dropped */
    HAIL_ON_VIEWSCREEN = 7,        /**< in combat: repeated until it is answered */
    HAIL_BRIDGE_LINE = 8,          /**< a line on the bridge; in combat an audio cue */
    HAIL_SKIP = 9,
    HAIL_TO_TACTICAL = 10,         /**< go to the tactical screen */
    HAIL_NEXT_BATTLE = 11,         /**< chain to another battle screen */
    HAIL_AI_OFF = 12,              /**< release the story's combat lock */
    HAIL_END_COMBAT = 13,          /**< back to the bridge */
    HAIL_NOTHING = 14,
    HAIL_AI_ON = 15,               /**< set the story's combat lock */
    HAIL_SHIPS_WARP_OUT = 16,      /**< every ship warps out, 5 s apart; elsewhere like 10 */
    HAIL_SET_TRIGGER = 17          /**< elsewhere than combat: like 11 */
};

/** CombatShip::ship_class, by the model's file name (geoload_classify_combat_model). */
enum ShipClass {
    SHIP_CHODAK = 0, SHIP_ROMULAN = 1, SHIP_ENTERPRISE = 2, SHIP_KLINGON = 3, SHIP_PROBE = 4, SHIP_FERENGI = 5,
    SHIP_STARBASE = 6, SHIP_GARIDIAN = 7, SHIP_SHUTTLE = 8, SHIP_MOTHER = 9, SHIP_BX = 10   /* models "bx" */
};

/** The balance of a battle as ai_battle_report_number sees it: the number of the battle script that the ships run
 *  (CombatShip::scripts).  Scripts 2 and 3 run when a side fires first. */
enum BattleScript {
    BATTLE_PLAYER_FIRES = 2, BATTLE_ENEMY_FIRES = 3,
    BATTLE_EVEN = 5, BATTLE_ENEMY_AHEAD = 6, BATTLE_PLAYER_AHEAD = 7, BATTLE_ENEMY_WINS = 9, BATTLE_PLAYER_WINS = 10
};

/** The level of detail of the ship models, and the drawing flags that stand for it. */
enum DetailLevel { DETAIL_HIGH = 0, DETAIL_MEDIUM = 1, DETAIL_LOW = 2 };
enum DetailFlags {
    DETAIL_FLAGS_HIGH = 0,
    DETAIL_FLAGS_MEDIUM = 0x3000,  /**< no textures */
    DETAIL_FLAGS_LOW = 0x3800      /**< and no Gouraud shading */
};

/** EngineeringUnit::type. */
enum UnitType {
    UNIT_PHASER = 1, UNIT_TORPEDO = 2, UNIT_IMPULSE = 3, UNIT_WARP = 4, UNIT_FUSION_REACTOR = 5, UNIT_WARP_CORE = 6,
    UNIT_SHIELD = 7, UNIT_SENSOR = 8, UNIT_TRACTOR = 9, UNIT_LIFE_SUPPORT = 10, UNIT_COMPUTER = 11, UNIT_TYPE_12 = 12,
    UNIT_POWER_GRID = 13,
    UNIT_ANY = 0x100e              /**< every type, for the functions that change all units of a type */
};

/** The Enterprise's engineering units, in the order of SHIPUNIT::units (names from the unit table, tools/re/ship_units.py). */
enum EnterpriseUnit {
    ENT_DORSAL_FORE_SHIELD = 0, ENT_VENTRAL_FORE_SHIELD, ENT_NACELLE_PORT_SHIELD, ENT_LATERAL_SHIELD,
    ENT_NACELLE_STARBOARD_SHIELD, ENT_HULL_SHIELD, ENT_DORSAL_AFT_SHIELD, ENT_VENTRAL_AFT_SHIELD, ENT_LATERAL_SENSOR,
    ENT_LONG_RANGE_SENSOR, ENT_HULL_LATERAL_SENSOR, ENT_LOWER_PLATFORM_SENSOR, ENT_AFT_LATERAL_SENSOR,
    ENT_DORSAL_PHASERS, ENT_VENTRAL_PHASERS, ENT_FORE_PHASERS, ENT_AFT_PHASERS, ENT_PORT_PHASERS,
    ENT_STARBOARD_PHASERS, ENT_FORE_TORPEDO, ENT_AFT_TORPEDO, ENT_MAIN_TRACTOR, ENT_FORE_TRACTOR, ENT_LIFE_SUPPORT,
    ENT_ENGINEERING_COMPUTER, ENT_PORT_COMPUTER, ENT_STARBOARD_COMPUTER, ENT_PORT_WARP, ENT_STARBOARD_WARP,
    ENT_MAIN_IMPULSE, ENT_PORT_IMPULSE, ENT_STARBOARD_IMPULSE, ENT_POWER_GRID, ENT_FUSION_REACTOR, ENT_WARP_CORE,
    ENT_UNIT_COUNT
};

/** The engineering units of every other ship. */
enum OtherShipUnit {
    SHIP_FORE_SHIELD = 0, SHIP_PORT_SHIELD, SHIP_DORSAL_SHIELD, SHIP_AFT_SHIELD, SHIP_STARBOARD_SHIELD,
    SHIP_VENTRAL_SHIELD, SHIP_SHORT_RANGE_SENSOR, SHIP_LONG_RANGE_SENSOR, SHIP_FORE_PHASERS, SHIP_AFT_PHASERS,
    SHIP_FORE_TORPEDO, SHIP_AFT_TORPEDO, SHIP_TRACTOR, SHIP_LIFE_SUPPORT, SHIP_COMPUTER, SHIP_WARP, SHIP_IMPULSE,
    SHIP_POWER_GRID, SHIP_FUSION_REACTOR, SHIP_WARP_CORE, SHIP_UNIT_COUNT
};

/** damage_modify_system / damage_apply_command. */
enum DamageCommand { DAMAGE_REPAIR = 1, DAMAGE_DESTROY = 2, DAMAGE_ADD = 3, DAMAGE_REMOVE = 4 };

/** units_control_audio's mode; a playing slot remembers it as its state. */
enum UnitAudioMode {
    UNIT_AUDIO_AMBIENT = 0,        /**< change the ambient track */
    UNIT_AUDIO_SAMPLE = 1,         /**< play a loaded sample */
    UNIT_AUDIO_STREAM = 2,         /**< play a file once */
    UNIT_AUDIO_STOP_ALL = 3,
    UNIT_AUDIO_STREAM_KEPT = 4,    /**< as 2, but the sample is not freed when it is stopped */
    UNIT_AUDIO_STREAM_LOOP = 5,
    UNIT_AUDIO_STOP_ONE = 6
};

/** The four kinds of a tactics instruction. */
#define TACTIC_WORDS_LIMIT 50           /**< a higher word number is an error in the script */
enum TacticKind { TACTIC_TEST = 0, TACTIC_ACTION = 1, TACTIC_BRANCH = 2, TACTIC_PAGE = 3 };

/** The words of the tactics language: an instruction's subtype, a subject or an axis. */
enum TacticWord {
    TACTIC_BUTTON = 1, TACTIC_PUSH = 2, TACTIC_POP = 3, TACTIC_GOTO = 4, TACTIC_GOTO_ONCE = 5, TACTIC_SWITCH_ONE = 6,
    TACTIC_PRINT = 7, TACTIC_FIRE = 8, TACTIC_FOLLOW = 9, TACTIC_FLUSH = 10, TACTIC_HEADING = 11, TACTIC_CLIMB = 12,
    TACTIC_BANK = 13, TACTIC_SPEED = 14, TACTIC_POS = 15, TACTIC_PHASER = 16, TACTIC_PHOTON = 17, TACTIC_SYSTEM = 18,
    TACTIC_STORY = 19, TACTIC_THIS = 20, TACTIC_ALL = 21, TACTIC_RAND = 22, TACTIC_PROXIMITY = 23, TACTIC_FOE = 24,
    TACTIC_FRIEND = 25,            /**< as a subject: the script's own ship */
    TACTIC_TARGET = 26, TACTIC_BEARING = 27, TACTIC_FIRED = 28, TACTIC_DELTA = 29, TACTIC_SKILL = 30,
    TACTIC_PAGE_WORD = 31, TACTIC_DEBUG = 32, TACTIC_GOSUB = 33, TACTIC_GOSUB_ONCE = 34, TACTIC_WAY = 35,
    TACTIC_WAY_CLEAR = 36, TACTIC_MESSAGE = 37, TACTIC_ACQUIRE = 38, TACTIC_CLOAK = 39, TACTIC_MENU = 40,
    TACTIC_ENGAGE = 41, TACTIC_RETURN = 42, TACTIC_IDLE = 43, TACTIC_WARP = 44, TACTIC_OPPOSE = 45
};
enum { TACTIC_VALUE = 0 };         /**< as a subject: the number in the instruction, no ship */

/** The comparison of a tactics test. */
enum TacticRelation { REL_GREATER = 1, REL_GREATER_EQUAL = 2, REL_EQUAL = 3, REL_LESS = 4, REL_LESS_EQUAL = 5, REL_NOT_EQUAL = 6 };

/** The assignment of a tactics action. */
enum TacticAssign { SET_TO = 10, SET_ADD = 11, SET_SUBTRACT = 12, SET_MULTIPLY = 13, SET_DIVIDE = 14, SET_SHIFT_RIGHT = 15, SET_SHIFT_LEFT = 16 };

/** A coordinate, or for a distance test which of the three to use. */
enum TacticAxis { AXIS_X = 1, AXIS_Y = 2, AXIS_Z = 3, AXIS_SMALLEST = 4, AXIS_LARGEST = 5, AXIS_DISTANCE = 6 };

/** What a tactics SYSTEM test or action looks at. */
enum TacticSystemField { SYSTEM_DAMAGE = 0, SYSTEM_POWER = 1 };

/** Which side of a ship a point lies on (texture_ship_side_of_point): one bit per dividing plane. */
enum { SIDE_PLANE_1 = 1, SIDE_PLANE_2 = 2, SIDE_PLANE_3 = 4 };


/** A line of the tactical menu. */
enum TacticMenuItem { MENU_ITEM_BUTTON = 1, MENU_ITEM_HEADING = 2 };

/** Kinds of thing on the star map (discully's ASTRO.md, "Object types"). */
enum AstroObjectKind {
    ASTRO_KIND_SYSTEM = 0x20, ASTRO_KIND_PLANET = 0x21, ASTRO_KIND_MOON = 0x22,
    ASTRO_KIND_ANTIMATTER_CLOUD = 0x40, ASTRO_KIND_ION_STORM = 0x41, ASTRO_KIND_QUASAROID = 0x42,
    ASTRO_KIND_ROGUE_PLANET = 0x43, ASTRO_KIND_BLACK_HOLE = 0x44, ASTRO_KIND_SUBSPACE_VORTEX = 0x45,
    ASTRO_KIND_UNITY_DEVICE = 0x48, ASTRO_KIND_HIDDEN_BODY = 0x49,
    ASTRO_KIND_DEEP_SPACE_STATION = 0x80, ASTRO_KIND_COMM_RELAY = 0x81, ASTRO_KIND_BUOY = 0x82,
    ASTRO_KIND_STARBASE = 0x83, ASTRO_KIND_OUTPOST = 0x84, ASTRO_KIND_ENTERPRISE = 0x90
};

/** Which part of space a sector belongs to. */
enum Allegiance { ALLEGIANCE_FEDERATION = 0, ALLEGIANCE_ROMULAN = 1, ALLEGIANCE_NEUTRAL_ZONE = 2, ALLEGIANCE_ZTARNIS_NEBULA = 3, ALLEGIANCE_NONE = 4 };

/** How well a station works. */
enum StationStatus { STATION_OPERATIONAL = 0, STATION_AWAITS_RESUPPLY = 1, STATION_PARTLY_OPERATIONAL = 2, STATION_NOT_OPERATIONAL = 3, STATION_CONTACT_LOST = 4 };

enum AstroSpeedMode { SPEED_WARP = 0, SPEED_IMPULSE = 1 };

/** Planet and moon classes. */
enum PlanetClass {
    CLASS_A, CLASS_B, CLASS_C, CLASS_D, CLASS_E, CLASS_F, CLASS_G, CLASS_H, CLASS_I, CLASS_J, CLASS_K, CLASS_L, CLASS_M,
    CLASS_N, CLASS_S, CLASS_T
};

/** A star's class is one of these plus 0..9. */
enum StarClass { STAR_O = 0, STAR_B = 10, STAR_A = 20, STAR_F = 30, STAR_G = 40, STAR_K = 50, STAR_M = 60 };

/** BIOS key codes (scan code in the high byte, no character). */
enum KeyCode {
    KEY_NONE = 0, KEY_ESC = 0x100, KEY_1 = 0x200, KEY_2 = 0x300, KEY_3 = 0x400, KEY_4 = 0x500, KEY_5 = 0x600, KEY_6 = 0x700, KEY_7 = 0x800,
    KEY_8 = 0x900, KEY_9 = 0xa00, KEY_0 = 0xb00, KEY_TAB = 0xf00, KEY_W = 0x1100, KEY_T = 0x1400, KEY_ENTER = 0x1c00,
    KEY_S = 0x1f00, KEY_D = 0x2000, KEY_F = 0x2100, KEY_C = 0x2e00, KEY_F1 = 0x3b00, KEY_UP = 0x4800, KEY_DOWN = 0x5000
};
enum { CHAR_BACKSPACE = 8, CHAR_ENTER = 0xd, CHAR_ESC = 0x1b };

/** The crew's hand-held items (names of the objects in w0070obj.bst) [data]. */
enum { OBJECT_MEDICAL_TRICORDER = 0x7000, OBJECT_TRICORDER = 0x7001, OBJECT_COMMUNICATOR = 0x7002, OBJECT_PHASER = 0x7003, OBJECT_MEDICAL_KIT = 0x7004 };
/** Objects of the ship's world 0x5f that the engine knows (names in w5f*obj.bst) [data]. */
enum {
    OBJECT_ENTERPRISE = 0x5f0100,  /**< its universe position is the ship's */
    OBJECT_STARFLEET = 0x5f0106,   /**< "Admiral Reddreck" */
    OBJECT_TBAK = 0x5f0401, OBJECT_DID_ROMULAN_INVASION = 0x5f0605, OBJECT_DID_CHODAK_INVASION = 0x5f0606
};

/** Pages of the tactical screen (g_space_page), by their tabs. */
enum SpacePage {
    SPACE_PAGE_SHIELDS = 0, SPACE_PAGE_TORPEDOES = 1, SPACE_PAGE_TARGET_SENSORS = 2, SPACE_PAGE_OVERVIEW = 3,
    SPACE_PAGE_TACTICS = 4, SPACE_PAGE_SHIP_SENSORS = 5
};
/** Alert levels (g_alert_level): each has a table of unit powers, level<n>.dat. */
enum AlertLevel { ALERT_LEVEL_0 = 0, ALERT_LEVEL_1 = 1, ALERT_LEVEL_2 = 2, ALERT_LEVEL_3 = 3, ALERT_SHIELDS_UP = 4, ALERT_LEVELS = 5 };
/** exit_engage_command. */
enum EngageCommand { ENGAGE_OFF = 0, ENGAGE_ON = 1, ENGAGE_LOCK = 2, ENGAGE_UNLOCK = 3 };
/** The keys that fly the ship, as key_to_binding_slot numbers them. */
enum FlightKey {
    FLIGHT_PITCH_DOWN = 0, FLIGHT_PITCH_UP = 1, FLIGHT_ROLL_LEFT = 2, FLIGHT_ROLL_RIGHT = 3, FLIGHT_YAW_LEFT = 4, FLIGHT_YAW_RIGHT = 5,
    FLIGHT_FASTER = 6, FLIGHT_SLOWER = 7, FLIGHT_STOP = 8, FLIGHT_PHASERS = 9, FLIGHT_TORPEDO = 10,
    FLIGHT_FULL_VIEW = 11, FLIGHT_NEXT_CAMERA = 12, FLIGHT_NEXT_TARGET = 13, FLIGHT_GRID_ZOOM_IN = 14, FLIGHT_GRID_ZOOM_OUT = 15
};
/** What the administration menu's panel shows (g_admin_mode). */
enum AdminMode {
    ADMIN_CHOOSE_LOAD = 1,         /**< the saved games, none picked */
    ADMIN_LOAD = 2,                /**< one is picked: load it */
    ADMIN_SAVE = 3,                /**< name the slot, Enter saves */
    ADMIN_SETTINGS = 4, ADMIN_NEW_GAME = 5, ADMIN_QUIT = 6
};
/** How a GENERAL result acts: its number / 1000. */
enum GeneralAction {
    GENERAL_END_GAME = 1, GENERAL_MARK_BODY = 2, GENERAL_WAIT = 3, GENERAL_RESTART_TIMERS = 4, GENERAL_REPAIR_SHIP = 7,
    GENERAL_RECORD_READING = 8, GENERAL_HIDE_ENTRY = 9, GENERAL_SHOW_ENTRY = 10
};
/** VideoMode of STTNG.INI (g_video_mode): the mode movies play in. */
enum VideoMode {
    VIDEO_320_8 = 0, VIDEO_640_8 = 1, VIDEO_320_15 = 2, VIDEO_640_15 = 3, VIDEO_320_16 = 4, VIDEO_640_16 = 5,
    VIDEO_320_8_B = 6, VIDEO_320_8_C = 7   /**< treated like VIDEO_320_8 */
};
/** ConfigOption::type. */
enum ConfigType { CONFIG_FLAG = 0, CONFIG_NUMBER = 1, CONFIG_CHOICE = 2, CONFIG_PATH = 3 };
/** Which list of the transporter room the dragged thing came from (g_transporter_click_pending). */
enum TransporterPick { PICK_CREW = 0, PICK_SOURCE_ITEM = 1, PICK_PAD = 2, PICK_DESTINATION_ITEM = 3 };
/** Buttons that close the computer. */
enum ComputerResult { COMPUTER_EXIT = 1, COMPUTER_TO_ASTRO = 2, COMPUTER_TO_TACTICAL = 3, COMPUTER_TO_VIEWSCREEN = 4 };
/** Buttons of the astrogation screen's display panel. */
enum AstroDisplayButton {
    ASTRO_SHOW_SYSTEMS = 0, ASTRO_SHOW_GRID = 1, ASTRO_SHOW_SIDE_0 = 2, ASTRO_SHOW_SIDE_1 = 3, ASTRO_SHOW_SIDE_2 = 4, ASTRO_SHOW_SIDE_3 = 5,
    ASTRO_SHOW_SIDE_4 = 6, ASTRO_SHOW_INHABITED = 7, ASTRO_SHOW_STARBASES = 8
};
/** Bits of show_features. */
enum AstroFeature { FEATURE_GRID = 1, FEATURE_SYSTEMS = 2, FEATURE_INHABITED = 4, FEATURE_STARBASES = 8 };
/** The panel of the astrogation screen that is showing (which_panel). */
enum AstroPanel { ASTRO_PANEL_INFO = 0, ASTRO_PANEL_COURSE = 1, ASTRO_PANEL_DISPLAY = 2 };
/** Buttons that turn the space view. */
enum AstroRotateButton { ASTRO_TURN_UP = 0, ASTRO_TURN_DOWN = 1, ASTRO_TURN_RIGHT = 2, ASTRO_TURN_LEFT = 3, ASTRO_TURN_STOP = 4 };
/** astro_pick_remark. */
enum RemarkEvent { REMARK_NONE = 0, REMARK_ENGAGE = 1, REMARK_ARRIVE = 2, REMARK_OTHER = 3 };
/** The picture of a star: 0x20 + its class / 10. */
enum StarImage {
    STAR_PICTURE_O = 0x20, STAR_PICTURE_B = 0x21, STAR_PICTURE_A = 0x22, STAR_PICTURE_F = 0x23, STAR_PICTURE_G = 0x24,
    STAR_PICTURE_K = 0x25, STAR_PICTURE_M = 0x26
};
/** Cursors of awaycurs_select_cursor beyond the verbs: the four exits, and the plain arrow. */
enum CursorKind { CURSOR_ARROW = -1, CURSOR_EXIT_0 = 8, CURSOR_EXIT_1 = 9, CURSOR_EXIT_2 = 10, CURSOR_EXIT_3 = 11 };
/** awaycurs_idle_cursor_timer. */
enum IdleCursorAction { IDLE_CURSOR_SHOW = 0, IDLE_CURSOR_START = 1, IDLE_CURSOR_CHECK = 2 };
/** Special values of awaycurs_set_hint_timer. */
enum { HINT_CLEAR = -2, HINT_KEEP = -1 };
/** sounds_enable_ambient. */
enum { AMBIENT_OFF = 0, AMBIENT_ON = 1 };
/** Ending codes that are not a cause of death. */
enum { ENDING_CREDITS = 3, ENDING_SHIP_LOST = 4, ENDING_CREDITS_B = 0x20 };
/** Which side of a ship a point is on (texture_ship_side_of_point), by the names the scanner shows (table at DOS 0x167f3c) [data]. */
enum ShipSide {
    SIDE_DORSAL_FORE = 0, SIDE_VENTRAL_FORE = 1, SIDE_NACELLE_PORT = 2, SIDE_LATERAL = 3,
    SIDE_NACELLE_STARBOARD = 4, SIDE_ENGINEERING = 5, SIDE_DORSAL_AFT = 6, SIDE_VENTRAL_AFT = 7
};
/** ShipSteering::decay_mode. */
enum { THROTTLE_DECAY_SLOW = 1, THROTTLE_DECAY_FAST = 2 };
/** Letters with accents of code page 437 that computer titles use. */
enum Cp437 {
    CP437_U_DIAERESIS = 0x81, CP437_E_ACUTE = 0x82, CP437_A_CIRCUMFLEX = 0x83, CP437_A_DIAERESIS = 0x84, CP437_A_GRAVE = 0x85,
    CP437_C_CEDILLA = 0x87, CP437_E_CIRCUMFLEX = 0x88, CP437_E_GRAVE = 0x8a, CP437_I_DIAERESIS = 0x8b, CP437_I_CIRCUMFLEX = 0x8c,
    CP437_O_CIRCUMFLEX = 0x93, CP437_O_DIAERESIS = 0x94, CP437_U_CIRCUMFLEX = 0x96, CP437_U_GRAVE = 0x97
};
/** Directories of a file that is not in a ZIP: -(ZipEntry offset).  0x20: on the CD; 0x40: under the base directory. */
enum LooseFileDir {
    CD_ROOT = 0x20, CD_MISC = 0x21, CD_VOICE = 0x22, CD_SCR = 0x25, CD_BST = 0x26, CD_VOICE_0 = 0x28, CD_VOICE_1 = 0x29, CD_VOICE_2 = 0x2a,
    CD_VOICE_3 = 0x2b, CD_VOICE_4 = 0x2c, CD_VOICE_5 = 0x2d, CD_VOICE_6 = 0x2e, CD_VOICE_7 = 0x2f, CD_VOICE_8 = 0x30, CD_VOICE_F = 0x31,
    CD_VOICE_9 = 0x32,
    BASE_ROOT = 0x40, BASE_MISC = 0x41, BASE_VOICE = 0x42, BASE_SCR = 0x45, BASE_BST = 0x46, BASE_VOICE_0 = 0x50, BASE_VOICE_1 = 0x51,
    BASE_VOICE_2 = 0x52, BASE_VOICE_3 = 0x53, BASE_VOICE_4 = 0x54, BASE_VOICE_5 = 0x55, BASE_VOICE_6 = 0x56, BASE_VOICE_7 = 0x57,
    BASE_VOICE_8 = 0x58, BASE_VOICE_F = 0x59, BASE_VOICE_9 = 0x5a
};
/** Which list a saved object belongs to (SavedListNode records of the world state block). */
enum SavedList {
    SAVED_CREW_ABOARD = 0, SAVED_INVENTORY = 3, SAVED_SHIP_INVENTORY = 4, SAVED_ACTION_SQUARES = 5, SAVED_STUNNED = 6, SAVED_ON_SCREEN = 7,
    SAVED_SHIP_VOICED = 8, SAVED_NEVER_FILLED = 9, SAVED_SPRITES = 10, SAVED_SCALED = 11, SAVED_TIMED = 13, SAVED_UNUSED_AC = 14,
    SAVED_BEAM_QUEUE = 15, SAVED_UNUSED_B4 = 16, SAVED_LISTS_END = 17
};

/** The verb the next click performs (g_away_verb; keys L, W, T, U). */
enum AwayVerb { VERB_LOOK = 0, VERB_WALK = 1, VERB_TALK = 2, VERB_USE = 3 };   /* Watcom stores it in one byte */

/** tricord_run: open the list, not one entry. */
#define TRICORD_NO_ENTRY 0x8000

/** The combat screen of a starbase (g_viewscr_trigger_arg). */
#define COMBAT_SCREEN_STARBASE 0x50
#define COMBAT_SCREEN_DEFAULT 8         /**< when no script names one */

/** World numbers (WorldObj::world, the w in w_<n> files) [data]. */
enum World {
    WORLD_NONE = 0,                /**< the bridge, before a mission */
    WORLD_ALLANOR = 2, WORLD_MORASSIA = 3, WORLD_MERTENS = 4, WORLD_FRIGIS = 5, WORLD_UNITY_DEVICE = 6, WORLD_HORST_III = 7,
    WORLD_FRIGIS_2 = 8,
    LAST_AWAY_WORLD = 9, WORLD_COMBAT = 0x10, WORLD_ENTERPRISE = 0x5f
};

/** What sprite_update_all does with the sprites that walk (g_window_sprite_mode); 5 and 6 walk like 1. */
enum SpriteUpdate {
    SPRITES_REST = 0,              /**< walkers stand still, crew in the resting animation */
    SPRITES_WALK = 1,
    SPRITES_FACE_PATH = 2,         /**< walkers turn to their next point without moving */
    SPRITES_FACE_PATH_IDLE = 3,    /**< the same, but only those that are not in a walking animation [inf] */
    SPRITES_HOLD = 4               /**< walkers stay as they are */
};

/** What newwins_run_window_events does: ONCE runs one turn, LOOP runs until a callback returns a result.  The rest of the name is the mode
 *  the sprites are updated in (sprite_update_all): 1 unless named; RESTING is mode 0, in which walking people stand still. */
enum WindowRun {
    RUN_ONCE = 0, RUN_LOOP_RESTING = 1, RUN_LOOP = 2,
    RUN_PLACE_WINDOWS = 3,         /**< only moves the windows to their parents and updates the sprites */
    RUN_ONCE_SPRITES_3 = 4, RUN_ONCE_NO_UPDATE = 5, RUN_LOOP_RESTING_B = 6, RUN_ONCE_SPRITES_4 = 7, RUN_ONCE_RESTING = 8, RUN_ONCE_SPRITES_6 = 9
};
/** File kinds of sprite_file_name: .SPR, .SPC, .SPT. */
enum { SPRITE_FILE_SPR = 0, SPRITE_FILE_SPC = 1, SPRITE_FILE_SPT = 2 };

/** What the space camera does with its ship: the index into g_camera_update_funcs (DOS 0x167e98) [data]. */
enum CameraMode {
    CAMERA_FRONT = 0,   /**< ahead of the ship, looking back */
    CAMERA_PORT = 1,
    CAMERA_STARBOARD = 2,
    CAMERA_TOP = 3,
    CAMERA_BOTTOM = 4,
    CAMERA_BEHIND_TURRET = 5,
    CAMERA_TORPEDO = 6,
    CAMERA_ALL_SHIPS = 7,
    CAMERA_FLY_IN = 8,
    CAMERA_ROLL_ORBIT = 9,
    CAMERA_YAW_ORBIT = 10,
    CAMERA_HOLD = 11,
    CAMERA_OVER_SHOULDER = 12,
    CAMERA_STATIC_FIRST = 13,
    CAMERA_USER_ORBIT = 14,
    CAMERA_STATIC_SECOND = 15,
    CAMERA_AIM_AT_TARGET = 16,   /**< camera_aim_at_target: stays and turns to the ship */
    CAMERA_TURRET = 17,   /**< starts behind the turret, then CAMERA_AIM_AT_TARGET */
    CAMERA_REAR_CHASE = 18
};
/** What happened to a ship that the camera may want to show: the index into g_camera_mode_params (DOS 0x167da4), which gives the CameraMode. */
enum CameraEvent { CAMERA_ON_SHIP_FIRES = 0, CAMERA_ON_SHIP_DESTROYED = 2, CAMERA_ON_SHIP_HIT = 3, CAMERA_ON_SHIP_STEERS = 4, CAMERA_ON_SHIP_CLOAKS = 5 };
/** How much a ship matters to the camera: CombatShip::view_flags. */
enum CameraShip { CAMERA_SHIP_OTHER = 1, CAMERA_SHIP_TARGET = 2, CAMERA_SHIP_PLAYER = 4 };
/** How much such a shot matters; CombatShip::view_flags gives the low bits. */
enum CameraRank {
    CAMERA_RANK_STEERS = 0x2000, CAMERA_RANK_FIRES = 0x4000, CAMERA_RANK_HIT = 0x8000, CAMERA_RANK_CLOAKS = 0x10000, CAMERA_RANK_DESTROYED = 0x40000,
    CAMERA_RANK_CHOSEN = 0xffffff  /**< asked for by the player or the script: nothing beats it */
};
/** Flags of cpputils_show_picture. */
enum PictureFlags {
    PICTURE_PALETTE = 1,           /**< the file starts with a palette */
    PICTURE_128_COLOURS = 2,       /**< of 128 colours instead of 256 */
    PICTURE_RESET_PALETTE = 0x20, PICTURE_KEEP_SCREEN = 0x40,
    PICTURE_SKIP_PALETTE = 0x80    /**< do not use the file's palette */
};
/** sounds_fade: which way, and what. */
enum { FADE_IN = 1, FADE_OUT = 2 };
enum { FADE_SOUND = 1, FADE_SCREEN = 2 };
/** AudioCueDef::speaker_id: one speaker says one thing at a time.  0..6 are the crew by object id. */
enum { SPEAKER_COMPUTER = 7, SPEAKER_SOUND = 8 };
/** Operations of Object::queue_op. */
enum QueueOp {
    QUEUE_RUN_DELAYED = 0,         /**< run the delayed actions whose actor is the object */
    QUEUE_RUN = 1,                 /**< run and empty the object queue */
    QUEUE_FLUSH = 2,               /**< drop the delayed actions whose actor is the object (and stand its sprite) */
    QUEUE_CLEAR = 3                /**< drop every queued action */
};
/** How awaycurs_find_region_at picks the region of a point; a region is walkable when its flag byte is 1. */
enum RegionPick {
    REGION_WALKABLE_ONLY = 0, REGION_AT_POINT = 1,
    REGION_NEAREST = 2             /**< if there is none at the point, search up to 10 pixels around it */
};
/** The sound system's full volume. */
#define FULL_VOLUME 0x7fff

/** Bits of g_space_flags: which of the two combat screens are loaded, and which was opened from which. */
enum SpaceFlag {
    ENGINEERING_LOADED = 1, TACTICAL_FROM_ENGINEERING = 2, TACTICAL_LOADED = 4, ENGINEERING_FROM_TACTICAL = 8
};
/** How loud the background tracks play: half of the sound system's full volume 0x7fff. */
#define AMBIENT_VOLUME 0x3fff

/** The whole screen as a rectangle: left, top, right, bottom. */
#define WHOLE_SCREEN 0, 0, 0x27f, 0x1df

/** The game clock units (0x123 a second) of 1/n of a second; SECONDS(n) counts whole ones. */
#define SECOND_PART(n) (0x123 / (n))
#define HALF_SECONDS(n) ((n) * 0x123 / 2)

#endif
