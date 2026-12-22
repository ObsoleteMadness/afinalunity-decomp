/** @file tactics.h
 *  @brief The space-combat tactics interpreter: shared state and tables of its trigger and action handlers
 *         (trek/space/tactics.cpp, trek/space/space.cpp). */
#ifndef TACTICS_H
#define TACTICS_H

extern int g_tactic_trace;        /**< DOS 0x210d90: print the tactics interpreter trace on the mono monitor */
extern char *g_tactic_ship;       /**< DOS 0x210d9c: the ship running the tactic (position at +0x12c) */
extern char *g_tactic_target;     /**< DOS 0x210da0: its target */
extern char g_tactic_locked;      /**< DOS 0x210d94: an ENGAGE LOCK is in force */
extern char g_tactic_unlocked;    /**< DOS 0x210d95: an ENGAGE UNLOCK followed a lock */
extern char *g_tactic_owner;      /**< DOS 0x210da4: the ship whose script runs; its name starts the record (traced with %s) */

/** Tactic script keywords, indexed by token code: 1 BUTTON, 2 PUSH, 3 POP, 4 GOTO, 5 ONCE, ... 10 FLUSH, 11 HEADING,
 *  12 CLIMB, 13 BANK, 14 SPEED, 15 POS, ... 21 ALL, ... 24 FOE, 25 FRIEND, 26 TARGET, ... 33 GOSUB, 35 WAY, ... 45 OPPOSE.
 *  Subjects 24/26 name the target and 25 the ship itself; the relation names follow directly. */
extern const char tactic_keyword_names[46][24];   /**< DOS 0x165b54 */
extern void *g_tactic_buttons;                    /**< DOS 0x210dac: list of pending BUTTON entries */

/** Relation names shown in the trace, indexed by a condition's relation (1-6). */
extern const char tactic_relation_names[7][24];   /**< DOS 0x165fa4: "*error*", ">", ">=", "=", "<", "<=", "!=" */
/** Axis names shown in the waypoint trigger trace, indexed by its axis (1-7). */
extern const char tactic_axis_names[8][24];       /**< DOS 0x1661e4: "*error*", "X", "Y", "Z", "ANY", "ALL", "DISTANCE", "DAMAGE" */
/** Operator names shown in the action trace, indexed by an action's operation (10 "=", 11 "+=", 12 "-=", 13 "*=", 14 "/="). */
extern const char tactic_op_names[16][24];        /**< DOS 0x16604c: "*error*", "+", "-", "/", "*", "(", ")", ">>", "<<", "^", "=", ... */

/** A ship's engineering record, as far as the tactics use it (0xf8 bytes; the trace passes one by value). */
struct TacticEngineering {
  char reserved_00[0x20];
  char *units;             /**< +0x20: unit array, 0x9c bytes per unit */
  int unit_count;          /**< +0x24 */
  char reserved_28[0xf8 - 0x28];
};
bool tactics_point_near_ship(float *point);       /**< DOS 0x7ef26 */
void tactics_run_when_list(int script);          /**< DOS 0x7d9b2 */
void tactics_run_when(int script);               /**< DOS 0x7dd74 */
void tactics_step(int script);                   /**< DOS 0x7d59e */
void tactics_do_switch(int script);          /**< DOS 0x7f70c */
class SCRIPT;
SCRIPT *tactics_load(char *name);                /**< DOS 0x7d0c1 */
/** A WHEN (trigger) handler: true when the condition after the entry header holds. */
typedef bool (*TacticWhenHandler)(void *condition);
/** A DO (action) handler: runs with the operands after the action header. */
typedef void (*TacticDoHandler)(void *operands);
extern TacticWhenHandler tactic_when_handlers[51];  /**< DOS 0x1662bc: by WHEN code, 0-50 */
extern TacticDoHandler tactic_do_handlers[];        /**< DOS 0x166374: by DO code */

/** The current event queue of a tactic script: queue index at +0x54, queue heads from +0x2c. */
#define TACTIC_QUEUE(script) (*(void **)(*(int *)((script) + 0x54) * 4 + (script) + 0x2c))

/** The instruction after insn: its header is 0xc bytes, its operands insn[+8] bytes. */
#define TACTIC_NEXT(insn) ((insn) + *(int *)((insn) + 8) + 0xc)
/** The part of the combat state (g_combat_state) the tactics use. */
struct TacticCombat {
  unsigned int ship_count;
  int reserved_04;
  int reserved_08;
  char *player;            /**< +0xc: the player's ship */
  char *ships[1];          /**< +0x10: ship_count ships */
};

#endif
