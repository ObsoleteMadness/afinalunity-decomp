/** @file compat.h
 *  @brief Read ahead of every file of the Windows builds (Watcom's -fi): the runtime functions that must do something else under Windows.
 *
 *  Compiler and memory layout are those of the MS-DOS build, so there is little to do. */
#ifndef TREK_WIN_COMPAT_H
#define TREK_WIN_COMPAT_H
#if defined(PLATFORM_WIN)
#define delay trek_delay
#define sleep trek_sleep
#define getch trek_getch
#define exit  trek_exit
#define inp   trek_inp
#define outp  trek_outp
#define main  trek_main
#define printf trek_printf              /* there is no console; Windows 3.1 would put the text on the screen */
#define puts  trek_puts
#define open  trek_open                 /* the game's files may lie in an image of the CD (crt.cpp) */
#define read  trek_read
#define lseek trek_lseek
#define close trek_close
#define stat(path, info) trek_stat(path, info)
#define _dos_findfirst trek_findfirst
#define _dos_findnext  trek_findnext
#if defined(__WINDOWS_386__)            /* its runtime reads and writes wrongly from 32 KB on (crt.cpp) */
#define write trek_write
#define fread trek_fread
#define fwrite trek_fwrite
#endif
#ifdef __cplusplus
extern "C" {
#endif
/** The game's clock.  Its waiting loops do nothing but look at it, and there is no interrupt: looking at it keeps everything going. */
int *clock_now(void);
#define g_game_clock (*clock_now())
void trek_exit(int code);
#ifdef __cplusplus
}
#endif
#endif
#endif
