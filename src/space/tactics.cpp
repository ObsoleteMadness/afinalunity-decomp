/** @file tactics.cpp */

#define NOPROTO_tactics_do_clear_waypoint
#define NOPROTO_tactics_do_unknown
#define NOPROTO_tactics_do_bearing
#define NOPROTO_tactics_do_story
#define NOPROTO_tactics_when_fired_upon
#define NOPROTO_tactics_when_unknown
#define NOPROTO_tactics_when_unknown
#define NOPROTO_tactics_when_story

#include "codes.h"
#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
#include "tactics.h"
#include "math3d.h"

/** Linked list of loaded tactics scripts (tactics_load pushes onto it). [dec] (DOS 0x210d98) */
extern undefined4 g_tactics_scripts;  /**< DOS 0x210d98 */

/** Non-zero when the tactics system is active (set by tactics_do_enable). [dec] (DOS 0x210d90) */

/** Name of the running tactic, printed in TACTIC> mono messages. [dec] (DOS 0x210da4) */

/** Ship the running tactic controls (+0x1c4 flag byte, +0x1c scanner). [inf] (DOS 0x210d9c) */
void tactics_do_clear_waypoint(void);
void tactics_do_unknown(void);
void tactics_do_bearing(void);
void tactics_do_story(void);

int crt_stricmp(...);
int vec_distance(...);
bool tactics_when_fired_upon(void);
bool tactics_when_unknown(void);
bool tactics_when_story(void);

/** @brief Frees a ship's tactics with its stacks and script.
 *  @note DOS VA 0x7cf24, 187 bytes. */
void tactics_free(SCRIPT *tactics)

{
  uint i;
  
  if (tactics->returns != 0) {
    lists_free(tactics->returns,0);
  }
  tactics->returns = 0;
  for (i = 0; i <= tactics->queue; i++) {
    lists_free(tactics->queues[i],0);
    tactics->queues[i] = 0;
  }
  if (tactics->cached == '\0') {
    mem_free(tactics->image,"..\\space\\tactics.cpp",0x1e6);
  }
  tactics->idle_page = 0;
  mem_free(tactics,"..\\space\\tactics.cpp",0x1ea);
  return;
}

/** Load the AI tactic named name (tactics_load) and attach it to a ship (+0x550): the tactic gets the ship's id (+0x1c)
 *  and the ship, and the ship's tactic flag (+0x554) is set.  A null ship or a tactic that fails to load prints an error.
 *  @note DOS VA 0x7cfdf [asm]; called by geoload. */
void tactics_attach(CombatShip *entity, char *name)
{
  CombatShip *ship;

  if (entity == 0) {
    mono_print("Cannot attach a tactic to a NULL entity.\n");
    return;
  }
  ship = entity;
  ship->tactics = tactics_load(name);
  if (ship->tactics == 0) {
    mono_print("Problem with ai tactic \"%s\"\n", name);
    return;
  }
  ship->tactics->ship_slot = ship->slot;
  ship->tactics->ship = ship;
  ship->autopilot = 1;
}

/** @brief Removes a ship's tactics.
 *  @note DOS VA 0x7d070, 81 bytes. */
void tactics_detach(CombatShip *ship)

{
  if (ship == 0) {
    mono_print("Cannot dettach a tactic from a NULL entity.\n");
  }
  else {
    if (ship->tactics != 0) {
      tactics_free(ship->tactics);
    }
    ship->tactics = 0;
  }
  return;
}

/** Ghidra artifact, not a real global: absolute low-memory addresses 4 and 8 used by tactics_detach (the decompile lost a base pointer, probably this+4 / this+8). DOS 0x4 / 0x8. */
/** Load a tactic script file: a 0x70-byte SCRIPT (size +0, base +4, end +8, current +0xc, kernel page +0x14, cached flag
 *  +0x18, queue heads +0x2c, queue +0x54, running +0x58, name +0x5c, returns +0x6c) over the file's "TACTICS" image,
 *  added to the global script list.  The first page named "kernel" sets +0x14.  The copy-from-cache branch can never
 *  run (the flag was just cleared).  Returns 0 when the file cannot be read or is not a tactic file.
 *  @note DOS VA 0x7d0c1 [asm]; tactics_attach calls it. */
SCRIPT *tactics_load(char *name)
{
  unsigned int i;
  char *script;
  char *cached;
  int *insn;

  cached = 0;
  script = (char *)mem_alloc(0x70, "SCRIPT", "..\\space\\tactics.cpp", 0x233);
  if (script == 0) {
    mono_print("%s\n", "Couldn't create buffer for tactic script!");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\space\\tactics.cpp", 0x234);
    sttng_fatal_error(0, "Couldn't create buffer for tactic script!", config_error_exit_code());
  }
  *(int *)(script + 0x14) = 0;
  *(script + 0x18) = 0;
  *(int *)(script + 0x54) = 0;
  if (*(script + 0x18)) {
    *(int *)(script + 4) = *(int *)(cached + 4);
    *(int *)(script + 8) = *(int *)(cached + 8);
    *(int *)script = *(int *)cached;
    *(char **)(script + 0xc) = *(char **)(cached + 4) + 0x6b;
    for (i = 0; i < 10; i++)
      *(int *)(i * 4 + script + 0x2c) = 0;
    *(script + 0x18) = 1;
    *(script + 0x5c) = 0;
  } else {
    *(int *)(script + 4) = resmgr_load(name, script);
    if (*(int *)(script + 4) == 0) {
      mem_free(script, "..\\space\\tactics.cpp", 0x25e);
      mono_print("Couldn't load tactic file \"%s\".\n", name);
      return 0;
    }
    strcpy(script + 0x5c, name);
    *(int *)(script + 0xc) = *(int *)(script + 4);
    *(int *)(script + 8) = *(int *)(script + 4) + *(int *)script;
    if ((*(char **)(script + 0xc))[0] == 0x54 && (*(char **)(script + 0xc))[1] == 0x41 &&
        (*(char **)(script + 0xc))[2] == 0x43 && (*(char **)(script + 0xc))[3] == 0x54 &&
        (*(char **)(script + 0xc))[4] == 0x49 && (*(char **)(script + 0xc))[5] == 0x43 &&
        (*(char **)(script + 0xc))[6] == 0x53) {
      *(int *)(script + 0xc) += 0x6b;
    } else {
      mono_print("TACTIC> *ERROR* Invalid tactic file!\n");
      for (i = 0; i < 0x80; i++) {
        mono_print("%X ", *(*(unsigned char **)(script + 0xc))++);
        if (!(i & 0x1f))
          mono_print("\n");
      }
      return 0;
    }
    *(char *)(script + 0x18) = 0;
    for (i = 0; i < 10; i++)
      *(int *)(i * 4 + script + 0x2c) = 0;
  }
  g_tactics_scripts = (undefined4)lists_push_front(g_tactics_scripts, script);
  *(int *)(script + 0x58) = 1;
  *(int *)(script + 0x1c) = 0;
  *(int *)(script + 0x6c) = 0;
  *(int *)(script + 0x10) = 0;
  do {
    insn = *(int **)(script + 0xc);
    if (*insn == 3) {
      int *page = insn + 3;
      mono_print("page: %s\n", (char *)page + 8);
      if (crt_stricmp((char *)page + 8, "kernel") == 0)
        *(int *)(script + 0x14) = *(int *)(script + 4) + *page;
    }
    *(char **)(script + 0xc) = (char *)insn + insn[2] + 0xc;
  } while (*(unsigned int *)(script + 0xc) < *(unsigned int *)(script + 8));
  *(char **)(script + 0xc) = *(char **)(script + 4) + 0x6b;
  return (SCRIPT *)script;
}

