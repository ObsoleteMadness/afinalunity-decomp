/** @file tactics.cpp */


#include "fatal.h"
#include "minmax.h"
#include "codes.h"
#include "exit.h"
#include "geoload.h"
#define QUEUE_DEPTH 9                  /**< the levels of a script's event queue */
#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "panel.h"
#include "clip_rect.h"
#include "runtime.h"
#include "lists.h"
#include "camera.h"
#include "config.h"
#include "crt.h"
#include "diff.h"
#include "flight.h"
#include "fx.h"
#include "menu.h"
#include "resmgr.h"
#include "scanner.h"
#include "sttng.h"
#include "texture.h"
#include "trace.h"
#include "util.h"
#include "weapons.h"
#include "string_casts.h"
#include "tactics.h"
#include "math3d.h"
#define BAD_FILE_WORDS 128               /**< printed when a file is not one of tactics */
#define PAGE_NAME_AT 8                   /**< a page: its place in the file, a number and its name */
#define MESSAGE_TEXT_AT 4
#define TACTIC_HEADER_BYTES 0x6b        /**< "TACTICS" and what the compiler of the scripts left */
#define TACTIC_QUEUES 10                /**< priority queues of a script: TacticScript::queues */

/** Linked list of loaded tactics scripts (tactics_load pushes onto it). [dec] (DOS 0x210d98) */
extern ListNode *g_tactics_scripts;  /**< DOS 0x210d98 */

/** Non-zero when the tactics system is active (set by tactics_do_enable). [dec] (DOS 0x210d90) */

/** Name of the running tactic, printed in TACTIC> mono messages. [dec] (DOS 0x210da4) */

/** Ship the running tactic controls (+0x1c4 flag byte, +0x1c scanner). [inf] (DOS 0x210d9c) */

bool tactics_when_unknown(void);

/** @brief Frees a ship's tactics with its stacks and script.
 *  @note DOS VA 0x7cf24, 187 bytes. */
void SCRIPT::release()

{
  uint i;
  
  if (this->returns != 0) {
    lists_free(this->returns,0);
  }
  this->returns = 0;
  for (i = 0; i <= this->queue; i++) {
    lists_free(this->queues[i],0);
    this->queues[i] = 0;
  }
  if (this->cached == '\0') {
    mem_free(this->image,"..\\space\\tactics.cpp",0x1e6);
  }
  this->idle_page = 0;
  mem_free(this,"..\\space\\tactics.cpp",0x1ea);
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
      ship->tactics->release();
    }
    ship->tactics = 0;
  }
  return;
}

/** Ghidra artifact, not a real global: absolute low-memory addresses 4 and 8 used by tactics_detach (the decompile lost a base pointer, probably this+4 / this+8). DOS 0x4 / 0x8. */
#if defined(TREK_BIG_ENDIAN)
/** @brief Gives the numbers of a tactics script the computer's byte order; its texts stay. */
static void tactics_to_native(char *insn, char *end)
{
  while (insn < end) {
    TacticInstruction *header = (TacticInstruction *)insn;
    char *operands = insn + sizeof(TacticInstruction);
    const char *fields = "i*";

    layout_swap(header, sizeof(TacticInstruction), "i3");
    switch (header->kind) {
    case TACTIC_PAGE:
      fields = "i2 b*";
      break;
    case TACTIC_BRANCH:
      if (header->code == TACTIC_BUTTON)
        fields = "i4 b*";
      break;
    case TACTIC_ACTION:
      if (header->code == TACTIC_PRINT || header->code == TACTIC_MESSAGE)
        fields = "i b*";
      else if (header->code == TACTIC_MENU)
        fields = "i4 b*";
      break;
    }
    layout_swap(operands, header->size, fields);
    insn = operands + header->size;
  }
}
#else
#define tactics_to_native(insn, end)
#endif

/** Load a tactic script file: a 0x70-byte SCRIPT (size +0, base +4, end +8, current +0xc, kernel page +0x14, cached flag
 *  +0x18, queue heads +0x2c, queue +0x54, running +0x58, name +0x5c, returns +0x6c) over the file's "TACTICS" image,
 *  added to the global script list.  The first page named "kernel" sets +0x14.  The copy-from-cache branch can never
 *  run (the flag was just cleared).  Returns 0 when the file cannot be read or is not a tactic file.
 *  @note DOS VA 0x7d0c1 [asm]; tactics_attach calls it. */
