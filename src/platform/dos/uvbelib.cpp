/** @file uvbelib.cpp
 *  @brief SciTech UVBELib/Lite 5.1a, reconstructed for DOS/4GW.
 *
 *  The later SNAP src/univbe/uvbelib.c identifies the loader operations.
 *  STTNG.OVL 0xb1bf0–0xb2553 supplies the DOS ABI, driver layout and call order.
 *  @compile optimised
 */

#include "platform.h"
#include "uvbelib.h"

#if defined(PLATFORM_DOS)

#include <i86.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* DPMI 0300h real-mode register image. */
#pragma pack(1)
struct RealModeRegs {
    unsigned long edi, esi, ebp, reserved, ebx, edx, ecx, eax;
    unsigned short flags, es, ds, fs, gs, ip, cs, sp, ss;
};

struct VbeInfo {
    char signature[4];
    short version;
    unsigned long oemString;
    unsigned char rest[502];
};
#pragma pack()

typedef char CheckRealModeRegsSize[sizeof(RealModeRegs) == 50 ? 1 : -1];
typedef char CheckVbeInfoSize[sizeof(VbeInfo) == 512 ? 1 : -1];

struct DosMemory {
    unsigned short selector, segment;
    void __far *pointer() const { return MK_FP(selector, 0); }
};

static DosMemory vbeBuffer;
static unsigned short lowMemorySelector;
static unsigned long oldInt10;
int ___xyz1234___ = 0;                         // SciTech's banner switch [data] 0x168a24

static const char driverSignature[] = "Universal VESA VBE";
static const char releaseMajor[] = "5";
static const char releaseMinor[] = "1a";
static const char releaseDate[] = "May 06 1995";
static const char copyright[] = "Copyright (C) 1993-95 SciTech Software, All Rights Reserved.";

/* Offsets in the packed 5.1a disk image [asm] 0xb20b4. */
enum DriverField {
    VideoCardName = 0x48, DacName = 0x98,
    LiteFlag1 = 0x123, LiteFlag2 = 0x125, LiteFlag3 = 0x127,
    Major = 0x129, Minor = 0x12a,
    DacFlags = 0x15a, TotalMemory = 0x162, Chipset = 0x172,
    MemoryKB = 0x176, RequiresVBE = 0x17e, ResidentSegment = 0x18c,
    Int10Entry = 0x18e, OldInt10 = 0x190, ModeList = 0x194,
    FirstSegmentFixup = 0x864, LastSegmentFixup = 0x8c8
};

static unsigned short &driverWord(unsigned char *driver, unsigned offset)
{
    return *(unsigned short *)(driver + offset);
}

static int simulateInterrupt(unsigned vector, RealModeRegs &realRegs)
{
    union REGS regs = {0};
    struct SREGS segs;
    segread(&segs);
    regs.w.ax = 0x0300;
    regs.h.bl = (unsigned char)vector;
    regs.x.edi = FP_OFF(&realRegs);
    segs.es = FP_SEG(&realRegs);
    int386x(0x31, &regs, &regs, &segs);
    return !regs.x.cflag;
}

static int allocateDosMemory(unsigned size, DosMemory &memory)
{
    union REGS regs = {0};
    regs.w.ax = 0x0100;
    regs.w.bx = (unsigned short)((size + 15) / 16);
    int386(0x31, &regs, &regs);
    if (regs.x.cflag)
        return 0;
    memory.segment = regs.w.ax;
    memory.selector = regs.w.dx;
    return 1;
}

static const void __far *realPointer(unsigned long address)
{
    if (lowMemorySelector == 0) {
        union REGS regs = {0};
        regs.w.ax = 0x0000;                     // allocate a base-zero descriptor
        regs.w.cx = 1;
        int386(0x31, &regs, &regs);
        if (regs.x.cflag)
            return 0;
        lowMemorySelector = regs.w.ax;
        regs.w.ax = 0x0008;
        regs.w.bx = lowMemorySelector;
        regs.w.cx = 0x10;
        regs.w.dx = 0xffff;                    // include the largest segment:offset
        int386(0x31, &regs, &regs);
        if (regs.x.cflag) {
            lowMemorySelector = 0;
            return 0;
        }
    }
    unsigned long linear = (address >> 16) * 16 + (address & 0xffff);
    return MK_FP(lowMemorySelector, linear);
}

static unsigned long getInt10Vector()
{
    RealModeRegs regs = {0};
    regs.eax = 0x3510;
    simulateInterrupt(0x21, regs);
    return ((unsigned long)regs.es << 16) | (regs.ebx & 0xffff);
}

