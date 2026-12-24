/** @file uvbelib.c
 *  @brief SciTech UVBELib/Lite 5.1a: installs the UniVBE driver (UNIVBE.DRV) as the VESA BIOS while the game runs.
 *  @cflags -onatx -5s -s
 *  @compiler watcom10a
 *
 *  DOS VA 0xb1bf0-0xb2553, reconstructed from the binary; the function names are those of SciTech's later uvbelib.c.  Watcom C 10.0a.
 *  MS-DOS target only. */
#define DOS4GW
#include <stdio.h>
#include <string.h>
#include "scitech/pmode.h"
#include "uvbelib.h"
enum LowResolutionMode {
    VBE_320x200_RGB555 = 0x10d, VBE_320x200_RGB565 = 0x10e, VBE_320x200_RGB888 = 0x10f,
    /* UniVBE's own modes; the names of the 256-colour ones are from RealTech's _VESA.H */
    UV_320x200 = 0x153, UV_320x240, UV_320x400, UV_360x200, UV_360x240, UV_360x400,
    /* and those in more colours: no header we have gives their sizes */
    UV_LOW_12D = 0x12d,
    UV_LOW_12E, UV_LOW_12F, UV_LOW_130, UV_LOW_131, UV_LOW_132, UV_LOW_133, UV_LOW_134,
    UV_LOW_135, UV_LOW_136, UV_LOW_137, UV_LOW_138, UV_LOW_139, UV_LOW_13A, UV_LOW_13B,
    UV_LOW_13C, UV_LOW_13D, UV_LOW_13E, UV_LOW_13F, UV_LOW_140, UV_LOW_141
};

#pragma pack(1)

#define VBE_VIDEO_INT        0x10
#define VBE_GET_INFO         0x4f00
#define VBE_SET_DAC_WIDTH    0x4f08
#define VBE_UNIVBE_INFO      0x4f0f     /* UniVBE's own call: where its header is */
#define VBE_UNIVBE_MAGIC     0x1234
#define VBE_SUCCESS          0x004f
#define VBE_VERSION_1_2      0x102
#define VBE_VERSION_2_0      0x200
#define VBE_VORTEX           0x54524f56L    /* "VORT" */

#define UV_SIGNATURE         "Universal VESA VBE"
#define UV_SIGNATURE_BYTES   18
#define UV_DRIVER_FILE       "univbe.drv"
#define UV_NOT_CONFIGURED    0xffff
#define UV_NO_DRIVER_NEEDED  0x1c       /* a chipset whose own BIOS is used [inf] */
#define UV_NO_BANNER         0x4321
#define UV_BANNER_TICKS      35         /* 2 seconds */
#define UV_LAST_MODE         0xffff
#define BIOS_TICKS           0x6c       /* the 18.2 Hz counter in the BIOS data area */

/** The start of what VBE function 0 returns. */
typedef struct {
    char           signature[4];
    short          version;
    unsigned long  oemString;           /* segment:offset */
    char           rest[502];
} VbeInfo;

/** The start of a resident UniVBE, as far as its release. */
typedef struct {
    char           text[0xe1];
    unsigned char  major;
    unsigned char  minor;
    char           rest[0xf2 - 0xe3];
} UniVbeHeader;