/** Run a ship's tactic script for one frame: set the interpreter state (trace flag +0x1c, ship +0x24, its target), lock
 *  type-2 ships until an UNLOCK, then evaluate the event queue when the script is waiting on it (+0x58 clear, queue not
 *  empty), else step the buffer while locked.
 *  @note DOS VA 0x7d458 [asm]. */
void tactics_run(SCRIPT *script)
{
  g_tactic_trace = script->trace;
  g_tactic_ship = script->ship;
  g_tactic_target = g_tactic_ship->target;
  if (g_tactic_ship->ship_class == SHIP_ENTERPRISE)
    if (g_tactic_unlocked == (char)0)
      g_tactic_locked = 1;
  g_tactic_owner = g_tactic_ship;
  if (script->running == 0 && TACTIC_QUEUE(script) != 0) {
    if (g_tactic_trace)
      mono_print("TACTIC> Source is queue.\n");
    script->running = 0;
    tactics_run_when_list(script);
  } else {
    if (g_tactic_trace)
      mono_print("TACTIC> Source is buffer.\n");
    script->running = 1;
    do {
      tactics_step(script);
    } while (g_tactic_locked);
  }
  script->trace = g_tactic_trace;
  if (g_tactic_trace)
    mono_print("TACTIC> ------------\n");
}

/** @brief Restarts the tactics at the delegation page (kernel page). */
void tactics_delegate(SCRIPT *tactics)

{
  if (tactics->kernel != 0) {
    tactics->current = tactics->kernel;
    tactics->running = 1;
  }
  else {
    mono_print("No kernel page for delegation\n");
  }
  return;
}

/** Run one instruction of a tactic script (current instruction at +0xc, end at +8): a WHEN statement, an action, a
 *  branch, or the end of a page.  Past the end, return to the last pushed address (+0x6c), or report an empty queue
 *  and park the script at its base (+4) + 0x6b.
 *  @note DOS VA 0x7d59e [asm]. */
void tactics_step(SCRIPT *script)
{
  char *insn;
  char *operands;
  char *address;

  insn = script->current;
  if (script->current >= script->end) {
    if (script->returns != 0) {
      address = (char *)script->returns->data;
      script->returns = (ListNode *)lists_remove(script->returns, address);
      script->current = address;
      if (g_tactic_trace)
        mono_print("TACTIC> Returning to address (%p) (%s)\n", script->current, g_tactic_owner);
      return;
    }
    script->running = 0;
    if (TACTIC_QUEUE(script) == 0) {
      mono_print("TACTIC> Queue empty. (%s)\n", g_tactic_owner);
      script->current = script->image + 0x6b;
    }
    return;
  }
  switch (*(int *)insn) {
  case TACTIC_TEST:
    tactics_run_when(script);
    break;
  case TACTIC_BRANCH:
    switch (*(int *)(insn + 4)) {
    case TACTIC_BUTTON:
      tactics_do_button(script);
      break;
    case TACTIC_GOTO:
    case TACTIC_GOTO_ONCE:
      tactics_do_goto(script);
      break;
    case TACTIC_GOSUB:
    case TACTIC_GOSUB_ONCE:
      tactics_do_gosub(script);
      break;
    case TACTIC_OPPOSE:
      operands = insn + 0xc;
      tactics_do_oppose((int)operands);
      script->current = TACTIC_NEXT(insn);
      break;
    case TACTIC_IDLE:
      tactics_do_idle(script);
      script->current = TACTIC_NEXT(insn);
      break;
    case TACTIC_SWITCH_ONE:
    case TACTIC_RAND:
    case TACTIC_SKILL:
      tactics_do_switch(script);
      break;
    default:
      mono_print("TACTIC> *ERROR* Unknown branch type! (%s)\n", g_tactic_owner);
      break;
    }
    break;
  case TACTIC_ACTION:
    switch (*(int *)(insn + 4)) {
    case TACTIC_WAY_CLEAR:
      tactics_do_clear_waypoint();
      script->current = insn + 0xc;
      break;
    case TACTIC_FLUSH:
      tactics_do_flush(script);
      script->current = insn + 0xc + *(int *)(insn + 8);
      break;
    case TACTIC_PUSH:
      tactics_do_push(script);
      script->current = insn + 0xc;
      break;
    case TACTIC_POP:
      tactics_do_pop(script);
      script->current = insn + 0xc;
      break;
    case TACTIC_RETURN:
      tactics_do_return(script);
      break;
    default:
      operands = insn + 0xc;
      tactic_do_handlers[*(int *)(insn + 4)](operands);
      script->current = TACTIC_NEXT(insn);
      break;
    }
    break;
  case TACTIC_PAGE:
    script->current = TACTIC_NEXT(insn);
    script->running = 0;
    if (script->returns != 0) {
      address = (char *)script->returns->data;
      script->returns = (ListNode *)lists_remove(script->returns, address);
      script->current = address;
      if (g_tactic_trace)
        mono_print("TACTIC> Returning to address (%p) (%s)\n", script->current, g_tactic_owner);
    } else if (TACTIC_QUEUE(script) == 0) {
      mono_print("TACTIC> *ERROR* No event queue found & it's the end of the page.(%s)\n", g_tactic_owner);
    }
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown token type (%d) (%s)\n", *(int *)insn, g_tactic_owner);
    script->current = TACTIC_NEXT(insn);
    break;
  }
}

/** Evaluate the script's current event queue: for each entry whose WHEN handler holds, run its action.  A branch
 *  action (kind 2) becomes the script's current instruction (+0xc) and runs the button, branch, subroutine, oppose,
 *  idle or bad-branch handler, then marks the script (+0x58); an ordinary action (kind 1) runs the queue, waypoint and
 *  idle handlers or one from tactic_do_handlers.  An empty queue just marks the script.  The DO check tests the WHEN
 *  code again (as the original).
 *  @note DOS VA 0x7d9b2 [asm]. */