SCRIPT *tactics_load(char *name)
{
  unsigned int i;
  SCRIPT *script;
  SCRIPT *cached;
  int *insn;

  cached = 0;
  script = (SCRIPT *)mem_alloc(sizeof(SCRIPT), "SCRIPT", "..\\space\\tactics.cpp", 0x233);
  if (script == 0) {
    FATAL_ERROR("Couldn't create buffer for tactic script!", "..\\space\\tactics.cpp", 0x234);
  }
  script->kernel = 0;
  script->cached = 0;
  script->queue = 0;
  if (script->cached) {
    script->image = cached->image;
    script->end = cached->end;
    script->size = cached->size;
    script->current = cached->image + TACTIC_HEADER_BYTES;
    for (i = 0; i < TACTIC_QUEUES; i++)
      script->queues[i] = 0;
    script->cached = 1;
    script->name[0] = 0;
  } else {
    script->image = (char *)resmgr_load(name, &script->size);
    if (script->image == 0) {
      mem_free(script, "..\\space\\tactics.cpp", 0x25e);
      mono_print("Couldn't load tactic file \"%s\".\n", name);
      return 0;
    }
    strcpy(script->name, name);
    script->current = script->image;
    script->end = (char *)((intptr)script->image + script->size);
    if (script->current[0] == (int)'T' && script->current[1] == (int)'A' &&
        script->current[2] == (int)'C' && script->current[3] == (int)'T' &&
        script->current[4] == (int)'I' && script->current[5] == (int)'C' &&
        script->current[6] == (int)'S') {
      script->current += TACTIC_HEADER_BYTES;
      tactics_to_native(script->current, script->end);
    } else {
      mono_print("TACTIC> *ERROR* Invalid tactic file!\n");
      for (i = 0; i < BAD_FILE_WORDS; i++) {
        mono_print("%X ", *script->current++);
        if (!(i & 0x1f))
          mono_print("\n");
      }
      return 0;
    }
    script->cached = 0;
    for (i = 0; i < TACTIC_QUEUES; i++)
      script->queues[i] = 0;
  }
  g_tactics_scripts = lists_push_front(g_tactics_scripts, script);
  script->running = 1;
  script->tracing = 0;
  script->returns = 0;
  script->idle_page = 0;
  do {
    insn = (int *)script->current;
    if (*insn == TACTIC_PAGE) {
      int *page = insn + sizeof(TacticInstruction) / sizeof(int);
      mono_print("page: %s\n", (char *)page + PAGE_NAME_AT);
      if (stricmp((char *)page + PAGE_NAME_AT, "kernel") == 0)
        script->kernel = (char *)((intptr)script->image + *page);
    }
    script->current = (char *)insn + insn[2] + sizeof(TacticInstruction);
  } while (script->current < script->end);
  script->current = script->image + TACTIC_HEADER_BYTES;
  return script;
}

/** Run a ship's tactic script for one frame: set the interpreter state (trace flag +0x1c, ship +0x24, its target), lock
 *  type-2 ships until an UNLOCK, then evaluate the event queue when the script is waiting on it (+0x58 clear, queue not
 *  empty), else step the buffer while locked.
 *  @note DOS VA 0x7d458 [asm]. */
void SCRIPT::run_script()
{
  g_tactic_trace = this->tracing;
  g_tactic_ship = this->ship;
  g_tactic_target = g_tactic_ship->target;
  if (g_tactic_ship->ship_class == SHIP_ENTERPRISE)
    if (g_tactic_unlocked == (char)0)
      g_tactic_locked = 1;
  g_tactic_owner = g_tactic_ship;
  if (this->running == 0 && TACTIC_QUEUE(this) != 0) {
    if (g_tactic_trace)
      mono_print("TACTIC> Source is queue.\n");
    this->running = 0;
    this->run_when_list();
  } else {
    if (g_tactic_trace)
      mono_print("TACTIC> Source is buffer.\n");
    this->running = 1;
    do {
      this->step_instruction();
    } while (g_tactic_locked);
  }
  this->tracing = g_tactic_trace;
  if (g_tactic_trace)
    mono_print("TACTIC> ------------\n");
}

/** @brief Restarts the tactics at the delegation page (kernel page). */
void SCRIPT::delegate_control()