/** UNIVBE.DRV, which is also the image that becomes resident in DOS memory. */
typedef struct {
    char           signature[0x48];
    char           videoCard[0x50];
    char           ramDac[0x123 - 0x98];
    short          lite1;               /* set to 1 in the copy that is thrown away [asm] */
    short          lite2;
    short          lite3;
    unsigned char  major;
    unsigned char  minor;
    char           untouched_after_minor[0x158 - 0x12b];   /**< +0x12b */
    unsigned short segment1;            /* the image's own real mode segment, wherever its code needs it */
    unsigned short dacFlags;
    char           untouched_after_dacFlags[4];   /**< +0x15c */
    unsigned short segment2;
    unsigned short memoryBlocks;        /* video memory in units of 64 KB */
    char           untouched_after_memoryBlocks[0x172 - 0x164];   /**< +0x164 */
    unsigned short chipset;
    char           untouched_after_chipset[2];   /**< +0x174 */
    unsigned short memoryKB;
    char           untouched_after_memoryKB[0x17e - 0x178];   /**< +0x178 */
    unsigned short needsVBE;            /* the driver only extends the card's own VBE */
    char           untouched_after_needsVBE[0x18c - 0x180];   /**< +0x180 */
    unsigned short segment3;
    unsigned short int10Entry;
    long           oldInt10;
    unsigned short modes[(0x864 - 0x194) / 2];
    struct { unsigned short segment, offset; } pointers1[13];
    char           untouched_after_pointers1[0x8b4 - 0x898];   /**< +0x898 */
    struct { unsigned short segment, offset; } pointers2[6];
} UniVbeDriver;

unsigned g_uv_driver_selector;
unsigned g_uv_driver_offset;
unsigned g_uv_driver_real_segment;
unsigned g_uv_driver_real_offset;
long     g_uv_old_int10;
int      g_uv_bios_check_key;
unsigned g_uv_vbe_buffer_selector;
unsigned g_uv_vbe_buffer_offset;
unsigned g_uv_vbe_buffer_segment;
unsigned g_uv_vbe_buffer_real_offset;
UniVbeHeader g_uv_installed_header;
char    *g_uv_copyright = "Copyright (C) 1993-95 SciTech Software, All Rights Reserved.";
char    *g_uv_major_version = "5";
char    *g_uv_minor_version = "1a";
char    *g_uv_release_date = "May 06 1995";

long  crt_ftell(FILE *file);
int   crt_fseek(FILE *file, long offset, int from);
FILE *crt_fopen(const char *name, const char *mode);
int   crt_fread(void *to, int size, int count, FILE *file);
int   crt_fclose(FILE *file);
int   crt_printf(const char *format, ...);
int   crt_sprintf(char *to, const char *format, ...);
void  crt_exit(int code);
void *crt_malloc(unsigned bytes);
void  crt_plib_free(void *block);
char *crt_strncpy(char *to, const char *from, unsigned count);
int   crt_strncmp(const char *a, const char *b, unsigned count);
char *crt_strrchr(const char *text, int c);

/** @brief Returns the length of an open file. */
long fileSize(FILE *file)
{
    long size, position;

    position = crt_ftell(file);
    crt_fseek(file, 0, SEEK_END);
    size = crt_ftell(file);
    crt_fseek(file, position, SEEK_SET);
    return size;
}

/** @brief Calls the VBE with a buffer, through DOS memory that is allocated once. */
void CallVBE(RMREGS *regs, void *buffer, int size)
{
    RMSREGS sregs;

    if (!g_uv_vbe_buffer_segment)
        PM_allocRealSeg(sizeof(VbeInfo), &g_uv_vbe_buffer_selector, &g_uv_vbe_buffer_offset,
            &g_uv_vbe_buffer_segment, &g_uv_vbe_buffer_real_offset);
    sregs.es = g_uv_vbe_buffer_segment;
    regs->x.di = g_uv_vbe_buffer_real_offset;
    PM_memcpyfn(g_uv_vbe_buffer_selector, g_uv_vbe_buffer_offset, buffer, size);
    PM_int86x(VBE_VIDEO_INT, regs, regs, &sregs);
    PM_memcpynf(buffer, g_uv_vbe_buffer_selector, g_uv_vbe_buffer_offset, size);
}