void tactics_run_when_list(SCRIPT *script)
{
  int *node;
  unsigned int code;
  int kind;
  char *entry;
  char *action;
  char *condition;
  char *operands;

  node = 0;
  entry = 0;
  action = 0;
  condition = 0;
  operands = 0;
  if (TACTIC_QUEUE(script) == 0) {
    script->running = 1;
    return;
  }
  for (node = (int *)TACTIC_QUEUE(script); node != 0; node = (int *)node[2]) {
    entry = (char *)node[0];
    action = entry + *(int *)(entry + 8) + 0xc;
    condition = entry + 0xc;
    code = *(unsigned int *)(entry + 4);
    if (code > 50) {
      mono_print("TACTIC> *ERROR* Illegal Jump Address (WHEN) (%s)\n", g_tactic_owner);
      return;
    }
    if (tactic_when_handlers[code](condition)) {
      kind = *(int *)(action + 4);
      if (code > 50) {
        mono_print("TACTIC> *ERROR* Illegal Jump Address (DO) (%s)\n", g_tactic_owner);
        return;
      }
      switch (*(int *)action) {
      case TACTIC_BRANCH:
        script->current = action;
        switch (*(int *)(action + 4)) {
        case TACTIC_GOTO:
          tactics_do_goto(script);
          break;
        case TACTIC_GOTO_ONCE:
          TACTIC_QUEUE(script) = lists_remove(TACTIC_QUEUE(script), entry);
          tactics_do_goto(script);
          break;
        case TACTIC_GOSUB:
          tactics_do_gosub(script);
          break;
        case TACTIC_GOSUB_ONCE:
          TACTIC_QUEUE(script) = lists_remove(TACTIC_QUEUE(script), entry);
          tactics_do_gosub(script);
          break;
        case TACTIC_OPPOSE: {
          char *operand = action + 0xc;
          tactics_do_oppose((int)operand);
          break;
        }
        case TACTIC_IDLE:
          tactics_do_idle(script);
          break;
        case TACTIC_BUTTON:
          tactics_do_button(script);
          break;
        case TACTIC_SWITCH_ONE:
        case TACTIC_RAND:
        case TACTIC_SKILL:
          tactics_do_switch(script);
          break;
        default:
          mono_print("TACTIC> *ERROR* Unknown branch type! (%s)\n", g_tactic_owner);
          break;
        }
        script->running = 1;
        break;
      case TACTIC_ACTION:
        switch (*(int *)(action + 4)) {
        case TACTIC_WAY_CLEAR:
          tactics_do_clear_waypoint();
          break;
        case TACTIC_FLUSH:
          tactics_do_flush(script);
          break;
        case TACTIC_PUSH:
          tactics_do_push(script);
          break;
        case TACTIC_POP:
          tactics_do_pop(script);
          break;
        case TACTIC_RETURN:
          tactics_do_return(script);
          break;
        default:
          operands = action + 0xc;
          tactic_do_handlers[*(int *)(action + 4)](operands);
          break;
        }
        break;
      default:
        mono_print("TACTIC> *ERROR* Unknown code in list (%s)\n", g_tactic_owner);
        break;
      }
    }
  }
}

/** Run the script's current instruction as a WHEN statement: add it to the current event queue, then if its WHEN
 *  handler holds run its action as tactics_run_when_list does; otherwise, and after an ordinary action, step the
 *  current instruction past the action.
 *  @note DOS VA 0x7dd74 [asm]. */
void tactics_run_when(SCRIPT *script)
{
  unsigned int code;
  int kind;
  char *entry;
  char *action;
  char *condition;
  char *operands;

  entry = script->current;
  action = (char *)(*(int *)(entry + 8) + ((int)script->current + 0xc));
  TACTIC_QUEUE(script) = lists_push_front(TACTIC_QUEUE(script), entry);
  code = *(unsigned int *)(entry + 4);
  kind = *(int *)(action + 4);
  condition = entry + 0xc;
  if (tactic_when_handlers[code](condition)) {
    switch (*(int *)action) {
    case TACTIC_BRANCH:
      script->current = action;
      switch (*(int *)(action + 4)) {
      case TACTIC_BUTTON:
        tactics_do_button(script);
        break;
      case TACTIC_GOTO:
        tactics_do_goto(script);
        break;
      case TACTIC_GOTO_ONCE:
        TACTIC_QUEUE(script) = lists_remove(TACTIC_QUEUE(script), entry);
        tactics_do_goto(script);
        break;
      case TACTIC_GOSUB:
        tactics_do_gosub(script);
        break;
      case TACTIC_GOSUB_ONCE:
        TACTIC_QUEUE(script) = lists_remove(TACTIC_QUEUE(script), entry);
        tactics_do_gosub(script);
        break;
      case TACTIC_SWITCH_ONE:
      case TACTIC_SKILL:
        tactics_do_switch(script);
        break;
      case TACTIC_IDLE:
        tactics_do_idle(script);
        break;
      case TACTIC_OPPOSE: {
        char *operand = action + 0xc;
        tactics_do_oppose((int)operand);
        break;
      }
      default:
        mono_print("TACTIC> *ERROR* Unknown branch type! (%s)\n", g_tactic_owner);
        break;
      }
      break;
    case TACTIC_ACTION:
      switch (*(int *)(action + 4)) {
      case TACTIC_WAY_CLEAR:
        tactics_do_clear_waypoint();
        break;
      case TACTIC_FLUSH:
        tactics_do_flush(script);
        break;
      case TACTIC_PUSH:
        tactics_do_push(script);
        break;
      case TACTIC_POP:
        tactics_do_pop(script);
        break;
      case TACTIC_RETURN:
        tactics_do_return(script);
        break;
      default:
        operands = action + 0xc;
        tactic_do_handlers[*(int *)(action + 4)](operands);
        script->current = action + 0xc + *(int *)(action + 8);
        break;
      }
      break;
    default:
      mono_print("TACTIC> *ERROR* Unknown code was added to list (opcode: %d)\n", *(int *)action);
      script->current = action + 0xc + *(int *)(action + 8);
      break;
    }
  } else {
    script->current = action + 0xc + *(int *)(action + 8);
  }
}

/** Push the address of the instruction after the current one (script +0xc; its length at +8 after a 0xc-byte header)
 *  on the script's return list (+0x6c).
 *  @note DOS VA 0x7e0de [asm]. */
void tactics_push_return(SCRIPT *script)
{
  char *instruction;
  char *next;

  instruction = script->current;
  next = *(int *)(instruction + 8) + (script->current + 0xc);
  script->returns = (ListNode *)lists_push_front(script->returns, next);
  if (g_tactic_trace)
    mono_print("TACTIC> Return address (%p) added to list (%s)\n", next, g_tactic_owner);
}

/** @brief Empties the tactics stacks and returns to the first page.
 *  @note Mac TrekGame.ppc: 0x154dec.
 *  @note DOS VA 0x7e149, 197 bytes. */
void tactics_reset(SCRIPT *tactics)

