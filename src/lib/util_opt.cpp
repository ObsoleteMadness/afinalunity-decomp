/** @file util_opt.cpp
 *  @brief Optimised heap diagnostics, C++ allocation operators, and tracked string duplication.
 *  @note [asm] DOS STTNG.OVL 0x2774c..0x27a53.
 */

#pragma inline_depth(0)

#define NOPROTO_mem_alloc
#define NOPROTO_mem_check
#define NOPROTO_dbgmenu_tools_memory_usage
#define NOPROTO_util_heap_check_stub
#define NOPROTO_util_heap_print_header
#define NOPROTO_dbgmenu_tools_memory_sanity_check
#define NOPROTO_dbgmenu_tools_memory_avail
#define NOPROTO_util_check_heap_block
#define NOPROTO_dbgmenu_tools_memory_dump

#include "platform.h"
#include "types.h"
#include <string.h>
#ifdef PLATFORM_DOS
#include <i86.h>
#endif
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"

/** Current memory usage (debug menu). Unrelated to util: the dbgmenu_tools_* memory debug-menu code sits in this module. [asm] Was Ghidra DAT_0020fa50 (DOS 0x20fa50). */
#define g_mem_current (DAT_0020fa50)

/** Minimum memory usage seen. [asm] Was Ghidra DAT_0020fa54 (DOS 0x20fa54). */
#define g_mem_minimum (DAT_0020fa54)

/** Maximum memory usage seen. [asm] Was Ghidra DAT_0020fa58 (DOS 0x20fa58). */
#define g_mem_maximum (DAT_0020fa58)

/** DPMI get-free-memory record, field 0: largest available block in bytes (record also passed in ES:EDI). [asm] Was Ghidra DAT_0020fa1c (DOS 0x20fa1c). */
#define g_dpmi_largest_free_block (DAT_0020fa1c)

/** DPMI record: maximum unlocked page allocation. [asm] Was Ghidra DAT_0020fa20 (DOS 0x20fa20). */
#define g_dpmi_max_unlocked_pages (DAT_0020fa20)

/** DPMI record: pages that can be allocated and locked. [asm] Was Ghidra DAT_0020fa24 (DOS 0x20fa24). */
#define g_dpmi_max_locked_pages (DAT_0020fa24)

/** DPMI record: total linear address space (pages). [asm] Was Ghidra DAT_0020fa28 (DOS 0x20fa28). */
#define g_dpmi_linear_space_total (DAT_0020fa28)

/** DPMI record: number of free pages available. [asm] Was Ghidra DAT_0020fa2c (DOS 0x20fa2c). */
#define g_dpmi_free_pages (DAT_0020fa2c)

/** DPMI record: physical pages not in use. [asm] Was Ghidra DAT_0020fa30 (DOS 0x20fa30). */
#define g_dpmi_physical_unused (DAT_0020fa30)

/** DPMI record: total physical pages managed by the host. [asm] Was Ghidra DAT_0020fa34 (DOS 0x20fa34). */
#define g_dpmi_physical_total (DAT_0020fa34)

/** DPMI record: free linear address space (pages). [asm] Was Ghidra DAT_0020fa38 (DOS 0x20fa38). */
#define g_dpmi_free_linear_pages (DAT_0020fa38)

/** DPMI record: size of the paging file partition (pages). [asm] Was Ghidra DAT_0020fa3c (DOS 0x20fa3c). */
#define g_dpmi_swap_pages (DAT_0020fa3c)

extern "C" {
void *crt_malloc(size_t bytes);
void crt_plib_free(void *ptr);
}

void dbgmenu_tools_memory_usage(void);
void util_heap_check_stub(void);
void util_heap_print_header(void);
void dbgmenu_tools_memory_sanity_check(void);
int mono_set_attribute(int attr);
int dbgmenu_tools_memory_avail(void);
void util_check_heap_block(unsigned int block_index, int block_ptr);
int mem_check(void);

/** Tracked heap allocation record linked from g_mem_alloc_list (DOS 0x20fa4c). */
struct MemAllocBlock {
  MemAllocBlock *next;   /**< +0x00 next tracked allocation in list */
  unsigned int pad_04;   /**< +0x04 */
  char tag[20];          /**< +0x08 caller allocation tag / source label */
  int size;              /**< +0x1c requested payload size in bytes */
  void *payload;         /**< +0x20 pointer returned to caller */
};

