#ifndef TREK_UVBELIB_H
#define TREK_UVBELIB_H

/** @file uvbelib.h
 *  @brief SciTech UVBELib/Lite 5.1a (platform/dos/uvbelib.c): the part of the API the game uses.  MS-DOS target only. */
#if defined(PLATFORM_DOS) || !defined(__cplusplus)
#ifdef __cplusplus
extern "C" {
#endif
int   __cdecl UV_install(const char *driverDir, int ignoreVBE);
void  __cdecl UV_exit(void);
char *__cdecl UV_getCopyrightStr(void);
char *__cdecl UV_getMajorVersion(void);
char *__cdecl UV_getMinorVersion(void);
char *__cdecl UV_getReleaseDate(void);
#ifdef __cplusplus
}
#endif
#endif

#endif