{
  undefined4 *node;
  undefined4 first_page;
  int i;
  
  if ((tactics != 0) && (tactics->returns != 0)) {
    for (i = 0; i < 10; i++) {
      if (tactics->queues[i] != 0) {
        lists_free(tactics->queues[i],0);
        tactics->queues[i] = 0;
      }
    }
    tactics->queue = 0;
    for (node = (unsigned long *)tactics->returns; node[2] != 0;
        node = (undefined4 *)node[2]) {
    }
    first_page = *node;
    lists_free(tactics->returns,0);
    tactics->returns = 0;
    tactics->current = (char *)first_page;
  }
  return;
}

/** Tactics action: leaves the battle at warp (action 2: the special route of camera_try_warp_out).
 *  and while no countdown runs, call flight_combined_reactor_output, or camera_try_warp_out when the operand is 2.
 *  @note DOS VA 0x7e20e [asm]. */
void tactics_do_retreat(int *action)
{
  if (g_tactic_ship->destroyed != 0 || ((g_tactic_ship->flags & 0x80) ? 1 : 0))
    return;
  if (g_countdown_deadline == 0)
    if (g_tactic_ship->ship_class == SHIP_ENTERPRISE) {
      if (*action != 2)
        flight_combined_reactor_output(g_tactic_ship);
      else
        camera_try_warp_out(g_tactic_ship);
    }
}

/** Run a FLUSH action: ALL (21) empties the current event queue, BUTTON (1) the pending buttons, and any other keyword
 *  drops the queue's entries of that WHEN code.
 *  @note DOS VA 0x7e28e [asm]. */
void tactics_do_flush(SCRIPT *script)
{
  void *head;
  int *node;
  int *operand;
  int *entry;

  operand = (int *)(script->current + 0xc);
  switch (*operand) {
  case TACTIC_ALL:
    if (g_tactic_trace)
      mono_print("TACTIC> Queue flushed. (%s)\n", g_tactic_owner);
    if (TACTIC_QUEUE(script) != 0)
      lists_free(TACTIC_QUEUE(script), 0);
    TACTIC_QUEUE(script) = 0;
    break;
  case TACTIC_BUTTON:
    if (g_tactic_trace)
      mono_print("TACTIC> Buttons flushed.\n");
    if (g_tactic_buttons != 0)
      lists_free(g_tactic_buttons, 0);
    g_tactic_buttons = 0;
    break;
  default:
    mono_print("TACTIC> Queue type %s flushed.\n", tactic_keyword_names[*operand]);
    head = TACTIC_QUEUE(script);
    for (node = (int *)head; node != 0; node = (int *)node[2]) {
      entry = (int *)node[0];
      if (entry[1] == *operand) {
        node = (int *)node[2];
        head = lists_remove(head, node);
      }
    }
    TACTIC_QUEUE(script) = head;
    break;
  }
}

/** @brief Tactics action: clears the ship's waypoint.
 *  @note DOS VA 0x7e409, 58 bytes. */
void tactics_do_clear_waypoint(void)

{
  if ((*(undefined4 *)&g_tactic_trace) != 0) {
    mono_print("TACTIC> Way point cleared. (%s)\n",g_tactic_owner);
  }
  g_tactic_ship->has_waypoint = 0;
  return;
}

/** Run an IDLE instruction: append the idle page (operand +4, an offset from the script base) to the return list and
 *  remember it (+0x10).
 *  @note DOS VA 0x7e443 [asm]. */
void tactics_do_idle(SCRIPT *script)
{
  int *operand;
  int idle;

  operand = (int *)(script->current + 0xc);
  if (g_tactic_trace) {
    mono_print("TACTIC> Set idle page. (%s)\n", g_tactic_owner);
    mono_print("TACTIC> page        = %d\n", operand[0]);
    mono_print("TACTIC> offset      = %d\n", operand[1]);
  }
  if (operand[1] == 0)
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "NULL idle page.\n", "..\\space\\tactics.cpp", 0x5c7);
  idle = (int)script->image + operand[1];
  script->returns = (ListNode *)lists_append(script->returns, idle);
  script->idle_page = idle;
}

/** @brief Runs a branch chosen from the tactics menu; type 0x21 also pushes the return address.
 *  @note DOS VA 0x7e500, 209 bytes. */
void tactics_do_user_branch(SCRIPT *tactics,int *branch)

{
  if ((*(undefined4 *)&g_tactic_trace) != 0) {
    mono_print("TACTIC> User Branch!\n");
    mono_print("TACTIC> type    = %d\n",*branch);
    mono_print("TACTIC> len     = %d\n",branch[3]);
    mono_print("TACTIC> offset  = %d\n",branch[2]);
    mono_print("TACTIC> pagenum = %d\n",branch[1]);
    mono_print("TACTIC> message = %s\n",branch + 4);
  }
  mono_print("branch: %s\n",branch + 4);
  if (*branch == 0x21) {
    tactics_push_return(tactics);
  }
  tactics->current = (char *)((int)tactics->image + branch[2]);
  tactics->running = 1;
  return;
}

/** Run a PUSH instruction: move to the next event queue (at most 9) and empty it.
 *  @note DOS VA 0x7e5d1 [asm]. */
void tactics_do_push(SCRIPT *script)
{
  if (g_tactic_trace)
    mono_print("TACTIC> Queue pushed. (%s)\n", g_tactic_owner);
  script->queue++;
  if (script->queue >= 9) {
    mono_print("TACTIC> *ERROR* Event queue stack overflow attempted! (%s)\n", g_tactic_owner);
    script->queue = 9;
  }
  if (TACTIC_QUEUE(script) != 0)
    lists_free(TACTIC_QUEUE(script), 0);
  TACTIC_QUEUE(script) = 0;
}

/** Run a RETURN instruction: go back to the last pushed address, else to the idle page; with neither, restart the
 *  script only while the trace is on (as the original).
 *  @note DOS VA 0x7e66a [asm]. */
void tactics_do_return(SCRIPT *script)
{
  char *address;

  if (script->returns != 0) {
    address = (char *)script->returns->data;
    script->returns = (ListNode *)lists_remove(script->returns, address);
    script->current = address;
    mono_print("TACTIC> Returning to address (%p) (%s)\n", script->current, g_tactic_owner);
  } else if (script->idle_page != 0) {
    script->current = (char *)script->idle_page;
    mono_print("TACTIC> Returning to idle address (%p) (%s)\n", script->current, g_tactic_owner);
  } else if (g_tactic_trace) {
    script->current = script->image + 0x6b;
  }
}

/** @brief Tactics action: goes back to the previous event queue. */
void tactics_do_pop(SCRIPT *tactics)