static void setInt10Vector(unsigned long vector)
{
    RealModeRegs regs = {0};
    regs.eax = 0x2510;
    regs.ds = (unsigned short)(vector >> 16);
    regs.edx = vector & 0xffff;
    simulateInterrupt(0x21, regs);
}

/** [asm] 0xb1c2c. Query the VBE controller using a cached DOS buffer. */
static int readVbeInfo(VbeInfo &info)
{
    if (!vbeBuffer.selector && !allocateDosMemory(sizeof(info), vbeBuffer))
        return 0;
    memcpy(info.signature, "VBE2", 4);
    _fmemcpy(vbeBuffer.pointer(), &info, sizeof(info));
    RealModeRegs regs = {0};
    regs.eax = 0x4f00;
    regs.es = vbeBuffer.segment;
    if (!simulateInterrupt(0x10, regs) || (unsigned short)regs.eax != 0x004f)
        return 0;
    _fmemcpy(&info, vbeBuffer.pointer(), sizeof(info));
    return memcmp(info.signature, "VESA", 4) == 0;
}

/** [asm] 0xb1ccc. UniVBE's private 4f0fh query returns its release bytes. */
static const unsigned char *installedUniVbe()
{
    VbeInfo info = {0};
    if (!readVbeInfo(info))
        return 0;
    const void __far *oem = realPointer(info.oemString);
    if (!oem || _fmemcmp(oem, driverSignature, sizeof(driverSignature) - 1))
        return 0;
    RealModeRegs regs = {0};
    regs.eax = 0x4f0f;
    regs.ebx = 0x1234;
    if (!simulateInterrupt(0x10, regs) || (unsigned short)regs.eax != 0x004f)
        return 0;
    const void __far *release = realPointer((regs.edx << 16) | (regs.ebx & 0xffff));
    if (!release)
        return 0;
    static unsigned char installedInfo[0xf2];
    _fmemcpy(installedInfo, release, sizeof(installedInfo));
    return installedInfo;
}

/** [asm] 0xb1e60. A VORTEX BIOS reporting >2.0 is treated as 1.02. */
static int vbeVersion()
{
    VbeInfo info = {0};
    if (!readVbeInfo(info))
        return 0;
    if (info.version > 0x200) {
        const void __far *oem = realPointer(info.oemString);
        if (oem && _fmemcmp(oem, "VORT", 4) == 0)
            return 0x102;
    }
    return info.version;
}

/** [data] The VBE dependency message from 0xb1f48. */
static void fatalNoVbe()
{
    fputs("In order for this program to be able to function correctly with your video\n"
          "card, it requires a VESA VBE SuperVGA BIOS implemenation to be installed.\n"
          "Please install the VESA VBE driver that came with your video card *BEFORE*\n"
          "attempting to run this program again.\n\n"
          "Your VESA driver will be a program called VESA.EXE, VVESA.EXE or something\n"
          "similar and will be located in your video cards driver utilities directories.\n"
          "If you dont have a proper VESA VBE driver, please contact SciTech Software\n"
          "as we may have a suitable TSR for your video card (this TSR is required in\n"
          "*ADDITION* to UniVBE, so that UniVBE can correctly set the video modes).\n", stdout);
    exit(1);
}

/** [asm] 0xb1fc8. Ask the installed handler to set the DAC width. */
static int setDacWidth(unsigned bits)
{
    RealModeRegs regs = {0};
    regs.eax = 0x4f08;
    regs.ebx = bits << 8;
    return simulateInterrupt(0x10, regs) && (unsigned short)regs.eax == 0x004f;
}

/** [asm] 0xb2038. The original leaves DOS allocations to process teardown. */
void UV_exit(void)
{
    if (oldInt10)
        setInt10Vector(oldInt10);
}

/** [asm] 0xb2050. Compact the driver's word list in place. */
static void disableLiteModes(unsigned char *driver, unsigned size)
{
    unsigned short *modes = &driverWord(driver, ModeList);
    unsigned short *out = modes;
    unsigned words = (size - ModeList) / sizeof(*modes);
    for (unsigned i = 0; i < words; ++i) {
        unsigned mode = modes[i];
        if (mode == 0xffff) {
            *out = 0xffff;
            return;
        }
        if ((mode < 0x10d || mode > 0x10f) &&
            (mode < 0x12d || mode > 0x141) &&
            (mode < 0x153 || mode > 0x158))
            *out++ = (unsigned short)mode;
    }
}

