#ifndef TREK_UVBELIB_H
#define TREK_UVBELIB_H

#if defined(PLATFORM_DOS)
/** SciTech UVBELib(tm)/Lite (May 06 1995), linked from trek/platform/dos/uvbelib.asm (byte-identical extraction of the
 *  original; DOS VA 0xb1bf0-0xb2553).  API as in SciTech's UVBELIB.H of 1994-95: UV_install returns non-zero when it
 *  installed (or found) a VBE 2.0 driver. */
#ifdef __cplusplus
extern "C" {
#endif
int UV_install(const char *driverDir, int ignoreVBE);
void UV_exit(void);
char *UV_getCopyrightStr(void);
char *UV_getMajorVersion(void);
char *UV_getMinorVersion(void);
char *UV_getReleaseDate(void);
#ifdef __cplusplus
}
#endif
#endif

#endif