{
  
  if ((*(undefined4 *)&g_tactic_trace) != 0) {
    mono_print("TACTIC> Queue popped.\n");
  }
  if (9 < tactics->queue) {
    mono_print("%s\n","Event queue.\n");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\tactics.cpp",0x63a);
    sttng_fatal_error(0,"Event queue.\n",config_error_exit_code());
  }
  if (tactics->queues[tactics->queue] != 0) {
    lists_free(tactics->queues[tactics->queue],0);
  }
  tactics->queues[tactics->queue] = 0;
  if (tactics->queue == 0) {
    mono_print("TACTIC> *ERROR* Event queue stack less than zero! (%s)\n",g_tactic_owner);
  }
  else {
    tactics->queue = tactics->queue + -1;
  }
  return;
}

/** @brief Tactics action: reports an unknown or unimplemented DO command.
 *  @note DOS VA 0x7e7f0, 31 bytes. */
void tactics_do_unknown(void)

{
  mono_print("TACTIC> *ERROR* Unknown or unimplemented DO command!\n");
  return;
}

/** @brief Tactics action SET BEARING: only prints the trace line.
 *  @note DOS VA 0x7e80f, 40 bytes. */
void tactics_do_bearing(void)

{
  if ((*(undefined4 *)&g_tactic_trace) != 0) {
    mono_print("TACTIC> Set Bearing\n");
  }
  return;
}

/** @brief Tactics action OPPOSE: only prints the trace line. [inf]
 *  @note DOS VA 0x7e837, 40 bytes. */
void tactics_do_oppose(undefined4 args)

{
  if ((*(undefined4 *)&g_tactic_trace) != 0) {
    mono_print("TACTIC> Oppose\n");
  }
  return;
}

/** Operands of a tactics speed action. */
struct TacticSpeedAction {
  int speed;               /**< the operand when the subject is 0 */
  int subject;             /**< 0 the speed above, 25 the ship's speed, 24 or 26 the target's; negative negates it */
  unsigned int op;         /**< 10 "=", 11 "+=", 12 "-=", 13 "*=", 14 "/=" on the ship's speed (float at +0x190) */
};

/** Run a tactics speed action: set or adjust the ship's speed by a constant or another ship's speed.
 *  @note DOS VA 0x7e85f [asm]. */
void tactics_do_speed(TacticSpeedAction *action)
{
  int value;
  int negate;

  negate = 0;
  if (g_tactic_trace) {
    mono_print("TACTIC> Set Speed\n");
    mono_print("TACTIC> speed %s %d\n", tactic_op_names[action->op], action->speed);
  }
  if (action->subject < 0)
    negate = 1;
  switch (action->subject > 0 ? action->subject : -action->subject) {
  case TACTIC_VALUE:
    value = action->speed;
    break;
  case TACTIC_FRIEND:
    value = (int)g_tactic_ship->desired_speed;
    break;
  case TACTIC_FOE:
  case TACTIC_TARGET:
    value = (int)g_tactic_target->desired_speed;
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown subject of speed verb\n");
    break;
  }
  if (negate)
    value = -value;
  switch (action->op) {
  case SET_TO:
    g_tactic_ship->desired_speed = value;
    break;
  case SET_ADD:
    g_tactic_ship->desired_speed += value;
    break;
  case SET_SUBTRACT:
    g_tactic_ship->desired_speed -= value;
    break;
  case SET_MULTIPLY:
    g_tactic_ship->desired_speed *= value;
    break;
  case SET_DIVIDE:
    g_tactic_ship->desired_speed /= value;
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown operation for speed\n");
    break;
  }
}

/** Operands of a tactics position action. */
struct TacticPositionAction {
  unsigned int axis;       /**< 1 X, 2 Y, 3 Z of the ship's position (+0x12c) */
  int subject;             /**< 0 the value, 25 the ship's coordinate, 24 or 26 the target's; negative negates it */
  float value;             /**< the operand when the subject is 0 */
  unsigned int op;         /**< 10 "=", 11 "+=", 12 "-=", 13 "*=", 14 "/=" */
};

/** Run a tactics position action: set or adjust one coordinate of the ship's position.  A zero value takes the
 *  subject's coordinate on that axis.  The trace prints the float value with %d (as the original).
 *  @note DOS VA 0x7ea1b [asm]. */
void tactics_do_position(TacticPositionAction *action)
{
  float *ship_position;
  float *subject_position;
  float *coordinate;
  float value;
  int negate;

  ship_position = 0;
  subject_position = 0;
  coordinate = 0;
  value = 0;
  negate = 0;
  if (g_tactic_trace) {
    mono_print("TACTIC> Set Position\n");
    mono_print("TACTIC> operation = %d\n", action->op);
    mono_print("TACTIC> axis = %d\n", action->axis);
    mono_print("TACTIC> val  = %d\n", (double)action->value);
  }
  ship_position = g_tactic_ship->position;
  if (action->subject < 0)
    negate = 1;
  switch (action->subject > 0 ? action->subject : -action->subject) {
  case TACTIC_VALUE:
    value = action->value;
    break;
  case TACTIC_FRIEND:
    subject_position = g_tactic_ship->position;
    break;
  case TACTIC_FOE:
  case TACTIC_TARGET:
    subject_position = g_tactic_target->position;
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown subject of position (%d)\n", action->subject);
    break;
  }
  switch (action->axis) {
  case AXIS_X:
    if (value == 0.0)
      value = subject_position[0];
    coordinate = ship_position;
    break;
  case AXIS_Y:
    if (value == 0.0)
      value = subject_position[1];
    coordinate = ship_position + 1;
    break;
  case AXIS_Z:
    if (value == 0.0)
      value = subject_position[2];
    coordinate = ship_position + 2;
    break;
  default:
    break;
  }
  if (negate)
    value = -value;
  switch (action->op) {
  case SET_TO:
    *coordinate = value;
    break;
  case SET_ADD:
    *coordinate += value;
    break;
  case SET_SUBTRACT:
    *coordinate -= value;
    break;
  case SET_MULTIPLY:
    *coordinate *= value;
    break;
  case SET_DIVIDE:
    *coordinate /= value;
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown operation for speed\n");
    break;
  }
}

/** Run a tactics waypoint action: turn the ship's waypoint on (+0x1c4) and set or adjust one of its coordinates
 *  (+0x1b8), as tactics_do_position does for the position.  A target that texture_ship_is_cloaked rejects turns the
 *  waypoint off instead.  A waypoint away from every ship asks camera_request for event 4.
 *  @note DOS VA 0x7ec6f [asm]. */