static void displayBanner(const unsigned char *driver)
{
    const volatile unsigned long __far *ticks =
        (const volatile unsigned long __far *)realPointer(0x0040006c);
    unsigned long start = ticks ? *ticks : 0;
    printf("UVBELib(tm)/Lite  - Universal VESA BIOS Extension Linkable Library\n");
    printf("                    Release %s.%s (%s)\n\n",
           releaseMajor, releaseMinor, releaseDate);
    printf("%s\n\n", copyright);
    printf("Video Card: %s\n", driver + VideoCardName);
    printf("RAM DAC:    %s\n\n", driver + DacName);
    if (ticks)
        while ((unsigned long)(*ticks - start) < 35) {}
}

/** [asm] 0xb20b4. Install univbe.drv from a DOS directory prefix. */
int UV_install(const char *driverDir, int ignoreVBE)
{
    if (!ignoreVBE && vbeVersion() >= 0x200)
        return 0;

    char filename[144];
    if (strlen(driverDir) > sizeof(filename) - sizeof("univbe.drv"))
        return 0;
    strcpy(filename, driverDir);
    strcat(filename, "univbe.drv");
    FILE *file = fopen(filename, "rb");
    if (!file)
        return 0;

    long size = -1;
    if (fseek(file, 0, SEEK_END) == 0) {
        size = ftell(file);
        fseek(file, 0, SEEK_SET);           /* rewind(): not in the original runtime (the game links no rewind module) */
    }
    if (size < LastSegmentFixup + 2 || size > 0xffff0L) {
        fclose(file);
        printf("UVBLib: %s is not a valid UniVBE driver file!\n", filename);
        exit(1);
    }
    unsigned char *driver = (unsigned char *)malloc(size + 16);
    if (!driver) {
        fclose(file);
        fputs("UVBLib: Not enough memory to update configuration!\n", stdout);
        exit(1);
    }
    unsigned readSize = fread(driver, 1, size, file);
    fclose(file);
    if (readSize != (unsigned)size ||
        memcmp(driver, driverSignature, sizeof(driverSignature) - 1)) {
        printf("UVBLib: %s is not a valid UniVBE driver file!\n", filename);
        exit(1);
    }
    if (driver[Major] < releaseMajor[0] ||
        (driver[Major] == releaseMajor[0] && driver[Minor] < releaseMinor[0])) {
        fputs("UVBLib: Attempt to use older driver file version!\n", stdout);
        exit(1);
    }
    if (driverWord(driver, Chipset) == 0xffff) {
        fputs("Please run UVCONFIG.EXE to configure the UNIVBE.DRV driver.\n", stdout);
        exit(1);
    }
    if (driverWord(driver, Chipset) == 0x1c) {
        free(driver);
        return 0;
    }
    const unsigned char *installed = installedUniVbe();
    if (installed && (installed[0xe1] > driver[Major] ||
        (installed[0xe1] == driver[Major] && installed[0xe2] >= driver[Minor]))) {
        free(driver);
        return 0;
    }
    if (driverWord(driver, RequiresVBE) && !vbeVersion())
        fatalNoVbe();

    DosMemory resident;
    if (!allocateDosMemory(size, resident)) {
        fputs("UVBLib: Unable to allocate real mode memory!\n", stdout);
        exit(1);
    }
    oldInt10 = getInt10Vector();
    memcpy(driver + OldInt10, &oldInt10, sizeof(oldInt10));
    driverWord(driver, TotalMemory) = driverWord(driver, MemoryKB) / 64;
    driverWord(driver, ResidentSegment) = resident.segment;
    driverWord(driver, 0x158) = resident.segment;
    driverWord(driver, 0x160) = resident.segment;
    for (unsigned offset = FirstSegmentFixup; offset <= LastSegmentFixup; offset += 4) {
        if (offset <= 0x894 || offset >= 0x8b4)
            driverWord(driver, offset) = resident.segment;
    }
    _fmemcpy(resident.pointer(), driver, size);

    if (___xyz1234___ != 0x4321)
        displayBanner(driver);
    /* 5.1a edits the temporary copy here, after its only upload. */
    driverWord(driver, LiteFlag1) = 1;
    driverWord(driver, LiteFlag2) = 1;
    driverWord(driver, LiteFlag3) = 1;
    disableLiteModes(driver, size);

    setInt10Vector(((unsigned long)resident.segment << 16) | driverWord(driver, Int10Entry));
    if (setDacWidth(6)) {
        unsigned short __far *flags = (unsigned short __far *)MK_FP(resident.selector, DacFlags);
        *flags = driverWord(driver, DacFlags) | 1;
    }
    free(driver);
    return 1;
}

#endif
