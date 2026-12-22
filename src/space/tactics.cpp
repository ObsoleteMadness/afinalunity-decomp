/** @file tactics.cpp */

#define NOPROTO_tactics_tactic_way_point
#define NOPROTO_tactics_mono_print_wrapper
#define NOPROTO_tactics_tactic_set_bearing
#define NOPROTO_tactics_tactic_set_story
#define NOPROTO_tactics_tactic_when_fired
#define NOPROTO_tactics_7fc81
#define NOPROTO_tactics_tactic_when_unknown
#define NOPROTO_tactics_tactic_when_story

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

/** Linked list of loaded tactics scripts (tactics_load pushes onto it). [dec] Was Ghidra DAT_00210d98 (DOS 0x210d98). */
#define g_tactics_scripts (DAT_00210d98)

/** Non-zero when the tactics system is active (set by tactics_set_dat_210d90). [dec] Was Ghidra DAT_00210d90 (DOS 0x210d90). */
#define g_tactics_enabled (DAT_00210d90)

/** Name of the running tactic, printed in TACTIC> mono messages. [dec] Was Ghidra DAT_00210da4 (DOS 0x210da4). */
#define g_tactic_name (DAT_00210da4)

/** Ship the running tactic controls (+0x1c4 flag byte, +0x1c scanner). [inf] Was Ghidra DAT_00210d9c (DOS 0x210d9c). */
#define g_tactics_ship (DAT_00210d9c)
void tactics_tactic_way_point(void);
void tactics_mono_print_wrapper(void);
void tactics_tactic_set_bearing(void);
void tactics_tactic_set_story(void);

int runtime_b2e10(...);
int runtime_b81ec(...);
bool tactics_tactic_when_fired(void);
bool tactics_tactic_when_unknown(void);
bool tactics_tactic_when_story(void);

/** @brief (not yet identified)
 *  @note DOS VA 0x7cf24, 187 bytes. */
void tactics_7cf24(int param_1)

{
  uint local_14;
  
  if (*(int *)(param_1 + 0x6c) != 0) {
    lists_for_each(*(Menu **)(param_1 + 0x6c),0);
  }
  *(undefined4 *)(param_1 + 0x6c) = 0;
  for (local_14 = 0; local_14 <= *(uint *)(param_1 + 0x54); local_14++) {
    lists_for_each(*(Menu **)(local_14 * 4 + param_1 + 0x2c),0);
    *(undefined4 *)(local_14 * 4 + param_1 + 0x2c) = 0;
  }
  if (*(signed char *)(param_1 + 0x18) == (signed char)'\0') {
    sprite_free(*(undefined4 *)(param_1 + 4),"..\\space\\tactics.cpp",0x1e6);
  }
  *(undefined4 *)(param_1 + 0x10) = 0;
  sprite_free(param_1,"..\\space\\tactics.cpp",0x1ea);
  return;
}

/** Load the AI tactic named name (tactics_load) and attach it to a ship (+0x550): the tactic gets the ship's id (+0x1c)
 *  and the ship, and the ship's tactic flag (+0x554) is set.  A null ship or a tactic that fails to load prints an error.
 *  @note DOS VA 0x7cfdf [asm]; called by geoload. */
void tactics_attach(int entity, char *name)
{
  char *ship;

  if (entity == 0) {
    mono_print("Cannot attach a tactic to a NULL entity.\n");
    return;
  }
  ship = (char *)entity;
  *(SCRIPT **)(ship + 0x550) = tactics_load(name);
  if (*(SCRIPT **)(ship + 0x550) == 0) {
    mono_print("Problem with ai tactic \"%s\"\n", name);
    return;
  }
  *(int *)(*(char **)(ship + 0x550) + 0x20) = *(int *)(ship + 0x1c);
  *(char **)(*(char **)(ship + 0x550) + 0x24) = ship;
  *(char *)(ship + 0x554) = 1;
}

/** @brief (inferred [inf]) contains the string "Cannot dettach a tactic from a NULL entity.\\n"
 *  @note DOS VA 0x7d070, 81 bytes. */
void tactics_cannot_dettach_tactic(int param_1)

{
  if (param_1 == 0) {
    mono_print("Cannot dettach a tactic from a NULL entity.\n");
  }
  else {
    if (*(int *)(param_1 + 0x550) != 0) {
      tactics_7cf24(*(undefined4 *)(param_1 + 0x550));
    }
    *(undefined4 *)(param_1 + 0x550) = 0;
  }
  return;
}