void tactics_do_waypoint(TacticPositionAction *action)
{
  float *waypoint;
  float *subject_position;
  float *coordinate;
  float value;
  int negate;

  waypoint = 0;
  subject_position = 0;
  coordinate = 0;
  value = 0;
  negate = 0;
  if (g_tactic_trace) {
    mono_print("TACTIC> Set Way\n");
    mono_print("TACTIC> operation = %d\n", action->op);
    mono_print("TACTIC> axis = %d\n", action->axis);
    mono_print("TACTIC> val  = %d\n", (double)action->value);
  }
  g_tactic_ship->has_waypoint = 1;
  waypoint = g_tactic_ship->waypoint;
  if (action->subject < 0)
    negate = 1;
  switch (action->subject > 0 ? action->subject : -action->subject) {
  case TACTIC_VALUE:
    value = action->value;
    break;
  case TACTIC_FRIEND:
    subject_position = g_tactic_ship->position;
    break;
  case TACTIC_FOE:
  case TACTIC_TARGET:
    subject_position = g_tactic_target->position;
    if (texture_ship_is_cloaked(g_tactic_target)) {
      g_tactic_ship->has_waypoint = 0;
      return;
    }
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown subject of way point (%d)\n", action->subject);
    break;
  }
  switch (action->axis) {
  case AXIS_X:
    if (value == 0.0)
      value = subject_position[0];
    coordinate = waypoint;
    break;
  case AXIS_Y:
    if (value == 0.0)
      value = subject_position[1];
    coordinate = waypoint + 1;
    break;
  case AXIS_Z:
    if (value == 0.0)
      value = subject_position[2];
    coordinate = waypoint + 2;
    break;
  default:
    break;
  }
  if (negate)
    value = -value;
  switch (action->op) {
  case SET_TO:
    *coordinate = value;
    break;
  case SET_ADD:
    *coordinate += value;
    break;
  case SET_SUBTRACT:
    *coordinate -= value;
    break;
  case SET_MULTIPLY:
    *coordinate *= value;
    break;
  case SET_DIVIDE:
    *coordinate /= value;
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown operation for speed\n");
    break;
  }
  if (!tactics_point_near_ship(waypoint))
    camera_request(g_tactic_ship, 4, g_tactic_ship->view_flags | 0x2000);
}

/** True when a point lies within twice the radius (+0x2c) of any combat ship.
 *  @note DOS VA 0x7ef26 [asm]; tactics_do_waypoint tests the new waypoint with it. */
bool tactics_point_near_ship(float *point)
{
  unsigned int count;
  float radius;
  unsigned int i;

  if (point == 0)
    return false;
  count = g_combat_state->ship_count;
  for (i = 0; i < count; i++) {
    radius = g_combat_state->ships[i]->radius * 2.0f;
    if (vec_distance(g_combat_state->ships[i]->position, point) < radius)
      return true;
  }
  return false;
}

/** Operands of a tactics orientation action. */
struct TacticOrientationAction {
  unsigned int op;         /**< 10 "=", 11 "+=", 12 "-=", 13 "*=", 14 "/=", 15 ">>=", 16 "<<=" */
  unsigned int axis;       /**< 11, 12 or 13: which of the ship's three turn rates (floats at +0x160) */
  int subject;             /**< 0 the value, 25 the ship's orientation angle, 24 or 26 the target's; negative negates */
  int value;               /**< the operand when the subject is 0 */
};

/** Run a tactics orientation action: change one of the ship's turn rates, as an integer, by a constant or another
 *  ship's orientation angle (ints at +0x150), clamped to -100..100.
 *  @note DOS VA 0x7efc6 [asm]. */
void tactics_do_orientation(TacticOrientationAction *action)
{
  float *rates;
  float *rate;
  int *unused;
  int *subject_angles;
  int current;
  int value;
  int negate;

  rates = 0;
  rate = 0;
  unused = 0;
  subject_angles = 0;
  current = 0;
  value = 0;
  negate = 0;
  if (g_tactic_trace) {
    mono_print("TACTIC> Set Orientation\n");
    mono_print("TACTIC> operation = %d\n", action->op);
    mono_print("TACTIC> type      = %d\n", action->subject);
    mono_print("TACTIC> axis      = %d\n", action->axis);
    mono_print("TACTIC> val       = %d\n", action->value);
  }
  rates = g_tactic_ship->steering.axis;
  if (action->subject < 0)
    negate = 1;
  switch (action->subject > 0 ? action->subject : -action->subject) {
  case TACTIC_VALUE:
    value = action->value;
    break;
  case TACTIC_FRIEND:
    subject_angles = (int *)g_tactic_ship->angles;
    break;
  case TACTIC_FOE:
  case TACTIC_TARGET:
    subject_angles = (int *)g_tactic_target->angles;
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown subject of orientation\n");
    break;
  }
  switch (action->axis) {
  case TACTIC_HEADING:
    if (value == 0)
      value = subject_angles[0];
    current = (int)rates[0];
    rate = rates;
    break;
  case TACTIC_CLIMB:
    if (value == 0)
      value = subject_angles[1];
    current = (int)rates[1];
    rate = rates + 1;
    break;
  case TACTIC_BANK:
    if (value == 0)
      value = subject_angles[2];
    current = (int)rates[2];
    rate = rates + 2;
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown axis of orientation\n");
    break;
  }
  if (negate)
    value = -value;
  switch (action->op) {
  case SET_TO:
    current = value;
    break;
  case SET_ADD:
    current += value;
    break;
  case SET_SUBTRACT:
    current -= value;
    break;
  case SET_MULTIPLY:
    current *= value;
    break;
  case SET_DIVIDE:
    current /= value;
    break;
  case SET_SHIFT_RIGHT:
    current >>= value;
    break;
  case SET_SHIFT_LEFT:
    current <<= value;
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown operation for orientation\n");
    break;
  }
  current = current > -100 ? current : -100;
  current = current < 100 ? current : 100;
  *rate = current;
}

#ifndef HAVE_BLK_f8
#define HAVE_BLK_f8 1
struct BLK_f8 { unsigned long d[62]; };
#endif
/** Operands of a tactics engineering-system action. */
struct TacticSystemAction {
  int id;                  /**< the unit */
  unsigned int type;       /**< 0 the unit's damage (+0x60), 1 its target power (+0x34) */
  int value;
  unsigned int op;         /**< 10 "=", 11 "+=", 12 "-=", 13 "*=", 14 "/=" */
};

/** Run a tactics engineering-system action: set or adjust a field of one of the self ship's engineering units.  The
 *  trace prints the type from an unset record pointer and the operation through the relation names (as the original).
 *  @note DOS VA 0x7f2b1 [asm]. */
void tactics_do_system(TacticSystemAction *action)
{
  EngineeringUnit *units;
  int *field;
  SHIPUNIT *engineering;

  if (g_tactic_trace) {
    mono_print("TACTIC> Set System\n");
    mono_print("TACTIC> id       = %d\n", action->id);
    mono_print("TACTIC> type     = %s\n", engineering[action->type]);
    mono_print("TACTIC> relation = %s\n", tactic_relation_names[action->op]);
    mono_print("TACTIC> val      = %d\n", action->value);
  }
  engineering = g_tactic_ship->systems;
  if (engineering == 0) {
    mono_print("TACTIC> *ERROR* System not assigned to this entity.\n");
    return;
  }
  units = engineering->units;
  if (action->id > (int)engineering->unit_count || action->id < 0) {
    mono_print("TACTIC> *ERROR* System id exceeds number of units.\n");
    return;
  }
  switch (action->type) {
  case SYSTEM_POWER:
    field = &units[action->id].power_setting;
    break;
  case SYSTEM_DAMAGE:
    field = &units[action->id].damage;
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown system type.\n");
    break;
  }
  switch (action->op) {
  case SET_TO:
    *field = action->value;
    break;
  case SET_ADD:
    *field += action->value;
    break;
  case SET_SUBTRACT:
    *field -= action->value;
    break;
  case SET_MULTIPLY:
    *field *= action->value;
    break;
  case SET_DIVIDE:
    *field /= action->value;
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown operation for system\n");
    break;
  }
}