extern MemAllocBlock *DAT_0020fa4c;
/** Head of the tracked allocation list (MemAllocBlock) used by the debug memory report. Unrelated to util: debug-menu memory tracking. [inf] Was Ghidra DAT_0020fa4c (DOS 0x20fa4c). */
#define g_mem_alloc_list DAT_0020fa4c

/** @brief Release-build stub for heap sanity check; always reports OK (1).
 *  @note [asm] DOS VA 0x276e4, 6 bytes. */
int mem_check(void)
{
  return 1;
}

/** @brief Allocate zero-initialized heap memory (release build ignores debug tag/file/line args).
 *  @note [asm] DOS VA 0x276ec, 40 bytes. */
void *mem_alloc(size_t size, const char *tag, const char *file, int line)
{
  void *block = crt_malloc(size);
  if (block != 0) {
    memset(block, 0, size);
  }
  return block;
}

/** @brief Free a tracked heap allocation after pumping sound state.
 *  @note [asm] DOS VA 0x27714, 24 bytes. */
undefined1 mem_free(undefined4 ptr, undefined4 file, undefined4 line)
{
  sounds_service();
  crt_plib_free((void *)ptr);
  return 1;
}

/** @brief Look up an allocation pointer in the tracked allocation list and return its byte size, or -1.
 *  @note [asm] DOS VA 0x2772c, 39 bytes. */
int mem_block_size(void *payload)
{
  MemAllocBlock *block = g_mem_alloc_list;
  for (; block != 0; block = block->next) {
    if (payload == block->payload) {
      return block->size;
    }
  }
  return -1;
}

/** @brief Disabled memory dump command in the release build.
 *  @note [asm] DOS VA 0x2774c, 1 byte. */
void dbgmenu_tools_memory_dump(void)
{
}

/** @brief Print current, minimum, and maximum tracked heap usage to the monochrome monitor.
 *  @note [asm] DOS VA 0x27754, 63 bytes. */
void dbgmenu_tools_memory_usage(void)
{
  mono_print("Current memory usage:  %ld\n", g_mem_current);
  mono_print("Minimum memory usage:  %ld\n", g_mem_minimum);
  mono_print("Maximum memory usage:  %ld\n", g_mem_maximum);
}

/** @brief Query DPMI free memory information (INT 31h AX=0500h) and log statistics to mono output.
 *  @note [asm] DOS VA 0x27794, 272 bytes. */
int dbgmenu_tools_memory_avail(void)
{
#ifdef PLATFORM_DOS
  REGS regs;
  SREGS sregs;

  regs.x.eax = 0x500;
  memset(&sregs, 0, sizeof(sregs));
  sregs.es = FP_SEG((void __far *)&g_dpmi_largest_free_block);
  regs.x.edi = FP_OFF(&g_dpmi_largest_free_block);
  int386x(0x31, &regs, &regs, &sregs);
#endif
  mono_print("Largest available block (in bytes):     %lu\n", g_dpmi_largest_free_block);
  mono_print("Maximum unlocked page allocation:       %lu\n", g_dpmi_max_unlocked_pages);
  mono_print("Pages that can be allocated and locked: %lu\n", g_dpmi_max_locked_pages);
  mono_print("Total linear address space:             %lu\n", g_dpmi_linear_space_total);
  mono_print("Number of free pages available:         %lu\n", g_dpmi_free_pages);
  mono_print("Number of physical pages not in use:    %lu\n", g_dpmi_physical_unused);
  mono_print("Total physical pages managed by host:   %lu\n", g_dpmi_physical_total);
  mono_print("Free linear address space (pages):      %lu\n", g_dpmi_free_linear_pages);
  mono_print("Size of paging/file partition (pages):  %lu\n", g_dpmi_swap_pages);
  return g_dpmi_max_unlocked_pages << 2;
}

/** @brief No-op heap debug hook in release builds.
 *  @note [asm] DOS VA 0x278a4, 1 byte. */