/** @brief Looks for a UniVBE that is already resident.  @return its header, or NULL */
UniVbeHeader *UVisInstalled(void)
{
    unsigned sel, off;
    RMREGS   regs;
    char     oem[0x50];
    VbeInfo  info;

    regs.x.ax = VBE_GET_INFO;
    crt_strncpy(info.signature, "VBE2", 4);
    CallVBE(&regs, &info, sizeof(info));
    if (regs.x.ax != VBE_SUCCESS)
        return NULL;
    if (crt_strncmp(info.signature, "VESA", 4) != 0)
        return NULL;
    PM_mapRealPointer(&sel, &off, info.oemString >> 16, info.oemString & 0xffff);
    PM_memcpynf(oem, sel, off, sizeof(oem));
    if (crt_strncmp(oem, UV_SIGNATURE, UV_SIGNATURE_BYTES) != 0)
        return NULL;
    regs.x.ax = VBE_UNIVBE_INFO;
    regs.x.bx = VBE_UNIVBE_MAGIC;
    PM_int86(VBE_VIDEO_INT, &regs, &regs);
    if (regs.x.ax != VBE_SUCCESS)
        return NULL;
    PM_mapRealPointer(&sel, &off, regs.x.dx, regs.x.bx);
    PM_memcpynf(&g_uv_installed_header, sel, off, sizeof(g_uv_installed_header));
    return &g_uv_installed_header;
}

/** @brief Returns the version of the VBE, 0 without one.  A Boca Vortex reports its BIOS version (2.2) but is a VBE 1.2. */
int VBEdetectInt(void)
{
    unsigned sel, off;
    RMREGS   regs;
    VbeInfo  info;

    regs.x.ax = VBE_GET_INFO;
    crt_strncpy(info.signature, "VBE2", 4);
    CallVBE(&regs, &info, sizeof(info));
    if (regs.x.ax != VBE_SUCCESS)
        return 0;
    if (crt_strncmp(info.signature, "VESA", 4) != 0)
        return 0;
    if (info.version > VBE_VERSION_2_0) {
        PM_mapRealPointer(&sel, &off, info.oemString >> 16, info.oemString & 0xffff);
        if (PM_getLong(sel, off) == VBE_VORTEX)
            info.version = VBE_VERSION_1_2;
    }
    return info.version;
}

/** @brief Tells the player to install the card's own VBE driver, and ends the program. */
void FATAL_noVBE(void)
{
    crt_printf("In order for this program to be able to function correctly with your video\n");
    crt_printf("card, it requires a VESA VBE SuperVGA BIOS implemenation to be installed.\n");
    crt_printf("Please install the VESA VBE driver that came with your video card *BEFORE*\n");
    crt_printf("attempting to run this program again.\n\n");
    crt_printf("Your VESA driver will be a program called VESA.EXE, VVESA.EXE or something\n");
    crt_printf("similar and will be located in your video cards driver utilities directories.\n");
    crt_printf("If you dont have a proper VESA VBE driver, please contact SciTech Software\n");
    crt_printf("as we may have a suitable TSR for your video card (this TSR is required in\n");
    crt_printf("*ADDITION* to UniVBE, so that UniVBE can correctly set the video modes).\n");
    crt_exit(1);
}

/** @brief Sets the bits per colour of the palette.  @return non-zero when the card could */
int UVsetDACWidth(int width)
{
    RMREGS regs;

    regs.x.ax = VBE_SET_DAC_WIDTH;
    regs.h.bl = 0;
    regs.h.bh = width;
    PM_int86(VBE_VIDEO_INT, &regs, &regs);
    return regs.x.ax == VBE_SUCCESS;
}

/** @brief Copies the folder of a path, with its last backslash. */
void cdecl UV_getDirectory(const char *path, char *directory)
{
    int length;

    length = crt_strrchr(path, '\\') + 1 - path;
    crt_strncpy(directory, path, length);
    directory[length] = 0;
}

/** @brief Removes the driver: the old video interrupt comes back. */
void cdecl UV_exit(void)
{
    if (g_uv_old_int10)
        _PM_setRMvect(VBE_VIDEO_INT, g_uv_old_int10);
}