{
  if (this->kernel != 0) {
    this->current = this->kernel;
    this->running = 1;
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
void SCRIPT::step_instruction()
{
  char *insn;
  char *operands;
  char *address;

  insn = this->current;
  if (this->current >= this->end) {
    if (this->returns != 0) {
      address = (char *)this->returns->data;
      this->returns = lists_remove(this->returns, address);
      this->current = address;
      if (g_tactic_trace)
        mono_print("TACTIC> Returning to address (%p) (%s)\n", this->current, g_tactic_owner);
      return;
    }
    this->running = 0;
    if (TACTIC_QUEUE(this) == 0) {
      mono_print("TACTIC> Queue empty. (%s)\n", g_tactic_owner);
      this->current = this->image + TACTIC_HEADER_BYTES;
    }
    return;
  }
  switch (((TacticInstruction *)insn)->kind) {
  case TACTIC_TEST:
    this->run_when();
    break;
  case TACTIC_BRANCH:
    switch (((TacticInstruction *)insn)->code) {
    case TACTIC_BUTTON:
      this->do_button();
      break;
    case TACTIC_GOTO:
    case TACTIC_GOTO_ONCE:
      this->do_goto();
      break;
    case TACTIC_GOSUB:
    case TACTIC_GOSUB_ONCE:
      this->do_gosub();
      break;
    case TACTIC_OPPOSE:
      operands = insn + sizeof(TacticInstruction);
      tactics_do_oppose(operands);
      this->current = TACTIC_NEXT(insn);
      break;
    case TACTIC_IDLE:
      tactics_do_idle(this);
      this->current = TACTIC_NEXT(insn);
      break;
    case TACTIC_SWITCH_ONE:
    case TACTIC_RAND:
    case TACTIC_SKILL:
      this->do_switch();
      break;
    default:
      mono_print("TACTIC> *ERROR* Unknown branch type! (%s)\n", g_tactic_owner);
      break;
    }
    break;
  case TACTIC_ACTION:
    switch (((TacticInstruction *)insn)->code) {
    case TACTIC_WAY_CLEAR:
      tactics_do_clear_waypoint();
      this->current = insn + sizeof(TacticInstruction);
      break;
    case TACTIC_FLUSH:
      tactics_do_flush(this);
      this->current = insn + sizeof(TacticInstruction) + ((TacticInstruction *)insn)->size;
      break;
    case TACTIC_PUSH:
      tactics_do_push(this);
      this->current = insn + sizeof(TacticInstruction);
      break;
    case TACTIC_POP:
      tactics_do_pop(this);
      this->current = insn + sizeof(TacticInstruction);
      break;
    case TACTIC_RETURN:
      tactics_do_return(this);
      break;
    default:
      operands = insn + sizeof(TacticInstruction);
      tactic_do_handlers[((TacticInstruction *)insn)->code](operands);
      this->current = TACTIC_NEXT(insn);
      break;
    }
    break;
  case TACTIC_PAGE:
    this->current = TACTIC_NEXT(insn);
    this->running = 0;
    if (this->returns != 0) {
      address = (char *)this->returns->data;
      this->returns = lists_remove(this->returns, address);
      this->current = address;
      if (g_tactic_trace)
        mono_print("TACTIC> Returning to address (%p) (%s)\n", this->current, g_tactic_owner);
    } else if (TACTIC_QUEUE(this) == 0) {
      mono_print("TACTIC> *ERROR* No event queue found & it's the end of the page.(%s)\n", g_tactic_owner);
    }
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown token type (%d) (%s)\n", *(int *)insn, g_tactic_owner);
    this->current = TACTIC_NEXT(insn);
    break;
  }
}

/** The jumps; the ..._ONCE ones first take the statement off the queue. */
#define JUMP_BRANCHES() \
  case TACTIC_GOTO: \
    this->do_goto(); \
    break; \
  case TACTIC_GOTO_ONCE: \
    TACTIC_QUEUE(this) = lists_remove(TACTIC_QUEUE(this), entry); \
    this->do_goto(); \
    break; \
  case TACTIC_GOSUB: \
    this->do_gosub(); \
    break; \
  case TACTIC_GOSUB_ONCE: \
    TACTIC_QUEUE(this) = lists_remove(TACTIC_QUEUE(this), entry); \
    this->do_gosub(); \
    break

/** The actions on the script itself. */
#define STACK_ACTIONS() \
  case TACTIC_WAY_CLEAR: \
    tactics_do_clear_waypoint(); \
    break; \
  case TACTIC_FLUSH: \
    tactics_do_flush(this); \
    break; \
  case TACTIC_PUSH: \
    tactics_do_push(this); \
    break; \
  case TACTIC_POP: \
    tactics_do_pop(this); \
    break; \
  case TACTIC_RETURN: \
    tactics_do_return(this); \
    break

/** Evaluate the script's current event queue: for each entry whose WHEN handler holds, run its action.  A branch
 *  action (kind 2) becomes the script's current instruction (+0xc) and runs the button, branch, subroutine, oppose,
 *  idle or bad-branch handler, then marks the script (+0x58); an ordinary action (kind 1) runs the queue, waypoint and
 *  idle handlers or one from tactic_do_handlers.  An empty queue just marks the script.  The DO check tests the WHEN
 *  code again (as the original).
 *  @note DOS VA 0x7d9b2 [asm]. */
void SCRIPT::run_when_list()
{
  ListNode *node;
  unsigned int code;
  int kind;
  TacticInstruction *entry;
  TacticInstruction *action;
  char *condition;
  char *operands;

  node = 0;
  entry = 0;
  action = 0;
  condition = 0;
  operands = 0;
  if (TACTIC_QUEUE(this) == 0) {
    this->running = 1;
    return;
  }
  for (node = TACTIC_QUEUE(this); node != 0; node = node->next) {
    entry = (TacticInstruction *)node->data;
    action = (TacticInstruction *)((char *)entry + entry->size + sizeof(TacticInstruction));
    condition = (char *)entry + sizeof(TacticInstruction);
    code = entry->code;
    if (code > TACTIC_WORDS_LIMIT) {
      mono_print("TACTIC> *ERROR* Illegal Jump Address (WHEN) (%s)\n", g_tactic_owner);
      return;
    }
    if (tactic_when_handlers[code](condition)) {
      kind = action->code;
      if (code > TACTIC_WORDS_LIMIT) {
        mono_print("TACTIC> *ERROR* Illegal Jump Address (DO) (%s)\n", g_tactic_owner);
        return;
      }
      switch (action->kind) {
      case TACTIC_BRANCH:
        this->current = (char *)action;
        switch (action->code) {
        JUMP_BRANCHES();
        case TACTIC_OPPOSE: {
          char *operand = (char *)action + sizeof(TacticInstruction);
          tactics_do_oppose(operand);
          break;
        }
        case TACTIC_IDLE:
          tactics_do_idle(this);
          break;
        case TACTIC_BUTTON:
          this->do_button();
          break;
        case TACTIC_SWITCH_ONE:
        case TACTIC_RAND:
        case TACTIC_SKILL:
          this->do_switch();
          break;
        default:
          mono_print("TACTIC> *ERROR* Unknown branch type! (%s)\n", g_tactic_owner);
          break;
        }
        this->running = 1;
        break;
      case TACTIC_ACTION:
        switch (action->code) {
        STACK_ACTIONS();
        default:
          operands = (char *)action + sizeof(TacticInstruction);
          tactic_do_handlers[action->code](operands);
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
void SCRIPT::run_when()
{
  unsigned int code;
  int kind;
  TacticInstruction *entry;
  TacticInstruction *action;
  char *condition;
  char *operands;

  entry = (TacticInstruction *)this->current;
  action = (TacticInstruction *)(char *)(entry->size + ((intptr)this->current + sizeof(TacticInstruction)));
  TACTIC_QUEUE(this) = lists_push_front(TACTIC_QUEUE(this), entry);
  code = entry->code;
  kind = action->code;
  condition = (char *)entry + sizeof(TacticInstruction);
  if (tactic_when_handlers[code](condition)) {
    switch (action->kind) {
    case TACTIC_BRANCH:
      this->current = (char *)action;
      switch (action->code) {
      case TACTIC_BUTTON:
        this->do_button();
        break;
      JUMP_BRANCHES();
      case TACTIC_SWITCH_ONE:
      case TACTIC_SKILL:
        this->do_switch();
        break;
      case TACTIC_IDLE:
        tactics_do_idle(this);
        break;
      case TACTIC_OPPOSE: {
        char *operand = (char *)action + sizeof(TacticInstruction);
        tactics_do_oppose(operand);
        break;
      }
      default:
        mono_print("TACTIC> *ERROR* Unknown branch type! (%s)\n", g_tactic_owner);
        break;
      }
      break;
    case TACTIC_ACTION:
      switch (action->code) {
      STACK_ACTIONS();
      default:
        operands = (char *)action + sizeof(TacticInstruction);
        tactic_do_handlers[action->code](operands);
        this->current = (char *)action + sizeof(TacticInstruction) + action->size;
        break;
      }
      break;
    default:
      mono_print("TACTIC> *ERROR* Unknown code was added to list (opcode: %d)\n", action->kind);
      this->current = (char *)action + sizeof(TacticInstruction) + action->size;
      break;
    }
  } else {
    this->current = (char *)action + sizeof(TacticInstruction) + action->size;
  }
}

/** Push the address of the instruction after the current one (script +0xc; its length at +8 after a 0xc-byte header)
 *  on the script's return list (+0x6c).
 *  @note DOS VA 0x7e0de [asm]. */
void SCRIPT::push_return()
{
  char *instruction;
  char *next;

  instruction = this->current;
  next = ((TacticInstruction *)instruction)->size + (this->current + sizeof(TacticInstruction));
  this->returns = lists_push_front(this->returns, next);
  if (g_tactic_trace)
    mono_print("TACTIC> Return address (%p) added to list (%s)\n", next, g_tactic_owner);
}

/** @brief Empties the tactics stacks and returns to the first page.
 *  @note Mac TrekGame.ppc: 0x154dec.
 *  @note DOS VA 0x7e149, 197 bytes. */
void SCRIPT::reset_script()

{
  ListNode *node;
  char *first_page;
  int i;
  
  if ((this != 0) && (this->returns != 0)) {
    for (i = 0; i < TACTIC_QUEUES; i++) {
      if (this->queues[i] != 0) {
        lists_free(this->queues[i],0);
        this->queues[i] = 0;
      }
    }
    this->queue = 0;
    for (node = this->returns; node->next != 0;
        node = node->next) {
    }
    first_page = (char *)node->data;
    lists_free(this->returns,0);
    this->returns = 0;
    this->current = first_page;
  }
  return;
}

/** Tactics action: leaves the battle at warp (action 2: the special route of camera_try_warp_out).
 *  and while no countdown runs, call flight_combined_reactor_output, or camera_try_warp_out when the operand is 2.
 *  @note DOS VA 0x7e20e [asm]. */
void tactics_do_retreat(int *action)
{
  if (g_tactic_ship->destroyed != 0 || ((g_tactic_ship->flags & SHIP_BLOWN_UP) ? 1 : 0))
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
  ListNode *head;
  ListNode *node;
  int *operand;
  int *entry;

  operand = (int *)(script->current + sizeof(TacticInstruction));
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
    for (node = head; node != 0; node = node->next) {
      entry = (int *)node->data;
      if (entry[1] == *operand) {
        node = node->next;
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
  if (g_tactic_trace != 0) {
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
  char *idle;

  operand = (int *)(script->current + sizeof(TacticInstruction));
  if (g_tactic_trace) {
    mono_print("TACTIC> Set idle page. (%s)\n", g_tactic_owner);
    mono_print("TACTIC> page        = %d\n", operand[0]);
    mono_print("TACTIC> offset      = %d\n", operand[1]);
  }
  if (operand[1] == 0)
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "NULL idle page.\n", "..\\space\\tactics.cpp", 0x5c7);
  idle = (char *)((intptr)script->image + operand[1]);
  script->returns = lists_append(script->returns, idle);
  script->idle_page = idle;
}

/** @brief Runs a branch chosen from the tactics menu; type 0x21 also pushes the return address.
 *  @note DOS VA 0x7e500, 209 bytes. */
void SCRIPT::do_user_branch(int *branch)

{
  if (g_tactic_trace != 0) {
    mono_print("TACTIC> User Branch!\n");
    mono_print("TACTIC> type    = %d\n",*branch);
    mono_print("TACTIC> len     = %d\n",branch[3]);
    mono_print("TACTIC> offset  = %d\n",branch[2]);
    mono_print("TACTIC> pagenum = %d\n",branch[1]);
    mono_print("TACTIC> message = %s\n",branch + 4);
  }
  mono_print("branch: %s\n",branch + 4);
  if (*branch == TACTIC_GOSUB) {
    this->push_return();
  }
  this->current = (char *)((intptr)this->image + branch[2]);
  this->running = 1;
  return;
}

/** Run a PUSH instruction: move to the next event queue (at most 9) and empty it.
 *  @note DOS VA 0x7e5d1 [asm]. */
void tactics_do_push(SCRIPT *script)
{
  if (g_tactic_trace)
    mono_print("TACTIC> Queue pushed. (%s)\n", g_tactic_owner);
  script->queue++;
  if (script->queue >= QUEUE_DEPTH) {
    mono_print("TACTIC> *ERROR* Event queue stack overflow attempted! (%s)\n", g_tactic_owner);
    script->queue = QUEUE_DEPTH;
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
    script->returns = lists_remove(script->returns, address);
    script->current = address;
    mono_print("TACTIC> Returning to address (%p) (%s)\n", script->current, g_tactic_owner);
  } else if (script->idle_page != 0) {
    script->current = script->idle_page;
    mono_print("TACTIC> Returning to idle address (%p) (%s)\n", script->current, g_tactic_owner);
  } else if (g_tactic_trace) {
    script->current = script->image + TACTIC_HEADER_BYTES;
  }
}

/** @brief Tactics action: goes back to the previous event queue. */
void tactics_do_pop(SCRIPT *script)

{
  
  if (g_tactic_trace != 0) {
    mono_print("TACTIC> Queue popped.\n");
  }
  if (TACTIC_QUEUES - 1 < script->queue) {
    FATAL_ERROR("Event queue.\n", "..\\space\\tactics.cpp", 0x63a);
  }
  if (script->queues[script->queue] != 0) {
    lists_free(script->queues[script->queue],0);
  }
  script->queues[script->queue] = 0;
  if (script->queue == 0) {
    mono_print("TACTIC> *ERROR* Event queue stack less than zero! (%s)\n",g_tactic_owner);
  }
  else {
    script->queue = script->queue + -1;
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
  if (g_tactic_trace != 0) {
    mono_print("TACTIC> Set Bearing\n");
  }
  return;
}

/** @brief Tactics action OPPOSE: only prints the trace line. [inf]
 *  @note DOS VA 0x7e837, 40 bytes. */
void tactics_do_oppose(void *args)

{
  if (g_tactic_trace != 0) {
    mono_print("TACTIC> Oppose\n");
  }
  return;
}

/** Sets, adds to or scales a number of the ship by `value` (SET_*). */
#define APPLY_SET_OPERATION(place) \
  if (negate) \
    value = -value; \
  switch (action->op) { \
  case SET_TO: \
    place = value; \
    break; \
  case SET_ADD: \
    place += value; \
    break; \
  case SET_SUBTRACT: \
    place -= value; \
    break; \
  case SET_MULTIPLY: \
    place *= value; \
    break; \
  case SET_DIVIDE: \
    place /= value; \
    break; \
  default: \
    mono_print("TACTIC> *ERROR* Unknown operation for speed\n"); \
    break; \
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
    value = (int)g_tactic_ship->motion.desired_speed;
    break;
  case TACTIC_FOE:
  case TACTIC_TARGET:
    value = (int)g_tactic_target->motion.desired_speed;
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown subject of speed verb\n");
    break;
  }
  APPLY_SET_OPERATION(g_tactic_ship->motion.desired_speed);
}

/** Points `coordinate` at the axis of the action; without a value of its own the action takes the subject's. */
#define CHOOSE_COORDINATE(place) \
  switch (action->axis) { \
  case AXIS_X: \
    if (value == 0.0) \
      value = subject_position->x; \
    coordinate = &place->x; \
    break; \
  case AXIS_Y: \
    if (value == 0.0) \
      value = subject_position->y; \
    coordinate = &place->y; \
    break; \
  case AXIS_Z: \
    if (value == 0.0) \
      value = subject_position->z; \
    coordinate = &place->z; \
    break; \
  default: \
    break; \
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
  Vec3f *ship_position;
  Vec3f *subject_position;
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
  ship_position = &g_tactic_ship->motion.position;
  if (action->subject < 0)
    negate = 1;
  switch (action->subject > 0 ? action->subject : -action->subject) {
  case TACTIC_VALUE:
    value = action->value;
    break;
  case TACTIC_FRIEND:
    subject_position = &g_tactic_ship->motion.position;
    break;
  case TACTIC_FOE:
  case TACTIC_TARGET:
    subject_position = &g_tactic_target->motion.position;
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown subject of position (%d)\n", action->subject);
    break;
  }
  CHOOSE_COORDINATE(ship_position);
  APPLY_SET_OPERATION(*coordinate);
}

/** Run a tactics waypoint action: turn the ship's waypoint on (+0x1c4) and set or adjust one of its coordinates
 *  (+0x1b8), as tactics_do_position does for the position.  A target that texture_ship_is_cloaked rejects turns the
 *  waypoint off instead.  A waypoint away from every ship asks camera_request for event 4.
 *  @note DOS VA 0x7ec6f [asm]. */
void tactics_do_waypoint(TacticPositionAction *action)
{
  Vec3f *waypoint;
  Vec3f *subject_position;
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
  waypoint = &g_tactic_ship->waypoint;
  if (action->subject < 0)
    negate = 1;
  switch (action->subject > 0 ? action->subject : -action->subject) {
  case TACTIC_VALUE:
    value = action->value;
    break;
  case TACTIC_FRIEND:
    subject_position = &g_tactic_ship->motion.position;
    break;
  case TACTIC_FOE:
  case TACTIC_TARGET:
    subject_position = &g_tactic_target->motion.position;
    if (texture_ship_is_cloaked(g_tactic_target)) {
      g_tactic_ship->has_waypoint = 0;
      return;
    }
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown subject of way point (%d)\n", action->subject);
    break;
  }
  CHOOSE_COORDINATE(waypoint);
  APPLY_SET_OPERATION(*coordinate);
  if (!tactics_point_near_ship(waypoint))
    camera_request(g_tactic_ship, CAMERA_ON_SHIP_STEERS, g_tactic_ship->view_flags | CAMERA_RANK_STEERS);
}

/** True when a point lies within twice the radius (+0x2c) of any combat ship.
 *  @note DOS VA 0x7ef26 [asm]; tactics_do_waypoint tests the new waypoint with it. */
bool tactics_point_near_ship(Vec3f *point)
{
  unsigned int count;
  float radius;
  unsigned int i;

  if (point == 0)
    return false;
  count = g_combat_state->ship_count;
  for (i = 0; i < count; i++) {
    radius = g_combat_state->ships[i]->radius * 2.0f;
    if (vec_distance(&g_combat_state->ships[i]->motion.position, point) < radius)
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
  TurnRates *rates;
  float *rate;
  int *unused;
  Angles *subject_angles;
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
  rates = &g_tactic_ship->motion.steering.axis;
  if (action->subject < 0)
    negate = 1;
  switch (action->subject > 0 ? action->subject : -action->subject) {
  case TACTIC_VALUE:
    value = action->value;
    break;
  case TACTIC_FRIEND:
    subject_angles = &g_tactic_ship->motion.angles;
    break;
  case TACTIC_FOE:
  case TACTIC_TARGET:
    subject_angles = &g_tactic_target->motion.angles;
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown subject of orientation\n");
    break;
  }
  switch (action->axis) {
  case TACTIC_HEADING:
    if (value == 0)
      value = subject_angles->yaw;
    current = (int)rates->yaw;
    rate = &rates->yaw;
    break;
  case TACTIC_CLIMB:
    if (value == 0)
      value = subject_angles->pitch;
    current = rates->pitch;
    rate = &rates->pitch;
    break;
  case TACTIC_BANK:
    if (value == 0)
      value = subject_angles->roll;
    current = (int)rates->roll;
    rate = &rates->roll;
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
  current = MAX(current, -100);
  current = MIN(current, 100);
  *rate = current;
}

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
#if !defined(FIX_1995_BUGS)                 /* the original prints through a pointer that it never sets */
    mono_print("TACTIC> type     = %s\n", engineering[action->type]);
#else
    mono_print("TACTIC> type     = %d\n", action->type);
#endif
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
void tactics_do_debug_print(char *args)

{
  mono_print("TACTIC> %s \n",args + 4);
  return;
}

/** @brief Tactics action: shows a message.
 *  @note DOS VA 0x7f4f9, 70 bytes. */
void tactics_do_message(char *args)

{
  if (g_tactic_trace != 0) {
    mono_print("TACTIC> MESSAGE \"%s\"\n",args + 4);
  }
  scanner_add_message(g_tactic_ship->slot,args + MESSAGE_TEXT_AT);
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
  camera_request(g_tactic_ship,CAMERA_ON_SHIP_CLOAKS,g_tactic_ship->view_flags | CAMERA_RANK_CLOAKS);
  return;
}

/** @brief Tactics action SET STORY: only prints the trace line.
 *  @note DOS VA 0x7f62b, 40 bytes. */
void tactics_do_story(void)

{
  if (g_tactic_trace != 0) {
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
  if (g_tactic_ship->ship_class == SHIP_ENTERPRISE && ((g_tactic_target->flags & SHIP_FRIENDLY) ? 1 : 0))
    return;
  switch (action->weapon) {
  case TACTIC_PHASER:
    weapons_fire_phasers(g_tactic_ship);
    break;
  case TACTIC_PHOTON:
    weapons_fire_torpedo(g_tactic_ship, 0, 0);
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
void SCRIPT::do_switch()
{
  int choice;
  TacticSwitch *sw;

  sw = (TacticSwitch *)(this->current + sizeof(TacticInstruction));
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
  if (sw->type == TACTIC_SKILL)
    choice = g_difficulty;
  if (sw->type == TACTIC_RAND)
    choice = util_random_below(sw->total - 1);
  if (choice < 0 || choice >= sw->total) {
    FATAL_ERROR("Bad tactic branch address.", "..\\space\\tactics.cpp", 0x905);
  }
  if (sw->mode == TACTIC_GOSUB)
    this->push_return();
  this->current = (char *)((intptr)this->image + sw->offsets[choice]);
}

/** @brief Tactics action: sets whether tactics run.
 *  @note DOS VA 0x7f88c, 27 bytes. */
void tactics_do_enable(int *args)

{
  g_tactic_trace = *args;
  return;
}

/** Run a BUTTON instruction: for the player's ship only (combat +0xc), add (flag at operand +0xc) or remove a tactics
 *  menu button with the label at operand +0x10; then step to the next instruction.
 *  @note DOS VA 0x7f8a7 [asm]. */
void SCRIPT::do_button()
{
  TacticMenu *operand;
  char *insn;

  insn = this->current;
  if (g_tactic_ship != g_combat_state->player) {
    this->current = TACTIC_NEXT(insn);
    return;
  }
  operand = (TacticMenu *)(this->current + sizeof(TacticInstruction));
  if (g_tactic_trace) {
    mono_print("TACTIC> Button\n");
    mono_print("TACTIC> label   = %s\n", operand->label);
    mono_print("TACTIC> offset  = %d\n", operand->offset);
    mono_print("TACTIC> pagenum = %d\n", operand->id);
  }
  if (operand->shown != 0)
    menu_add_button(operand);
  else
    menu_remove_button(operand);
  this->current = TACTIC_NEXT(insn);
}

/** @brief Tactics action: adds or removes a menu heading.
 *  @note DOS VA 0x7f97f, 118 bytes. */
void tactics_do_menu(TacticMenu *menu)

{
  if (g_tactic_trace != 0) {
    mono_print("TACTIC> Menu\n");
    mono_print("TACTIC> label   = %s\n",menu->label);
    mono_print("TACTIC> id      = %d\n",menu->id);
  }
  if (menu->shown != 0) {
    menu_add_heading(menu);
  }
  else {
    menu_remove_heading(menu->id);
  }
  return;
}

/** Operands of a tactics ENGAGE action. */
struct TacticEngageAction {
  int mode;                /**< 0 OFF, 1 ON, 2 LOCK, 3 UNLOCK */
};


/** Run a tactics ENGAGE action: track LOCK/UNLOCK and pass the mode to exit_engage_command.
 *  @note DOS VA 0x7f9f5 [asm]. */
void tactics_do_engage(TacticEngageAction *action)
{
  if (g_tactic_trace) {
    mono_print("TACTIC> Engage ");
    switch (action->mode) {
    case ENGAGE_OFF:
      mono_print("OFF\n");
      break;
    case ENGAGE_ON:
      mono_print("ON\n");
      break;
    case ENGAGE_LOCK:
      mono_print("LOCK\n");
      break;
    case ENGAGE_UNLOCK:
      mono_print("UNLOCK\n");
      break;
    default:
      break;
    }
  }
  if (action->mode == ENGAGE_LOCK)
    g_tactic_locked = 1;
  if (action->mode == ENGAGE_UNLOCK) {
    if (g_tactic_locked)
      g_tactic_unlocked = 1;
    g_tactic_locked = 0;
  }
  exit_engage_command(action->mode);
}

/** Run a GOTO instruction: jump to the offset (operand +4) from the script base, or to the idle page (+0x10) when the
 *  page number is -2.
 *  @note DOS VA 0x7facd [asm]. */
void SCRIPT::do_goto()
{
  int *operand;

  operand = (int *)(this->current + sizeof(TacticInstruction));
  if (g_tactic_trace) {
    mono_print("TACTIC> Branch!\n");
    mono_print("TACTIC> type    = %d\n", operand[0]);
    mono_print("TACTIC> offset  = %d\n", operand[1]);
    mono_print("TACTIC> pagenum = %d\n", operand[2]);
  }
  if (operand[2] == -2) {
    if (this->idle_page != 0)
      this->current = this->idle_page;
    else
      mono_print("ERROR: No idle page defined. (%s)", g_tactic_owner);
  } else {
    this->current = (char *)((intptr)this->image + operand[1]);
  }
}

/** Run a GOSUB instruction: push the return address and jump to the offset (operand +4) from the script base.
 *  @note DOS VA 0x7fb86 [asm]. */
void SCRIPT::do_gosub()
{
  int *operand;

  this->push_return();
  operand = (int *)(this->current + sizeof(TacticInstruction));
  if (g_tactic_trace) {
    mono_print("TACTIC> Subroutine!\n");
    mono_print("TACTIC> type    = %d\n", operand[0]);
    mono_print("TACTIC> offset  = %d\n", operand[1]);
    mono_print("TACTIC> pagenum = %d\n", operand[2]);
    mono_print("TACTIC> retval  = %d\n", operand[3]);
  }
  this->current = (char *)((intptr)this->image + operand[1]);
}

/** Evaluate a tactics "when fired upon" trigger: the ship's fired-upon flag (bit 0 of the int at +0x28).
 *  @note DOS VA 0x7fc29 [asm]. */
bool tactics_when_fired_upon(void)
{
  if (g_tactic_trace)
    mono_print("TACTIC> When Fired Upon\n");
  if ((g_tactic_ship->flags & SHIP_ATTACKED) ? 1 : 0)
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
#if !defined(FIX_1995_BUGS)                 /* the original prints through a pointer that it never sets */
    mono_print("TACTIC> type     = %s\n", engineering[condition->type]);
#else
    mono_print("TACTIC> type     = %d\n", condition->type);
#endif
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

/* ---- the globals that this module owns ---- */
#include "space.h"
const char tactic_keyword_names[46][24] = {"*error*", "BUTTON", "PUSH", "POP", "GOTO", "ONCE", "ONE", "PRINT", "FIRE", "FOLLOW",
    "FLUSH", "HEADING", "CLIMB", "BANK", "SPEED", "POS", "PHASER", "PHOTON", "SYSTEM", "STORY", "THIS", "ALL", "RAND", "PROXIMITY",
    "FOE", "FRIEND", "TARGET", "BEARING", "FIRED", "DELTA", "SKILL", "PAGE", "DEBUG", "GOSUB", "ONCE", "WAY", "CLEAR", "MESSAGE",
    "ACQUIRE", "CLOAK", "MENU", "ENGAGE", "RETURN", "IDLE", "WARP", "OPPOSE"};
const char tactic_relation_names[7][24] = {"*error*", ">", ">=", "=", "<", "<=", "!="};
const char tactic_op_names[16][24] = {"*error*", "+", "-", "/", "*", "(", ")", ">>", "<<", "^", "=", "+=", "-=", "*=", "/=", ">>="};
TacticWhenHandler tactic_when_handlers[51] = {(TacticWhenHandler)tactics_when_unknown, (TacticWhenHandler)tactics_when_unknown,
    (TacticWhenHandler)tactics_when_unknown, (TacticWhenHandler)tactics_when_unknown, (TacticWhenHandler)tactics_when_unknown,
    (TacticWhenHandler)tactics_when_unknown, (TacticWhenHandler)tactics_when_unknown, (TacticWhenHandler)tactics_when_unknown,
    (TacticWhenHandler)tactics_when_unknown, (TacticWhenHandler)tactics_when_unknown, (TacticWhenHandler)tactics_when_unknown,
    (TacticWhenHandler)tactics_when_orientation, (TacticWhenHandler)tactics_when_orientation,
    (TacticWhenHandler)tactics_when_orientation, (TacticWhenHandler)tactics_when_speed, (TacticWhenHandler)tactics_when_position,
    (TacticWhenHandler)tactics_when_unknown, (TacticWhenHandler)tactics_when_unknown, (TacticWhenHandler)tactics_when_system,
    (TacticWhenHandler)tactics_when_story, (TacticWhenHandler)tactics_when_unknown, (TacticWhenHandler)tactics_when_unknown,
    (TacticWhenHandler)tactics_when_random, (TacticWhenHandler)tactics_when_proximity, (TacticWhenHandler)tactics_when_unknown,
    (TacticWhenHandler)tactics_when_unknown, (TacticWhenHandler)tactics_when_unknown, (TacticWhenHandler)tactics_when_orientation_stub,
    (TacticWhenHandler)tactics_when_fired_upon, (TacticWhenHandler)tactics_when_delay, (TacticWhenHandler)tactics_when_unknown,
    (TacticWhenHandler)tactics_when_unknown, (TacticWhenHandler)tactics_when_unknown, (TacticWhenHandler)tactics_when_unknown,
    (TacticWhenHandler)tactics_when_unknown, (TacticWhenHandler)tactics_when_waypoint, (TacticWhenHandler)tactics_when_unknown,
    (TacticWhenHandler)tactics_when_unknown, (TacticWhenHandler)tactics_when_unknown, (TacticWhenHandler)tactics_when_unknown,
    (TacticWhenHandler)tactics_when_unknown, (TacticWhenHandler)tactics_when_unknown, (TacticWhenHandler)tactics_when_unknown,
    (TacticWhenHandler)tactics_when_unknown, (TacticWhenHandler)tactics_when_unknown, (TacticWhenHandler)tactics_when_unknown,
    (TacticWhenHandler)tactics_do_unknown, (TacticWhenHandler)tactics_do_unknown, (TacticWhenHandler)tactics_do_push,
    (TacticWhenHandler)tactics_do_pop, (TacticWhenHandler)tactics_do_unknown};
TacticDoHandler g_tactic_actions[41] = {(TacticDoHandler)tactics_do_unknown, (TacticDoHandler)tactics_do_unknown,
    (TacticDoHandler)tactics_do_debug_print, (TacticDoHandler)tactics_do_fire, (TacticDoHandler)tactics_do_unknown,
    (TacticDoHandler)tactics_do_flush, (TacticDoHandler)tactics_do_orientation, (TacticDoHandler)tactics_do_orientation,
    (TacticDoHandler)tactics_do_orientation, (TacticDoHandler)tactics_do_speed, (TacticDoHandler)tactics_do_position,
    (TacticDoHandler)tactics_do_unknown, (TacticDoHandler)tactics_do_unknown, (TacticDoHandler)tactics_do_system,
    (TacticDoHandler)tactics_do_story, (TacticDoHandler)tactics_do_unknown, (TacticDoHandler)tactics_do_unknown,
    (TacticDoHandler)tactics_do_unknown, (TacticDoHandler)tactics_do_unknown, (TacticDoHandler)tactics_do_unknown,
    (TacticDoHandler)tactics_do_unknown, (TacticDoHandler)tactics_do_unknown, (TacticDoHandler)tactics_do_bearing,
    (TacticDoHandler)tactics_do_unknown, (TacticDoHandler)tactics_do_unknown, (TacticDoHandler)tactics_do_unknown,
    (TacticDoHandler)tactics_do_unknown, (TacticDoHandler)tactics_do_enable, (TacticDoHandler)tactics_do_unknown,
    (TacticDoHandler)tactics_do_unknown, (TacticDoHandler)tactics_do_waypoint, (TacticDoHandler)tactics_do_clear_waypoint,
    (TacticDoHandler)tactics_do_message, (TacticDoHandler)tactics_do_acquire, (TacticDoHandler)tactics_do_cloak,
    (TacticDoHandler)tactics_do_menu, (TacticDoHandler)tactics_do_engage, (TacticDoHandler)tactics_do_return,
    (TacticDoHandler)tactics_do_idle, (TacticDoHandler)tactics_do_retreat, (TacticDoHandler)tactics_do_oppose};
int g_tactic_trace;
char g_tactic_locked;
char g_tactic_unlocked;
ListNode *g_tactics_scripts;
CombatShip *g_tactic_ship;
CombatShip *g_tactic_target;
CombatShip *g_tactic_owner;
ListNode *g_tactic_buttons;
