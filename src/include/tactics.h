/** @file tactics.h
 *  @brief The space-combat tactics interpreter: shared state and tables of its trigger and action handlers
 *         (src/space/tactics.cpp, src/space/space.cpp). */
#ifndef TACTICS_H
#define TACTICS_H

/** The four kinds of a tactics instruction. */
#define TACTIC_WORDS_LIMIT 50           /**< a higher word number is an error in the script */
#define MUCH_STRONGER 40                /**< a ship turns to an enemy whose strength is this much above that of its target */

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

struct Vec3f;
struct ListNode;

extern int g_tactic_trace;        /**< DOS 0x210d90: print the tactics interpreter trace on the mono monitor */
extern CombatShip *g_tactic_ship;       /**< DOS 0x210d9c: the ship running the tactic (position at +0x12c) */
extern CombatShip *g_tactic_target;     /**< DOS 0x210da0: its target */
extern char g_tactic_locked;      /**< DOS 0x210d94: an ENGAGE LOCK is in force */
extern char g_tactic_unlocked;    /**< DOS 0x210d95: an ENGAGE UNLOCK followed a lock */
extern CombatShip *g_tactic_owner;      /**< DOS 0x210da4: the ship whose script runs; its name starts the record (traced with %s) */

/** Tactic script keywords, indexed by token code: 1 BUTTON, 2 PUSH, 3 POP, 4 GOTO, 5 ONCE, ... 10 FLUSH, 11 HEADING,
 *  12 CLIMB, 13 BANK, 14 SPEED, 15 POS, ... 21 ALL, ... 24 FOE, 25 FRIEND, 26 TARGET, ... 33 GOSUB, 35 WAY, ... 45 OPPOSE.
 *  Subjects 24/26 name the target and 25 the ship itself; the relation names follow directly. */
extern const char tactic_keyword_names[46][24];   /**< DOS 0x165b54 */
extern ListNode *g_tactic_buttons;                   /**< DOS 0x210dac: list of pending BUTTON entries */

/** Relation names shown in the trace, indexed by a condition's relation (1-6). */
extern const char tactic_relation_names[7][24];   /**< DOS 0x165fa4: "*error*", ">", ">=", "=", "<", "<=", "!=" */
/** Axis names shown in the waypoint trigger trace, indexed by its axis (1-7). */
extern const char tactic_axis_names[8][24];       /**< DOS 0x1661e4: "*error*", "X", "Y", "Z", "ANY", "ALL", "DISTANCE", "DAMAGE" */
/** Operator names shown in the action trace, indexed by an action's operation (10 "=", 11 "+=", 12 "-=", 13 "*=", 14 "/="). */
extern const char tactic_op_names[16][24];        /**< DOS 0x16604c: "*error*", "+", "-", "/", "*", "(", ")", ">>", "<<", "^", "=", ... */

/** The start of an instruction of a tactics script; its operands follow. */
struct TacticInstruction {   /* 0x0c bytes */
    int kind;                      /**< +0x00 WHEN or DO [inf] */
    int code;                      /**< +0x04 which condition or action */
    int size;                      /**< +0x08 bytes of operands */
};

bool tactics_point_near_ship(Vec3f *point);       /**< DOS 0x7ef26 */
class SCRIPT;
SCRIPT *tactics_load(char *name);                /**< DOS 0x7d0c1 */
/** A WHEN (trigger) handler: true when the condition after the entry header holds. */
typedef bool (*TacticWhenHandler)(void *condition);
/** A DO (action) handler: runs with the operands after the action header. */
typedef void (*TacticDoHandler)(void *operands);
extern TacticWhenHandler tactic_when_handlers[51];  /**< DOS 0x1662bc: by WHEN code, 0-50 */
extern TacticDoHandler g_tactic_actions[];          /**< DOS 0x166388: by DO code, from TACTIC_FIRST_ACTION on */
#define TACTIC_FIRST_ACTION 5
#define tactic_do_handlers (g_tactic_actions - TACTIC_FIRST_ACTION)

/** The current event queue of a tactic script: queue index at +0x54, queue heads from +0x2c. */
#define TACTIC_QUEUE(script) ((script)->queues[(script)->queue])

/** The instruction after insn: its header is 0xc bytes, its operands insn[+8] bytes. */
#define TACTIC_NEXT(insn) ((insn) + ((TacticInstruction *)(insn))->size + sizeof(TacticInstruction))

#include "types.h"

/* functions of tactics */
struct CombatShip;
struct TacticAcquireAction;
struct TacticEngageAction;
struct TacticFireAction;
struct TacticMenu;
struct TacticOrientationAction;
struct TacticPositionAction;
struct TacticSpeedAction;
struct TacticSystemAction;
struct TacticSystemCondition;
void tactics_attach(CombatShip *entity, char *name);
void tactics_detach(CombatShip *ship);
void tactics_do_acquire(TacticAcquireAction *action);
void tactics_do_bearing(void);
void tactics_do_clear_waypoint(void);
void tactics_do_cloak(int *args);
void tactics_do_debug_print(char *args);
void tactics_do_enable(int *args);
void tactics_do_engage(TacticEngageAction *action);
void tactics_do_fire(TacticFireAction *action);
void tactics_do_menu(TacticMenu *menu);
void tactics_do_message(char *args);
void tactics_do_oppose(void *args);
void tactics_do_orientation(TacticOrientationAction *action);
void tactics_do_position(TacticPositionAction *action);
void tactics_do_retreat(int *action);
void tactics_do_speed(TacticSpeedAction *action);
void tactics_do_story(void);
void tactics_do_system(TacticSystemAction *action);
void tactics_do_flush(SCRIPT *script);
void tactics_do_idle(SCRIPT *script);
void tactics_do_push(SCRIPT *script);
void tactics_do_return(SCRIPT *script);
void tactics_do_pop(SCRIPT *script);
void tactics_do_unknown(void);
void tactics_do_waypoint(TacticPositionAction *action);
bool tactics_when_fired_upon(void);
bool tactics_when_unknown(void);
bool tactics_when_story(void);
bool tactics_when_system(TacticSystemCondition *condition);
#endif
