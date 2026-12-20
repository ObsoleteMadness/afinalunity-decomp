#ifndef TREK_UVBELIB_H
#define TREK_UVBELIB_H

#if defined(PLATFORM_DOS)
/* UVBELib/Lite 5.1a DOS ABI. UV_install returns 1 when it installs the driver. */
int UV_install(const char *driverDir, int ignoreVBE);
void UV_exit(void);
#endif

#endif