/** @brief Tactics action: prints the action's text on the monochrome monitor.
 *  @note DOS VA 0x7f4d3, 38 bytes. */
void tactics_do_debug_print(int args)

{
  mono_print("TACTIC> %s \n",args + 4);
  return;
}

/** @brief Tactics action: shows a message.
 *  @note DOS VA 0x7f4f9, 70 bytes. */
void tactics_do_message(int args)

{
  if ((*(undefined4 *)&g_tactic_trace) != 0) {
    mono_print("TACTIC> MESSAGE \"%s\"\n",args + 4);
  }
  scanner_add_message(g_tactic_ship->slot,args + 4);
  return;
}

/** Operands of a tactics acquire action. */
struct TacticAcquireAction {
  int type;                /**< ship type (signed byte at +0x18) to target */
};

/** Run a tactics acquire action: target the first combat ship of the given type that is not already the target.
 *  @note DOS VA 0x7f53f [asm]. */
void tactics_do_acquire(TacticAcquireAction *action)
{
  CombatShip *ship;
  int i;

  if (g_tactic_trace)
    mono_print("TACTIC> ACQUIRE %d\n", action->type);
  for (i = 0; i < g_combat_state->ship_count; i++) {
    ship = g_combat_state->ships[i];
    if (ship->ship_class == action->type && ship != g_tactic_ship->target) {
      g_tactic_ship->target = ship;
      break;
    }
  }
}

/** @brief Tactics action: cloaks or decloaks the ship.
 *  @note DOS VA 0x7f5d3, 88 bytes. */
void tactics_do_cloak(int *args)

{
  if (*args != 0) {
    fx_cloak_begin(g_tactic_ship);
  }
  else {
    fx_decloak_begin(g_tactic_ship);
  }
  camera_request(g_tactic_ship,5,g_tactic_ship->view_flags | 0x10000);
  return;
}

/** @brief Tactics action SET STORY: only prints the trace line.
 *  @note DOS VA 0x7f62b, 40 bytes. */
void tactics_do_story(void)

{
  if ((*(undefined4 *)&g_tactic_trace) != 0) {
    mono_print("TACTIC> Set Story\n");
  }
  return;
}

/** Operands of a tactics fire action. */
struct TacticFireAction {
  unsigned int weapon;     /**< 16 the automatic defences, 17 the cloaked-target attack */
};

/** Run a tactics fire action, unless the ship is of type 2 and its target is cloaked (flag 8 at +0x2b).
 *  @note DOS VA 0x7f653 [asm]. */
void tactics_do_fire(TacticFireAction *action)
{
  if (g_tactic_trace) {
    mono_print("TACTIC> FIRE!\n");
    mono_print("TACTIC> weapon   = %d\n", action->weapon);
  }
  if (g_tactic_ship->ship_class == SHIP_ENTERPRISE && ((g_tactic_target->flags & 0x8000000) ? 1 : 0))
    return;
  switch (action->weapon) {
  case TACTIC_PHASER:
    weapons_fire_phasers(g_tactic_ship);
    break;
  case TACTIC_PHOTON:
    weapons_fire_torpedo((int)g_tactic_ship, 0, 0);
    break;
  }
}

/** Operands of a SWITCH (multi-way branch) instruction. */
struct TacticSwitch {
  int type;                /**< SKILL (30) chooses by g_difficulty, RAND (22) at random, else branch 0 */
  int index;
  int mode;                /**< GOSUB (33) pushes a return address first */
  int total;               /**< number of branches */
  int offsets[10];         /**< +0x10: branch offsets from the script base */
  int pages[10];           /**< +0x38: their page numbers (trace only) */
};

/** Run a SWITCH instruction: pick a branch by skill level, at random, or the first, and jump to it (a bad choice is
 *  fatal).
 *  @note DOS VA 0x7f70c [asm]. */
void tactics_do_switch(SCRIPT *script)
{
  int choice;
  TacticSwitch *sw;

  sw = (TacticSwitch *)(script->current + 0xc);
  if (g_tactic_trace) {
    mono_print("TACTIC> Switch!\n");
    mono_print("TACTIC> type        = %d\n", sw->type);
    mono_print("TACTIC> index       = %d\n", sw->index);
    mono_print("TACTIC> total       = %d\n", sw->total);
    for (choice = 0; choice < sw->total; choice++) {
      mono_print("TACTIC> offset[%2d]  = %ld\n", choice, sw->offsets[choice]);
      mono_print("TACTIC> pagenum[%2d] = %d\n", choice, sw->pages[choice]);
    }
  }
  choice = 0;
  if (sw->type == 0x1e)
    choice = g_difficulty;
  if (sw->type == 0x16)
    choice = util_random_below(sw->total - 1);
  if (choice < 0 || choice >= sw->total) {
    mono_print("%s\n", "Bad tactic branch address.");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\space\\tactics.cpp", 0x905);
    sttng_fatal_error(0, "Bad tactic branch address.", config_error_exit_code());
  }
  if (sw->mode == 0x21)
    tactics_push_return(script);
  script->current = (char *)((int)script->image + sw->offsets[choice]);
}

/** @brief Tactics action: sets whether tactics run.
 *  @note DOS VA 0x7f88c, 27 bytes. */
void tactics_do_enable(undefined4 *args)

{
  (*(undefined4 *)&g_tactic_trace) = *args;
  return;
}

/** Run a BUTTON instruction: for the player's ship only (combat +0xc), add (flag at operand +0xc) or remove a tactics
 *  menu button with the label at operand +0x10; then step to the next instruction.
 *  @note DOS VA 0x7f8a7 [asm]. */
void tactics_do_button(SCRIPT *script)
{
  int *operand;
  char *insn;

  insn = script->current;
  if (g_tactic_ship != g_combat_state->player) {
    script->current = TACTIC_NEXT(insn);
    return;
  }
  operand = (int *)(script->current + 0xc);
  if (g_tactic_trace) {
    mono_print("TACTIC> Button\n");
    mono_print("TACTIC> label   = %s\n", operand + 4);
    mono_print("TACTIC> offset  = %d\n", operand[2]);
    mono_print("TACTIC> pagenum = %d\n", operand[1]);
  }
  if (operand[3] != 0)
    menu_add_button(operand);
  else
    menu_remove_button(operand);
  script->current = TACTIC_NEXT(insn);
}