void util_heap_check_stub(void)
{
}

/** @brief Print the column banner for the debug heap block listing on the monochrome monitor.
 *  @note [asm] DOS VA 0x278a8, 34 bytes. */
void util_heap_print_header(void)
{
  mono_set_attribute(0x7f);
  mono_print("\n    BLOCK    LOCATION        SIZE          TIME     COOKIES     NAME      \n");
  mono_set_attribute(7);
}

enum {
  HEAP_GUARD_HEAD   = 0x44414548, /**< 'HEAD' (little-endian) */
  HEAP_GUARD_TAIL   = 0x4c494154, /**< 'TAIL' (little-endian) */
  MONO_ATTR_ALERT   = 0x87,       /**< blinking white on mono monitor */
  MONO_ATTR_NORMAL  = 7,          /**< normal mono text attribute */
  DEFAULT_PAGE_ROWS = 0x17        /**< 23 lines when no mono window is open */
};

/** @brief Validate HEAD and TAIL guard dwords of a tracked heap block and paginate mono output.
 *  @note [asm] DOS VA 0x278cc, 217 bytes. */
void util_check_heap_block(unsigned int block_index, int block_ptr)
{
  int *tail_guard = (int *)(block_ptr + 0x34 + *(int *)(block_ptr + 0x1c));
  if (*(int *)(block_ptr + 0x24) == HEAP_GUARD_HEAD &&
      *(int *)(block_ptr + 0x28) == HEAP_GUARD_HEAD &&
      *(int *)(block_ptr + 0x2c) == HEAP_GUARD_HEAD &&
      *(int *)(block_ptr + 0x30) == HEAP_GUARD_HEAD &&
      *tail_guard == HEAP_GUARD_TAIL) {
    mono_print("PASSED    ");
  } else {
    mono_set_attribute(MONO_ATTR_ALERT);
    mono_print("FAILED    ");
    mono_set_attribute(MONO_ATTR_NORMAL);
  }
  mono_print("%s \n", (char *)(block_ptr + 8));
  if (g_mono_print_window != 0) {
    if (block_index % (unsigned int)(*(int *)(g_mono_print_window + 0xc) - 2) == 0) {
      mono_set_attribute(MONO_ATTR_ALERT);
      mono_print("Press any key to continue!");
      util_heap_print_header();
    }
  } else if (block_index % DEFAULT_PAGE_ROWS == 0) {
    mono_set_attribute(MONO_ATTR_ALERT);
    mono_print("Press any key to continue!");
    util_heap_print_header();
  }
}

/** @brief Disabled heap sanity check command in the release build.
 *  @note [asm] DOS VA 0x279a4, 1 byte. */
void dbgmenu_tools_memory_sanity_check(void)
{
}

/** @brief Allocate zero-initialized memory for scalar C++ `new(__FILE__, __LINE__)`.
 *  @note [asm] DOS VA 0x279a8, 40 bytes. */
void *util_alloc_zeroed(size_t bytes, undefined4 file, undefined4 line)
{
  void *ptr = crt_malloc(bytes);
  if (ptr != 0) {
    memset(ptr, 0, bytes);
  }
  return ptr;
}

/** @brief Free memory for C++ `operator delete`.
 *  @note [asm] DOS VA 0x279d0, 14 bytes. */
void util_free(Menu *ptr)
{
  crt_plib_free(ptr);
}

/** @brief Allocate zero-initialized memory for array C++ `new[](__FILE__, __LINE__)`.
 *  @note [asm] DOS VA 0x279e0, 40 bytes. */
void *util_alloc_zeroed_b(size_t bytes, undefined4 file, undefined4 line)
{
  void *ptr = crt_malloc(bytes);
  if (ptr != 0) {
    memset(ptr, 0, bytes);
  }
  return ptr;
}

/** @brief Duplicate a NUL-terminated string into a newly allocated tracked heap block.
 *  @note [asm] DOS VA 0x27a08, 75 bytes. */
char *util_strdup(char *str)
{
  size_t len = strlen(str);
  char *copy = (char *)mem_alloc(len + 1, "strdup", "_STR_", 0);
  strcpy(copy, str);
  return copy;
}