/** @brief Takes the low resolution modes out of the driver's list. */
void disableLowResModes(UniVbeDriver *driver)
{
    unsigned short *mode, *next;

    mode = driver->modes;
    while (*mode != UV_LAST_MODE) {
        switch (*mode) {
            default:
                mode++;
                break;
            case VBE_320x200_RGB555: case VBE_320x200_RGB565: case VBE_320x200_RGB888:
            case UV_LOW_12D: case UV_LOW_12E: case UV_LOW_12F: case UV_LOW_130: case UV_LOW_131: case UV_LOW_132: case UV_LOW_133:
            case UV_LOW_134: case UV_LOW_135: case UV_LOW_136: case UV_LOW_137: case UV_LOW_138: case UV_LOW_139: case UV_LOW_13A:
            case UV_LOW_13B: case UV_LOW_13C: case UV_LOW_13D: case UV_LOW_13E: case UV_LOW_13F: case UV_LOW_140: case UV_LOW_141:
            case UV_320x200: case UV_320x240: case UV_320x400: case UV_360x200: case UV_360x240: case UV_360x400:
                for (next = mode; next[1] != UV_LAST_MODE; next++)
                    next[0] = next[1];
                *next = UV_LAST_MODE;
                break;
        }
    }
}

/** @brief Installs UNIVBE.DRV unless something as good is there.
 *  @param driverDir its folder, with the last backslash
 *  @param ignoreVBE install it even when the card has a VBE 2.0 of its own
 *  @return 1 when it was installed, 0 when it was not needed or not found */