/** @brief Tactics action: adds or removes a menu heading.
 *  @note DOS VA 0x7f97f, 118 bytes. */
void tactics_do_menu(int args)

{
  if ((*(undefined4 *)&g_tactic_trace) != 0) {
    mono_print("TACTIC> Menu\n");
    mono_print("TACTIC> label   = %s\n",args + 0x10);
    mono_print("TACTIC> id      = %d\n",*(undefined4 *)(args + 4));
  }
  if (*(int *)(args + 0xc) != 0) {
    menu_add_heading(args);
  }
  else {
    menu_remove_heading(*(undefined4 *)(args + 4));
  }
  return;
}

/** Operands of a tactics ENGAGE action. */
struct TacticEngageAction {
  int mode;                /**< 0 OFF, 1 ON, 2 LOCK, 3 UNLOCK */
};


/** Run a tactics ENGAGE action: track LOCK/UNLOCK and pass the mode to exit_error_unknown_engage.
 *  @note DOS VA 0x7f9f5 [asm]. */
void tactics_do_engage(TacticEngageAction *action)
{
  if (g_tactic_trace) {
    mono_print("TACTIC> Engage ");
    switch (action->mode) {
    case 0:
      mono_print("OFF\n");
      break;
    case 1:
      mono_print("ON\n");
      break;
    case 2:
      mono_print("LOCK\n");
      break;
    case 3:
      mono_print("UNLOCK\n");
      break;
    default:
      break;
    }
  }
  if (action->mode == 2)
    g_tactic_locked = 1;
  if (action->mode == 3) {
    if (g_tactic_locked)
      g_tactic_unlocked = 1;
    g_tactic_locked = 0;
  }
  exit_error_unknown_engage(action->mode);
}

/** Run a GOTO instruction: jump to the offset (operand +4) from the script base, or to the idle page (+0x10) when the
 *  page number is -2.
 *  @note DOS VA 0x7facd [asm]. */
void tactics_do_goto(SCRIPT *script)
{
  int *operand;

  operand = (int *)(script->current + 0xc);
  if (g_tactic_trace) {
    mono_print("TACTIC> Branch!\n");
    mono_print("TACTIC> type    = %d\n", operand[0]);
    mono_print("TACTIC> offset  = %d\n", operand[1]);
    mono_print("TACTIC> pagenum = %d\n", operand[2]);
  }
  if (operand[2] == -2) {
    if (script->idle_page != 0)
      script->current = (char *)script->idle_page;
    else
      mono_print("ERROR: No idle page defined. (%s)", g_tactic_owner);
  } else {
    script->current = (char *)((int)script->image + operand[1]);
  }
}

/** Run a GOSUB instruction: push the return address and jump to the offset (operand +4) from the script base.
 *  @note DOS VA 0x7fb86 [asm]. */
void tactics_do_gosub(SCRIPT *script)
{
  int *operand;

  tactics_push_return(script);
  operand = (int *)(script->current + 0xc);
  if (g_tactic_trace) {
    mono_print("TACTIC> Subroutine!\n");
    mono_print("TACTIC> type    = %d\n", operand[0]);
    mono_print("TACTIC> offset  = %d\n", operand[1]);
    mono_print("TACTIC> pagenum = %d\n", operand[2]);
    mono_print("TACTIC> retval  = %d\n", operand[3]);
  }
  script->current = (char *)((int)script->image + operand[1]);
}

/** Evaluate a tactics "when fired upon" trigger: the ship's fired-upon flag (bit 0 of the int at +0x28).
 *  @note DOS VA 0x7fc29 [asm]. */
bool tactics_when_fired_upon(void)
{
  if (g_tactic_trace)
    mono_print("TACTIC> When Fired Upon\n");
  if ((g_tactic_ship->flags & 1) ? 1 : 0)
    return 1;
  return 0;
}

/** The handler for an unknown or unimplemented tactics WHEN trigger: prints an error and is false.
 *  @note DOS VA 0x7fc81 [asm]. */
bool tactics_when_unknown(void)
{
  mono_print("TACTIC> *ERROR* Unknown or unimplemented WHEN command!\n");
  return false;
}

/** Evaluate a tactics "when story" trigger: never true (only the trace line).
 *  @note DOS VA 0x7fca9 [asm]. */
bool tactics_when_story(void)
{
  if (g_tactic_trace)
    mono_print("TACTIC> When Story\n");
  return false;
}

#ifndef HAVE_BLK_f8
#define HAVE_BLK_f8 1
struct BLK_f8 { unsigned long d[62]; };
#endif
/** Operands of a tactics engineering-system trigger. */
struct TacticSystemCondition {
  int id;                  /**< the unit */
  unsigned int type;       /**< 0 the unit's damage (+0x60), 1 its target power (+0x34) */
  int value;
  unsigned int relation;   /**< 1 ">", 2 ">=", 3 "=", 4 "<", 5 "<=", 6 "!=" (the unit's field against the value) */
};

/** Evaluate a tactics engineering-system trigger: a field of one of the self ship's engineering units against a value.
 *  The trace prints the "type" from an engineering record indexed by the type before the record pointer is set (an
 *  original bug, kept).  Problems print an error; an unknown relation is false.
 *  @note DOS VA 0x7fcda [asm]. */
bool tactics_when_system(TacticSystemCondition *condition)
{
  EngineeringUnit *units;
  SHIPUNIT *engineering;
  int *field;

  if (g_tactic_trace) {
    mono_print("TACTIC> When System\n");
    mono_print("TACTIC> id       = %d\n", condition->id);
    mono_print("TACTIC> type     = %s\n", engineering[condition->type]);
    mono_print("TACTIC> relation = %s\n", tactic_relation_names[condition->relation]);
    mono_print("TACTIC> val      = %d\n", condition->value);
  }
  if (g_tactic_ship->systems == 0)
    mono_print("TACTIC> *ERROR* System not assigned to self entity.\n");
  engineering = g_tactic_ship->systems;
  units = engineering->units;
  if (condition->id > (int)engineering->unit_count)
    mono_print("TACTIC> *ERROR* System id exceeds number of units.\n");
  switch (condition->type) {
  case SYSTEM_POWER:
    field = &units[condition->id].power_setting;
    break;
  case SYSTEM_DAMAGE:
    field = &units[condition->id].damage;
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown system type.\n");
    break;
  }
  switch (condition->relation) {
  case REL_EQUAL:
    return *field == condition->value;
  case REL_GREATER:
    return *field > condition->value;
  case REL_GREATER_EQUAL:
    return *field >= condition->value;
  case REL_LESS:
    return *field < condition->value;
  case REL_LESS_EQUAL:
    return *field <= condition->value;
  case REL_NOT_EQUAL:
    return *field != condition->value;
  default:
    mono_print("TACTIC> *ERROR* Unknown operation for system\n");
    break;
  }
  return false;
}
