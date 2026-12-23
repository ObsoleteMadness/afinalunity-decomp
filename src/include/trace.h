/** @file trace.h
 *  @brief Debug trace output of the original game.
 *
 *  The DOS build prints trace lines to the mono debug monitor with `mono_print` (0x27eac, "Diff added.\n" and the like).  The Mac build
 *  compiles the same call sites to a stub that takes no arguments (TrekGame.ppc 0x96d7d), so traces are a build-time platform
 *  choice, not game logic.  `trace` is that platform call: DOS and SDL map it to `mono_print`, the Mac drops it.
 *  [dec] seen in object_diff_chain_add: DOS `mono_print("Diff added.\n")` is `menu_find_heading_by_id()` on Mac. */
#ifndef TREK_TRACE_H
#define TREK_TRACE_H
#if !defined(PLATFORM_MAC)
extern "C" void mono_print(const char *fmt, ...);
#define trace mono_print
#else
inline void trace(const char *, ...) {}
#endif
#endif