int cdecl UV_install(const char *driverDir, int ignoreVBE)
{
    unsigned short biosSel;
    char           name[0x90];
    long           size;
    unsigned long  start;
    void          *image;
    FILE          *file;
    UniVbeDriver  *driver;
    UniVbeHeader  *installed;

    if (!ignoreVBE && VBEdetectInt() >= VBE_VERSION_2_0)
        goto notInstalled;
    strcpy(name, driverDir);
    strcat(name, UV_DRIVER_FILE);
    if ((file = crt_fopen(name, "rb")) == NULL)
        return 0;
    size = fileSize(file);
    if ((image = crt_malloc(size + 0x10)) == NULL) {
        crt_printf("UVBLib: Not enough memory to update configuration!\n");
        crt_exit(1);
    }
    crt_fread(image, 1, size, file);
    driver = image;
    crt_fclose(file);
    if (crt_strncmp(image, UV_SIGNATURE, UV_SIGNATURE_BYTES) != 0) {
        crt_printf("UVBLib: %s is not a valid UniVBE driver file!\n", name);
        crt_exit(1);
    }
    crt_sprintf(name, "%s.%s", UV_getMajorVersion(), UV_getMinorVersion());
    UV_getMajorVersion();
    if (driver->major < *UV_getMajorVersion() ||
            (driver->major == *UV_getMajorVersion() && driver->minor < *UV_getMinorVersion())) {
        crt_printf("UVBLib: Attempt to use older driver file version!\n");
        crt_exit(1);
    }
    if (driver->chipset == UV_NOT_CONFIGURED) {
        crt_printf("Please run UVCONFIG.EXE to configure the UNIVBE.DRV driver.\n");
        crt_exit(1);
    }
    if (driver->chipset == UV_NO_DRIVER_NEEDED)
        goto notNeeded;
    if ((installed = UVisInstalled()) != NULL) {
        if (installed->major > driver->major ||
                (installed->major == driver->major && installed->minor >= driver->minor))
            goto notNeeded;
    }
    if (driver->needsVBE) {
        if (!VBEdetectInt())
            FATAL_noVBE();
    }
    if (!PM_allocRealSeg(size, &g_uv_driver_selector, &g_uv_driver_offset,
            &g_uv_driver_real_segment, &g_uv_driver_real_offset)) {
        crt_printf("UVBLib: Unable to allocate real mode memory!\n");
        crt_exit(1);
    }
    _PM_getRMvect(VBE_VIDEO_INT, &g_uv_old_int10);
    driver->oldInt10 = g_uv_old_int10;
    driver->memoryBlocks = driver->memoryKB / 64;
    driver->segment3 = g_uv_driver_real_segment;
    driver->segment1 = g_uv_driver_real_segment;
    driver->segment2 = g_uv_driver_real_segment;
    driver->pointers1[0].segment = g_uv_driver_real_segment;
    driver->pointers1[1].segment = g_uv_driver_real_segment;
    driver->pointers1[2].segment = g_uv_driver_real_segment;
    driver->pointers1[3].segment = g_uv_driver_real_segment;
    driver->pointers1[4].segment = g_uv_driver_real_segment;
    driver->pointers1[5].segment = g_uv_driver_real_segment;
    driver->pointers1[6].segment = g_uv_driver_real_segment;
    driver->pointers1[7].segment = g_uv_driver_real_segment;
    driver->pointers1[8].segment = g_uv_driver_real_segment;
    driver->pointers1[9].segment = g_uv_driver_real_segment;
    driver->pointers1[10].segment = g_uv_driver_real_segment;
    driver->pointers1[11].segment = g_uv_driver_real_segment;
    driver->pointers1[12].segment = g_uv_driver_real_segment;
    driver->pointers2[0].segment = g_uv_driver_real_segment;
    driver->pointers2[1].segment = g_uv_driver_real_segment;
    driver->pointers2[2].segment = g_uv_driver_real_segment;
    driver->pointers2[3].segment = g_uv_driver_real_segment;
    driver->pointers2[4].segment = g_uv_driver_real_segment;
    driver->pointers2[5].segment = g_uv_driver_real_segment;
    PM_memcpyfn(g_uv_driver_selector, g_uv_driver_offset, driver, size);
    if (g_uv_bios_check_key != UV_NO_BANNER) {
        biosSel = PM_getBIOSSelector();
        start = PM_getLong(biosSel, BIOS_TICKS);
        crt_printf("UVBELib(tm)/Lite  - Universal VESA BIOS Extension Linkable Library\n");
        crt_printf("                    Release %s.%s (%s)\n\n",
            UV_getMajorVersion(), UV_getMinorVersion(), UV_getReleaseDate());
        crt_printf("%s\n", UV_getCopyrightStr());
        crt_printf("\n");
        crt_printf("Video Card: %s\n", driver->videoCard);
        crt_printf("RAM DAC:    %s\n\n", driver->ramDac);
        while (PM_getLong(biosSel, BIOS_TICKS) - start < UV_BANNER_TICKS)
            ;
    }
    driver->lite1 = 1;
    driver->lite2 = 1;
    driver->lite3 = 1;
    disableLowResModes(driver);
    _PM_setRMvect(VBE_VIDEO_INT, ((long)g_uv_driver_real_segment << 16) | driver->int10Entry);
    if (UVsetDACWidth(6))
        PM_setWord(g_uv_driver_selector, g_uv_driver_offset + ((char *)&driver->dacFlags - (char *)driver),
            driver->dacFlags | 1);
    crt_plib_free(image);
    return 1;

notNeeded:
    crt_plib_free(image);
notInstalled:
    return 0;
}

/** @brief Returns SciTech's copyright line. */
char * cdecl UV_getCopyrightStr(void)
{
    return g_uv_copyright;
}

/** @brief Returns the major version, "5". */
char * cdecl UV_getMajorVersion(void)
{
    return g_uv_major_version;
}

/** @brief Returns the minor version, "1a". */
char * cdecl UV_getMinorVersion(void)
{
    return g_uv_minor_version;
}

/** @brief Returns the release date, "May 06 1995". */
char * cdecl UV_getReleaseDate(void)
{
    return g_uv_release_date;
}