/** Ghidra artifact, not a real global: absolute low-memory addresses 4 and 8 used by tactics_cannot_dettach_tactic (the decompile lost a base pointer, probably this+4 / this+8). DOS 0x4 / 0x8. */
extern undefined4 DAT_00000004;
extern undefined4 DAT_00000008;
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
  script = (char *)_ncalloc(0x70, "SCRIPT", "..\\space\\tactics.cpp", 0x233);
  if (script == 0) {
    mono_print("%s\n", "Couldn't create buffer for tactic script!");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\space\\tactics.cpp", 0x234);
    sttng_fatal_error(0, "Couldn't create buffer for tactic script!", config_error_exit_code());
  }
  *(int *)(script + 0x14) = 0;
  *(char *)(script + 0x18) = 0;
  *(int *)(script + 0x54) = 0;
  if (*(char *)(script + 0x18)) {
    *(int *)(script + 4) = *(int *)(cached + 4);
    *(int *)(script + 8) = *(int *)(cached + 8);
    *(int *)script = *(int *)cached;
    *(char **)(script + 0xc) = *(char **)(cached + 4) + 0x6b;
    for (i = 0; i < 10; i++)
      *(int *)(i * 4 + script + 0x2c) = 0;
    *(char *)(script + 0x18) = 1;
    *(char *)(script + 0x5c) = 0;
  } else {
    *(int *)(script + 4) = resmgr_2160c(name, script);
    if (*(int *)(script + 4) == 0) {
      sprite_free(script, "..\\space\\tactics.cpp", 0x25e);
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
      if (runtime_b2e10((char *)page + 8, "kernel") == 0)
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
void tactics_run(int script)
{
  g_tactic_trace = *(int *)(script + 0x1c);
  g_tactic_ship = *(char **)(script + 0x24);
  g_tactic_target = *(char **)(g_tactic_ship + 0x548);
  if (*(signed char *)(g_tactic_ship + 0x18) == 2)
    if (g_tactic_unlocked == (char)0)
      g_tactic_locked = 1;
  g_tactic_owner = g_tactic_ship;
  if (*(int *)(script + 0x58) == 0 && TACTIC_QUEUE(script) != 0) {
    if (g_tactic_trace)
      mono_print("TACTIC> Source is queue.\n");
    *(int *)(script + 0x58) = 0;
    tactics_run_when_list(script);
  } else {
    if (g_tactic_trace)
      mono_print("TACTIC> Source is buffer.\n");
    *(int *)(script + 0x58) = 1;
    do {
      tactics_step(script);
    } while (g_tactic_locked);
  }
  *(int *)(script + 0x1c) = g_tactic_trace;
  if (g_tactic_trace)
    mono_print("TACTIC> ------------\n");
}

void tactics_7d55e(int param_1)

{
  if (*(int *)(param_1 + 0x14) != 0) {
    *(undefined4 *)(param_1 + 0xc) = *(undefined4 *)(param_1 + 0x14);
    *(undefined4 *)(param_1 + 0x58) = 1;
  }
  else {
    mono_print("No kernel page for delegation\n");
  }
  return;
}

extern undefined * PTR_FUN_00166374;
/** Run one instruction of a tactic script (current instruction at +0xc, end at +8): a WHEN statement, an action, a
 *  branch, or the end of a page.  Past the end, return to the last pushed address (+0x6c), or report an empty queue
 *  and park the script at its base (+4) + 0x6b.
 *  @note DOS VA 0x7d59e [asm]. */
void tactics_step(int script)
{
  char *insn;
  char *operands;
  char *address;

  insn = *(char **)(script + 0xc);
  if (*(unsigned int *)(script + 0xc) >= *(unsigned int *)(script + 8)) {
    if (*(int *)(script + 0x6c) != 0) {
      address = **(char ***)(script + 0x6c);
      *(int **)(script + 0x6c) = (int *)lists_find_prev(*(Menu **)(script + 0x6c), address);
      *(char **)(script + 0xc) = address;
      if (g_tactic_trace)
        mono_print("TACTIC> Returning to address (%p) (%s)\n", *(char **)(script + 0xc), g_tactic_owner);
      return;
    }
    *(int *)(script + 0x58) = 0;
    if (TACTIC_QUEUE(script) == 0) {
      mono_print("TACTIC> Queue empty. (%s)\n", g_tactic_owner);
      *(char **)(script + 0xc) = *(char **)(script + 4) + 0x6b;
    }
    return;
  }
  switch (*(int *)insn) {
  case 0:
    tactics_run_when(script);
    break;
  case 2:
    switch (*(int *)(insn + 4)) {
    case 1:
      tactics_tactic_button(script);
      break;
    case 4:
    case 5:
      tactics_tactic_branch(script);
      break;
    case 0x21:
    case 0x22:
      tactics_tactic_subroutine(script);
      break;
    case 0x2d:
      operands = insn + 0xc;
      tactics_tactic_oppose((int)operands);
      *(char **)(script + 0xc) = TACTIC_NEXT(insn);
      break;
    case 0x2b:
      tactics_tactic_set_idle(script);
      *(char **)(script + 0xc) = TACTIC_NEXT(insn);
      break;
    case 6:
    case 0x16:
    case 0x1e:
      tactics_tactic_switch(script);
      break;
    default:
      mono_print("TACTIC> *ERROR* Unknown branch type! (%s)\n", g_tactic_owner);
      break;
    }
    break;
  case 1:
    switch (*(int *)(insn + 4)) {
    case 0x24:
      tactics_tactic_way_point();
      *(char **)(script + 0xc) = insn + 0xc;
      break;
    case 10:
      tactics_tactic_queue_type(script);
      *(char **)(script + 0xc) = insn + 0xc + *(int *)(insn + 8);
      break;
    case 2:
      tactics_tactic_queue_pushed(script);
      *(char **)(script + 0xc) = insn + 0xc;
      break;
    case 3:
      tactics_tactic_queue_popped(script);
      *(char **)(script + 0xc) = insn + 0xc;
      break;
    case 0x2a:
      tactics_tactic_returning_idle(script);
      break;
    default:
      operands = insn + 0xc;
      tactic_do_handlers[*(int *)(insn + 4)](operands);
      *(char **)(script + 0xc) = TACTIC_NEXT(insn);
      break;
    }
    break;
  case 3:
    *(char **)(script + 0xc) = TACTIC_NEXT(insn);
    *(int *)(script + 0x58) = 0;
    if (*(int *)(script + 0x6c) != 0) {
      address = **(char ***)(script + 0x6c);
      *(int **)(script + 0x6c) = (int *)lists_find_prev(*(Menu **)(script + 0x6c), address);
      *(char **)(script + 0xc) = address;
      if (g_tactic_trace)
        mono_print("TACTIC> Returning to address (%p) (%s)\n", *(char **)(script + 0xc), g_tactic_owner);
    } else if (TACTIC_QUEUE(script) == 0) {
      mono_print("TACTIC> *ERROR* No event queue found & it's the end of the page.(%s)\n", g_tactic_owner);
    }
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown token type (%d) (%s)\n", *(int *)insn, g_tactic_owner);
    *(char **)(script + 0xc) = TACTIC_NEXT(insn);
    break;
  }
}

extern undefined * PTR_FUN_001662bc;
extern undefined * PTR_FUN_00166374;
/** Evaluate the script's current event queue: for each entry whose WHEN handler holds, run its action.  A branch
 *  action (kind 2) becomes the script's current instruction (+0xc) and runs the button, branch, subroutine, oppose,
 *  idle or bad-branch handler, then marks the script (+0x58); an ordinary action (kind 1) runs the queue, waypoint and
 *  idle handlers or one from tactic_do_handlers.  An empty queue just marks the script.  The DO check tests the WHEN
 *  code again (as the original).
 *  @note DOS VA 0x7d9b2 [asm]. */
void tactics_run_when_list(int script)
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
    *(int *)(script + 0x58) = 1;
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
      case 2:
        *(char **)(script + 0xc) = action;
        switch (*(int *)(action + 4)) {
        case 4:
          tactics_tactic_branch(script);
          break;
        case 5:
          TACTIC_QUEUE(script) = lists_find_prev(TACTIC_QUEUE(script), entry);
          tactics_tactic_branch(script);
          break;
        case 0x21:
          tactics_tactic_subroutine(script);
          break;
        case 0x22:
          TACTIC_QUEUE(script) = lists_find_prev(TACTIC_QUEUE(script), entry);
          tactics_tactic_subroutine(script);
          break;
        case 0x2d: {
          char *operand = action + 0xc;
          tactics_tactic_oppose((int)operand);
          break;
        }
        case 0x2b:
          tactics_tactic_set_idle(script);
          break;
        case 1:
          tactics_tactic_button(script);
          break;
        case 6:
        case 0x16:
        case 0x1e:
          tactics_tactic_switch(script);
          break;
        default:
          mono_print("TACTIC> *ERROR* Unknown branch type! (%s)\n", g_tactic_owner);
          break;
        }
        *(int *)(script + 0x58) = 1;
        break;
      case 1:
        switch (*(int *)(action + 4)) {
        case 0x24:
          tactics_tactic_way_point();
          break;
        case 10:
          tactics_tactic_queue_type(script);
          break;
        case 2:
          tactics_tactic_queue_pushed(script);
          break;
        case 3:
          tactics_tactic_queue_popped(script);
          break;
        case 0x2a:
          tactics_tactic_returning_idle(script);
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

extern undefined * PTR_FUN_001662bc;
extern undefined * PTR_FUN_00166374;
/** Run the script's current instruction as a WHEN statement: add it to the current event queue, then if its WHEN
 *  handler holds run its action as tactics_run_when_list does; otherwise, and after an ordinary action, step the
 *  current instruction past the action.
 *  @note DOS VA 0x7dd74 [asm]. */
void tactics_run_when(int script)
{
  unsigned int code;
  int kind;
  char *entry;
  char *action;
  char *condition;
  char *operands;

  entry = *(char **)(script + 0xc);
  action = (char *)(*(int *)(entry + 8) + (*(int *)(script + 0xc) + 0xc));
  TACTIC_QUEUE(script) = lists_push_front(TACTIC_QUEUE(script), (int)entry);
  code = *(unsigned int *)(entry + 4);
  kind = *(int *)(action + 4);
  condition = entry + 0xc;
  if (tactic_when_handlers[code](condition)) {
    switch (*(int *)action) {
    case 2:
      *(char **)(script + 0xc) = action;
      switch (*(int *)(action + 4)) {
      case 1:
        tactics_tactic_button(script);
        break;
      case 4:
        tactics_tactic_branch(script);
        break;
      case 5:
        TACTIC_QUEUE(script) = lists_find_prev(TACTIC_QUEUE(script), entry);
        tactics_tactic_branch(script);
        break;
      case 0x21:
        tactics_tactic_subroutine(script);
        break;
      case 0x22:
        TACTIC_QUEUE(script) = lists_find_prev(TACTIC_QUEUE(script), entry);
        tactics_tactic_subroutine(script);
        break;
      case 6:
      case 0x1e:
        tactics_tactic_switch(script);
        break;
      case 0x2b:
        tactics_tactic_set_idle(script);
        break;
      case 0x2d: {
        char *operand = action + 0xc;
        tactics_tactic_oppose((int)operand);
        break;
      }
      default:
        mono_print("TACTIC> *ERROR* Unknown branch type! (%s)\n", g_tactic_owner);
        break;
      }
      break;
    case 1:
      switch (*(int *)(action + 4)) {
      case 0x24:
        tactics_tactic_way_point();
        break;
      case 10:
        tactics_tactic_queue_type(script);
        break;
      case 2:
        tactics_tactic_queue_pushed(script);
        break;
      case 3:
        tactics_tactic_queue_popped(script);
        break;
      case 0x2a:
        tactics_tactic_returning_idle(script);
        break;
      default:
        operands = action + 0xc;
        tactic_do_handlers[*(int *)(action + 4)](operands);
        *(char **)(script + 0xc) = action + 0xc + *(int *)(action + 8);
        break;
      }
      break;
    default:
      mono_print("TACTIC> *ERROR* Unknown code was added to list (opcode: %d)\n", *(int *)action);
      *(char **)(script + 0xc) = action + 0xc + *(int *)(action + 8);
      break;
    }
  } else {
    *(char **)(script + 0xc) = action + 0xc + *(int *)(action + 8);
  }
}

/** Push the address of the instruction after the current one (script +0xc; its length at +8 after a 0xc-byte header)
 *  on the script's return list (+0x6c).
 *  @note DOS VA 0x7e0de [asm]. */
void tactics_tactic_return_address(int script)
{
  char *instruction;
  char *next;

  instruction = *(char **)(script + 0xc);
  next = *(int *)(instruction + 8) + (*(char **)(script + 0xc) + 0xc);
  *(int **)(script + 0x6c) = lists_push_front(*(Menu **)(script + 0x6c), (int)next);
  if (g_tactic_trace)
    mono_print("TACTIC> Return address (%p) added to list (%s)\n", next, g_tactic_owner);
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x154dec.
 *  @note DOS VA 0x7e149, 197 bytes. */
void tactics_7e149(int param_1)

{
  undefined4 *local_1c;
  undefined4 local_18;
  int local_14;
  
  if ((param_1 != 0) && (*(int *)(param_1 + 0x6c) != 0)) {
    for (local_14 = 0; local_14 < 10; local_14++) {
      if (*(int *)(local_14 * 4 + param_1 + 0x2c) != 0) {
        lists_for_each(*(Menu **)(local_14 * 4 + param_1 + 0x2c),0);
        *(undefined4 *)(local_14 * 4 + param_1 + 0x2c) = 0;
      }
    }
    *(undefined4 *)(param_1 + 0x54) = 0;
    for (local_1c = *(undefined4 **)(param_1 + 0x6c); local_1c[2] != 0;
        local_1c = (undefined4 *)local_1c[2]) {
    }
    local_18 = *local_1c;
    lists_for_each(*(Menu **)(param_1 + 0x6c),0);
    *(undefined4 *)(param_1 + 0x6c) = 0;
    *(undefined4 *)(param_1 + 0xc) = local_18;
  }
  return;
}

/** Tactics action (not yet identified): for a ship of type 2 that is not disabled (+0x24), has flag 0x80 clear (+0x28)
 *  and while no countdown runs, call flight_combined_reactor_output, or camera_8ef28 when the operand is 2.
 *  @note DOS VA 0x7e20e [asm]. */
void tactics_7e20e(int *action)
{
  if (*(int *)(g_tactic_ship + 0x24) != 0 || ((*(int *)(g_tactic_ship + 0x28) & 0x80) ? 1 : 0))
    return;
  if (g_countdown_deadline == 0)
    if (*(signed char *)(g_tactic_ship + 0x18) == 2) {
      if (*action != 2)
        flight_combined_reactor_output(g_tactic_ship);
      else
        camera_8ef28(g_tactic_ship);
    }
}

/** Run a FLUSH action: ALL (21) empties the current event queue, BUTTON (1) the pending buttons, and any other keyword
 *  drops the queue's entries of that WHEN code.
 *  @note DOS VA 0x7e28e [asm]. */
void tactics_tactic_queue_type(int script)
{
  void *head;
  int *node;
  int *operand;
  int *entry;

  operand = (int *)(*(char **)(script + 0xc) + 0xc);
  switch (*operand) {
  case 0x15:
    if (g_tactic_trace)
      mono_print("TACTIC> Queue flushed. (%s)\n", g_tactic_owner);
    if (TACTIC_QUEUE(script) != 0)
      lists_for_each((Menu *)TACTIC_QUEUE(script), 0);
    TACTIC_QUEUE(script) = 0;
    break;
  case 1:
    if (g_tactic_trace)
      mono_print("TACTIC> Buttons flushed.\n");
    if (g_tactic_buttons != 0)
      lists_for_each((Menu *)g_tactic_buttons, 0);
    g_tactic_buttons = 0;
    break;
  default:
    mono_print("TACTIC> Queue type %s flushed.\n", tactic_keyword_names[*operand]);
    head = TACTIC_QUEUE(script);
    for (node = (int *)head; node != 0; node = (int *)node[2]) {
      entry = (int *)node[0];
      if (entry[1] == *operand) {
        node = (int *)node[2];
        head = lists_find_prev(head, node);
      }
    }
    TACTIC_QUEUE(script) = head;
    break;
  }
}

/** @brief (inferred [inf]) contains the string "TACTIC> Way point cleared. (%s)\\n"
 *  @note DOS VA 0x7e409, 58 bytes. */
void tactics_tactic_way_point(void)

{
  if (g_tactics_enabled != 0) {
    mono_print("TACTIC> Way point cleared. (%s)\n",g_tactic_name);
  }
  *(undefined1 *)(g_tactics_ship + 0x1c4) = 0;
  return;
}

/** Run an IDLE instruction: append the idle page (operand +4, an offset from the script base) to the return list and
 *  remember it (+0x10).
 *  @note DOS VA 0x7e443 [asm]. */
void tactics_tactic_set_idle(int script)
{
  int *operand;
  int idle;

  operand = (int *)(*(char **)(script + 0xc) + 0xc);
  if (g_tactic_trace) {
    mono_print("TACTIC> Set idle page. (%s)\n", g_tactic_owner);
    mono_print("TACTIC> page        = %d\n", operand[0]);
    mono_print("TACTIC> offset      = %d\n", operand[1]);
  }
  if (operand[1] == 0)
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "NULL idle page.\n", "..\\space\\tactics.cpp", 0x5c7);
  idle = *(int *)(script + 4) + operand[1];
  *(int **)(script + 0x6c) = (int *)lists_append(*(Menu **)(script + 0x6c), idle);
  *(int *)(script + 0x10) = idle;
}

/** @brief (inferred [inf]) contains the string "TACTIC> User Branch!\\n"
 *  @note DOS VA 0x7e500, 209 bytes. */
void tactics_tactic_user_branch(int param_1,int *param_2)

{
  if (g_tactics_enabled != 0) {
    mono_print("TACTIC> User Branch!\n");
    mono_print("TACTIC> type    = %d\n",*param_2);
    mono_print("TACTIC> len     = %d\n",param_2[3]);
    mono_print("TACTIC> offset  = %d\n",param_2[2]);
    mono_print("TACTIC> pagenum = %d\n",param_2[1]);
    mono_print("TACTIC> message = %s\n",param_2 + 4);
  }
  mono_print("branch: %s\n",param_2 + 4);
  if (*param_2 == 0x21) {
    tactics_tactic_return_address(param_1);
  }
  *(int *)(param_1 + 0xc) = *(int *)(param_1 + 4) + param_2[2];
  *(undefined4 *)(param_1 + 0x58) = 1;
  return;
}

/** Run a PUSH instruction: move to the next event queue (at most 9) and empty it.
 *  @note DOS VA 0x7e5d1 [asm]. */
void tactics_tactic_queue_pushed(int script)
{
  if (g_tactic_trace)
    mono_print("TACTIC> Queue pushed. (%s)\n", g_tactic_owner);
  (*(unsigned int *)(script + 0x54))++;
  if (*(unsigned int *)(script + 0x54) >= 9) {
    mono_print("TACTIC> *ERROR* Event queue stack overflow attempted! (%s)\n", g_tactic_owner);
    *(unsigned int *)(script + 0x54) = 9;
  }
  if (TACTIC_QUEUE(script) != 0)
    lists_for_each((Menu *)TACTIC_QUEUE(script), 0);
  TACTIC_QUEUE(script) = 0;
}

/** Run a RETURN instruction: go back to the last pushed address, else to the idle page; with neither, restart the
 *  script only while the trace is on (as the original).
 *  @note DOS VA 0x7e66a [asm]. */
void tactics_tactic_returning_idle(int script)
{
  char *address;

  if (*(int *)(script + 0x6c) != 0) {
    address = **(char ***)(script + 0x6c);
    *(int **)(script + 0x6c) = (int *)lists_find_prev(*(Menu **)(script + 0x6c), address);
    *(char **)(script + 0xc) = address;
    mono_print("TACTIC> Returning to address (%p) (%s)\n", *(char **)(script + 0xc), g_tactic_owner);
  } else if (*(int *)(script + 0x10) != 0) {
    *(int *)(script + 0xc) = *(int *)(script + 0x10);
    mono_print("TACTIC> Returning to idle address (%p) (%s)\n", *(char **)(script + 0xc), g_tactic_owner);
  } else if (g_tactic_trace) {
    *(char **)(script + 0xc) = *(char **)(script + 4) + 0x6b;
  }
}

void tactics_tactic_queue_popped(int param_1)

{
  
  if (g_tactics_enabled != 0) {
    mono_print("TACTIC> Queue popped.\n");
  }
  if (9 < *(uint *)(param_1 + 0x54)) {
    mono_print("%s\n","Event queue.\n");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\tactics.cpp",0x63a);
    sttng_fatal_error(0,"Event queue.\n",config_error_exit_code());
  }
  if (*(int *)(*(int *)(param_1 + 0x54) * 4 + param_1 + 0x2c) != 0) {
    lists_for_each(*(Menu **)(*(int *)(param_1 + 0x54) * 4 + param_1 + 0x2c),0);
  }
  *(undefined4 *)(*(int *)(param_1 + 0x54) * 4 + param_1 + 0x2c) = 0;
  if (*(int *)(param_1 + 0x54) == 0) {
    mono_print("TACTIC> *ERROR* Event queue stack less than zero! (%s)\n",g_tactic_name);
  }
  else {
    *(int *)(param_1 + 0x54) = *(int *)(param_1 + 0x54) + -1;
  }
  return;
}

/** @brief (inferred [inf]) contains the string "[dec] trivial body: mono_print("TACTIC> *ERROR* Unknown or unimplemented DO comm"
 *  @note DOS VA 0x7e7f0, 31 bytes. */
void tactics_mono_print_wrapper(void)

{
  mono_print("TACTIC> *ERROR* Unknown or unimplemented DO command!\n");
  return;
}

/** @brief (inferred [inf]) contains the string "TACTIC> Set Bearing\\n"
 *  @note DOS VA 0x7e80f, 40 bytes. */
void tactics_tactic_set_bearing(void)

{
  if (g_tactics_enabled != 0) {
    mono_print("TACTIC> Set Bearing\n");
  }
  return;
}

/** @brief (inferred [inf]) contains the string "TACTIC> Oppose\\n"
 *  @note DOS VA 0x7e837, 40 bytes. */
void tactics_tactic_oppose(undefined4 param_1)

{
  if (g_tactics_enabled != 0) {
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
void tactics_tactic_set_speed(TacticSpeedAction *action)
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
  case 0:
    value = action->speed;
    break;
  case 25:
    value = (int)*(float *)(g_tactic_ship + 0x190);
    break;
  case 24:
  case 26:
    value = (int)*(float *)(g_tactic_target + 0x190);
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown subject of speed verb\n");
    break;
  }
  if (negate)
    value = -value;
  switch (action->op) {
  case 10:
    *(float *)(g_tactic_ship + 0x190) = value;
    break;
  case 11:
    *(float *)(g_tactic_ship + 0x190) += value;
    break;
  case 12:
    *(float *)(g_tactic_ship + 0x190) -= value;
    break;
  case 13:
    *(float *)(g_tactic_ship + 0x190) *= value;
    break;
  case 14:
    *(float *)(g_tactic_ship + 0x190) /= value;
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
void tactics_tactic_set_position(TacticPositionAction *action)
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
  ship_position = (float *)(g_tactic_ship + 0x12c);
  if (action->subject < 0)
    negate = 1;
  switch (action->subject > 0 ? action->subject : -action->subject) {
  case 0:
    value = action->value;
    break;
  case 25:
    subject_position = (float *)(g_tactic_ship + 0x12c);
    break;
  case 24:
  case 26:
    subject_position = (float *)(g_tactic_target + 0x12c);
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown subject of position (%d)\n", action->subject);
    break;
  }
  switch (action->axis) {
  case 1:
    if (value == 0.0)
      value = subject_position[0];
    coordinate = ship_position;
    break;
  case 2:
    if (value == 0.0)
      value = subject_position[1];
    coordinate = ship_position + 1;
    break;
  case 3:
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
  case 10:
    *coordinate = value;
    break;
  case 11:
    *coordinate += value;
    break;
  case 12:
    *coordinate -= value;
    break;
  case 13:
    *coordinate *= value;
    break;
  case 14:
    *coordinate /= value;
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown operation for speed\n");
    break;
  }
}

/** Run a tactics waypoint action: turn the ship's waypoint on (+0x1c4) and set or adjust one of its coordinates
 *  (+0x1b8), as tactics_tactic_set_position does for the position.  A target that texture_8ac6f rejects turns the
 *  waypoint off instead.  A waypoint away from every ship asks camera_try_increasing_camera for event 4.
 *  @note DOS VA 0x7ec6f [asm]. */
void tactics_tactic_set_way(TacticPositionAction *action)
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
  *(char *)(g_tactic_ship + 0x1c4) = 1;
  waypoint = (float *)(g_tactic_ship + 0x1b8);
  if (action->subject < 0)
    negate = 1;
  switch (action->subject > 0 ? action->subject : -action->subject) {
  case 0:
    value = action->value;
    break;
  case 25:
    subject_position = (float *)(g_tactic_ship + 0x12c);
    break;
  case 24:
  case 26:
    subject_position = (float *)(g_tactic_target + 0x12c);
    if (texture_8ac6f(g_tactic_target)) {
      *(char *)(g_tactic_ship + 0x1c4) = 0;
      return;
    }
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown subject of way point (%d)\n", action->subject);
    break;
  }
  switch (action->axis) {
  case 1:
    if (value == 0.0)
      value = subject_position[0];
    coordinate = waypoint;
    break;
  case 2:
    if (value == 0.0)
      value = subject_position[1];
    coordinate = waypoint + 1;
    break;
  case 3:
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
  case 10:
    *coordinate = value;
    break;
  case 11:
    *coordinate += value;
    break;
  case 12:
    *coordinate -= value;
    break;
  case 13:
    *coordinate *= value;
    break;
  case 14:
    *coordinate /= value;
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown operation for speed\n");
    break;
  }
  if (!tactics_point_near_ship(waypoint))
    camera_try_increasing_camera(g_tactic_ship, 4, *(unsigned int *)(g_tactic_ship + 0xc8) | 0x2000);
}

/** True when a point lies within twice the radius (+0x2c) of any combat ship.
 *  @note DOS VA 0x7ef26 [asm]; tactics_tactic_set_way tests the new waypoint with it. */
bool tactics_point_near_ship(float *point)
{
  unsigned int count;
  float radius;
  unsigned int i;

  if (point == 0)
    return false;
  count = *(unsigned int *)g_Combat_211380;
  for (i = 0; i < count; i++) {
    radius = *(float *)(*(char **)(i * 4 + (char *)g_Combat_211380 + 0x10) + 0x2c) * 2.0f;
    if (vec_distance((float *)(*(char **)(i * 4 + (char *)g_Combat_211380 + 0x10) + 0x12c), point) < radius)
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
void tactics_tactic_set_orientation(TacticOrientationAction *action)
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
  rates = (float *)(g_tactic_ship + 0x160);
  if (action->subject < 0)
    negate = 1;
  switch (action->subject > 0 ? action->subject : -action->subject) {
  case 0:
    value = action->value;
    break;
  case 25:
    subject_angles = (int *)(g_tactic_ship + 0x150);
    break;
  case 24:
  case 26:
    subject_angles = (int *)(g_tactic_target + 0x150);
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown subject of orientation\n");
    break;
  }
  switch (action->axis) {
  case 11:
    if (value == 0)
      value = subject_angles[0];
    current = (int)rates[0];
    rate = rates;
    break;
  case 12:
    if (value == 0)
      value = subject_angles[1];
    current = (int)rates[1];
    rate = rates + 1;
    break;
  case 13:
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
  case 10:
    current = value;
    break;
  case 11:
    current += value;
    break;
  case 12:
    current -= value;
    break;
  case 13:
    current *= value;
    break;
  case 14:
    current /= value;
    break;
  case 15:
    current >>= value;
    break;
  case 16:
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
void tactics_tactic_set_system(TacticSystemAction *action)
{
  char *units;
  int *field;
  TacticEngineering *engineering;

  if (g_tactic_trace) {
    mono_print("TACTIC> Set System\n");
    mono_print("TACTIC> id       = %d\n", action->id);
    mono_print("TACTIC> type     = %s\n", engineering[action->type]);
    mono_print("TACTIC> relation = %s\n", tactic_relation_names[action->op]);
    mono_print("TACTIC> val      = %d\n", action->value);
  }
  engineering = *(TacticEngineering **)(g_tactic_ship + 0x564);
  if (engineering == 0) {
    mono_print("TACTIC> *ERROR* System not assigned to this entity.\n");
    return;
  }
  units = engineering->units;
  if (action->id > engineering->unit_count || action->id < 0) {
    mono_print("TACTIC> *ERROR* System id exceeds number of units.\n");
    return;
  }
  switch (action->type) {
  case 1:
    field = (int *)(units + action->id * 0x9c + 0x34);
    break;
  case 0:
    field = (int *)(units + action->id * 0x9c + 0x60);
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown system type.\n");
    break;
  }
  switch (action->op) {
  case 10:
    *field = action->value;
    break;
  case 11:
    *field += action->value;
    break;
  case 12:
    *field -= action->value;
    break;
  case 13:
    *field *= action->value;
    break;
  case 14:
    *field /= action->value;
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown operation for system\n");
    break;
  }
}

/** @brief (inferred [inf]) contains the string "[dec] trivial body: mono_print("TACTIC> %s \\n",param_1 + 4)"
 *  @note DOS VA 0x7f4d3, 38 bytes. */
void tactics_mono_print_wrapper_7f4d3(int param_1)

{
  mono_print("TACTIC> %s \n",param_1 + 4);
  return;
}

/** @brief (inferred [inf]) contains the string "TACTIC> MESSAGE \\"%s\\"\\n"
 *  @note DOS VA 0x7f4f9, 70 bytes. */
void tactics_tactic_message(int param_1)

{
  if (g_tactics_enabled != 0) {
    mono_print("TACTIC> MESSAGE \"%s\"\n",param_1 + 4);
  }
  scanner_92bc8(*(undefined4 *)(g_tactics_ship + 0x1c),param_1 + 4);
  return;
}

/** Operands of a tactics acquire action. */
struct TacticAcquireAction {
  int type;                /**< ship type (signed byte at +0x18) to target */
};

/** Run a tactics acquire action: target the first combat ship of the given type that is not already the target.
 *  @note DOS VA 0x7f53f [asm]. */
void tactics_tactic_acquire(TacticAcquireAction *action)
{
  char *ship;
  int i;

  if (g_tactic_trace)
    mono_print("TACTIC> ACQUIRE %d\n", action->type);
  for (i = 0; i < ((TacticCombat *)g_Combat_211380)->ship_count; i++) {
    ship = ((TacticCombat *)g_Combat_211380)->ships[i];
    if (*(signed char *)(ship + 0x18) == action->type && ship != *(char **)(g_tactic_ship + 0x548)) {
      *(char **)(g_tactic_ship + 0x548) = ship;
      break;
    }
  }
}

/** @brief (not yet identified)
 *  @note DOS VA 0x7f5d3, 88 bytes. */
void tactics_7f5d3(int *param_1)

{
  if (*param_1 != 0) {
    fx_7c554(g_tactics_ship);
  }
  else {
    fx_7c5af(g_tactics_ship);
  }
  camera_try_increasing_camera(g_tactics_ship,5,*(uint *)(g_tactics_ship + 200) | 0x10000);
  return;
}

/** @brief (inferred [inf]) contains the string "TACTIC> Set Story\\n"
 *  @note DOS VA 0x7f62b, 40 bytes. */
void tactics_tactic_set_story(void)

{
  if (g_tactics_enabled != 0) {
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
void tactics_tactic_fire(TacticFireAction *action)
{
  if (g_tactic_trace) {
    mono_print("TACTIC> FIRE!\n");
    mono_print("TACTIC> weapon   = %d\n", action->weapon);
  }
  if (*(signed char *)(g_tactic_ship + 0x18) == 2 && ((*(int *)(g_tactic_target + 0x2b) & 8) ? 1 : 0))
    return;
  switch (action->weapon) {
  case 16:
    weapons_engaging_auto_defenses(g_tactic_ship);
    break;
  case 17:
    weapons_target_cloaked_no((int)g_tactic_ship, 0, 0);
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
void tactics_tactic_switch(int script)
{
  int choice;
  TacticSwitch *sw;

  sw = (TacticSwitch *)(*(char **)(script + 0xc) + 0xc);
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
    tactics_tactic_return_address(script);
  *(int *)(script + 0xc) = *(int *)(script + 4) + sw->offsets[choice];
}

/** @brief (inferred [inf]) contains the string "[dec] trivial body: g_tactics_enabled = *param_1"
 *  @note DOS VA 0x7f88c, 27 bytes. */
void tactics_set_dat_210d90(undefined4 *param_1)

{
  g_tactics_enabled = *param_1;
  return;
}

/** Run a BUTTON instruction: for the player's ship only (combat +0xc), add (flag at operand +0xc) or remove a tactics
 *  menu button with the label at operand +0x10; then step to the next instruction.
 *  @note DOS VA 0x7f8a7 [asm]. */
void tactics_tactic_button(int script)
{
  int *operand;
  char *insn;

  insn = *(char **)(script + 0xc);
  if (g_tactic_ship != *(char **)((char *)g_Combat_211380 + 0xc)) {
    *(char **)(script + 0xc) = TACTIC_NEXT(insn);
    return;
  }
  operand = (int *)(*(char **)(script + 0xc) + 0xc);
  if (g_tactic_trace) {
    mono_print("TACTIC> Button\n");
    mono_print("TACTIC> label   = %s\n", (char *)(operand + 4));
    mono_print("TACTIC> offset  = %d\n", operand[2]);
    mono_print("TACTIC> pagenum = %d\n", operand[1]);
  }
  if (operand[3] != 0)
    menu_96eea(operand);
  else
    menu_96f8d(operand);
  *(char **)(script + 0xc) = TACTIC_NEXT(insn);
}

/** @brief (inferred [inf]) contains the string "TACTIC> Menu\\n"
 *  @note DOS VA 0x7f97f, 118 bytes. */
void tactics_tactic_menu(int param_1)

{
  if (g_tactics_enabled != 0) {
    mono_print("TACTIC> Menu\n");
    mono_print("TACTIC> label   = %s\n",param_1 + 0x10);
    mono_print("TACTIC> id      = %d\n",*(undefined4 *)(param_1 + 4));
  }
  if (*(int *)(param_1 + 0xc) != 0) {
    menu_9705a(param_1);
  }
  else {
    menu_970d5(*(undefined4 *)(param_1 + 4));
  }
  return;
}

/** Operands of a tactics ENGAGE action. */
struct TacticEngageAction {
  int mode;                /**< 0 OFF, 1 ON, 2 LOCK, 3 UNLOCK */
};


/** Run a tactics ENGAGE action: track LOCK/UNLOCK and pass the mode to exit_error_unknown_engage.
 *  @note DOS VA 0x7f9f5 [asm]. */
void tactics_tactic_engage(TacticEngageAction *action)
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
void tactics_tactic_branch(int script)
{
  int *operand;

  operand = (int *)(*(char **)(script + 0xc) + 0xc);
  if (g_tactic_trace) {
    mono_print("TACTIC> Branch!\n");
    mono_print("TACTIC> type    = %d\n", operand[0]);
    mono_print("TACTIC> offset  = %d\n", operand[1]);
    mono_print("TACTIC> pagenum = %d\n", operand[2]);
  }
  if (operand[2] == -2) {
    if (*(int *)(script + 0x10) != 0)
      *(int *)(script + 0xc) = *(int *)(script + 0x10);
    else
      mono_print("ERROR: No idle page defined. (%s)", g_tactic_owner);
  } else {
    *(int *)(script + 0xc) = *(int *)(script + 4) + operand[1];
  }
}

/** Run a GOSUB instruction: push the return address and jump to the offset (operand +4) from the script base.
 *  @note DOS VA 0x7fb86 [asm]. */
void tactics_tactic_subroutine(int script)
{
  int *operand;

  tactics_tactic_return_address(script);
  operand = (int *)(*(char **)(script + 0xc) + 0xc);
  if (g_tactic_trace) {
    mono_print("TACTIC> Subroutine!\n");
    mono_print("TACTIC> type    = %d\n", operand[0]);
    mono_print("TACTIC> offset  = %d\n", operand[1]);
    mono_print("TACTIC> pagenum = %d\n", operand[2]);
    mono_print("TACTIC> retval  = %d\n", operand[3]);
  }
  *(int *)(script + 0xc) = *(int *)(script + 4) + operand[1];
}

/** Evaluate a tactics "when fired upon" trigger: the ship's fired-upon flag (bit 0 of the int at +0x28).
 *  @note DOS VA 0x7fc29 [asm]. */
bool tactics_tactic_when_fired(void)
{
  if (g_tactic_trace)
    mono_print("TACTIC> When Fired Upon\n");
  if ((*(int *)(g_tactic_ship + 0x28) & 1) ? 1 : 0)
    return 1;
  return 0;
}

/** The handler for an unknown or unimplemented tactics WHEN trigger: prints an error and is false.
 *  @note DOS VA 0x7fc81 [asm]. */
bool tactics_tactic_when_unknown(void)
{
  mono_print("TACTIC> *ERROR* Unknown or unimplemented WHEN command!\n");
  return false;
}

/** Evaluate a tactics "when story" trigger: never true (only the trace line).
 *  @note DOS VA 0x7fca9 [asm]. */
bool tactics_tactic_when_story(void)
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
bool tactics_tactic_when_system(TacticSystemCondition *condition)
{
  char *units;
  TacticEngineering *engineering;
  int *field;

  if (g_tactic_trace) {
    mono_print("TACTIC> When System\n");
    mono_print("TACTIC> id       = %d\n", condition->id);
    mono_print("TACTIC> type     = %s\n", engineering[condition->type]);
    mono_print("TACTIC> relation = %s\n", tactic_relation_names[condition->relation]);
    mono_print("TACTIC> val      = %d\n", condition->value);
  }
  if (*(TacticEngineering **)(g_tactic_ship + 0x564) == 0)
    mono_print("TACTIC> *ERROR* System not assigned to self entity.\n");
  engineering = *(TacticEngineering **)(g_tactic_ship + 0x564);
  units = engineering->units;
  if (condition->id > engineering->unit_count)
    mono_print("TACTIC> *ERROR* System id exceeds number of units.\n");
  switch (condition->type) {
  case 1:
    field = (int *)(units + condition->id * 0x9c + 0x34);
    break;
  case 0:
    field = (int *)(units + condition->id * 0x9c + 0x60);
    break;
  default:
    mono_print("TACTIC> *ERROR* Unknown system type.\n");
    break;
  }
  switch (condition->relation) {
  case 3:
    return *field == condition->value;
  case 1:
    return *field > condition->value;
  case 2:
    return *field >= condition->value;
  case 4:
    return *field < condition->value;
  case 5:
    return *field <= condition->value;
  case 6:
    return *field != condition->value;
  default:
    mono_print("TACTIC> *ERROR* Unknown operation for system\n");
    break;
  }
  return false;
}
