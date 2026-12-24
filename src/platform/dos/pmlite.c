/** @file pmlite.c
 *  @brief SciTech PM/Lite 2.1: protected mode helpers (selectors, DOS memory and real mode interrupts) for the VBE and the mouse code.
 *  @cflags -onatx -5s -s
 *  @compiler watcom10a
 *
 *  DOS VA 0xc1fd0-0xc2831: SciTech's PMLITE.C of March 1995 (freely redistributable source) for DOS/4GW, compiled with Watcom C
 *  10.0a.  Its assembly half is _pmlite.asm.  SciTech declared the four small DPMI_ helpers static; here they are visible so that they
 *  can be checked against the binary.  MS-DOS target only. */
#define DOS4GW
#include <stdlib.h>
#include <string.h>
#include "scitech/pmode.h"
#define BIOS_VIDEO_MODE 0x49            /* BIOS data area: the current video mode, */
#define BIOS_COLOR_TEXT 0x3             /* 80 x 25 in colour */
#define BIOS_MONO_TEXT 0x7              /* 80 x 25 on a monochrome card */

#pragma pack(1)

#define PM_INT_STUB_BYTES 11

unsigned g_pm_bios_selector;
long g_pm_color_text_selector;
long g_pm_mono_text_selector;
long g_pm_graphics_selector;
unsigned g_pm_real_memory_selector;
unsigned char g_pm_int_stub_code[PM_INT_STUB_BYTES] = {0, 0, 0, 0, 0xfb, 0x2e, 0xff, 0x1e, 0, 0, 0xcf};     /* sti; call far cs:[0]; iret, after the address to call */
unsigned g_pm_int_stub_selector;
unsigned g_pm_int_stub_offset;
unsigned g_pm_int_stub_real_segment;
unsigned g_pm_int_stub_real_offset;

void *crt_memset(void *to, int value, unsigned bytes);

/** @brief Returns a selector of the BIOS data area (segment 0x40). */
unsigned cdecl PM_getBIOSSelector(void)
{
    if (!g_pm_bios_selector)
        g_pm_bios_selector = PM_createSelector(0x400,0xFFFF);
    return g_pm_bios_selector;
}

/** @brief Returns a selector of the video memory of the current mode (colour text, mono text or graphics). */
unsigned cdecl PM_getVGASelector(void)
{
    switch (PM_getByte(PM_getBIOSSelector(),BIOS_VIDEO_MODE)) {
        case BIOS_COLOR_TEXT:
            return PM_getVGAColorTextSelector();
        case BIOS_MONO_TEXT:
            return PM_getVGAMonoTextSelector();
        default:
            return PM_getVGAGraphSelector();
        }
}

/** @brief Returns a selector of 0xb8000. */
unsigned cdecl PM_getVGAColorTextSelector(void)
{
    if (!g_pm_color_text_selector)
        g_pm_color_text_selector = PM_createSelector(0xB8000L,0xFFFF);
    return g_pm_color_text_selector;
}

/** @brief Returns a selector of 0xb0000. */
unsigned cdecl PM_getVGAMonoTextSelector(void)
{
    if (!g_pm_mono_text_selector)
        g_pm_mono_text_selector = PM_createSelector(0xB0000L,0xFFFF);
    return g_pm_mono_text_selector;
}

/** @brief Returns a selector of 0xa0000. */
unsigned cdecl PM_getVGAGraphSelector(void)
{
    if (!g_pm_graphics_selector)
        g_pm_graphics_selector = PM_createSelector(0xA0000L,0xFFFF);
    return g_pm_graphics_selector;
}

/** @brief Issues a protected mode interrupt with the current segment registers. */
int cdecl PM_int386(int intno, PMREGS *in, PMREGS *out)
{
    PMSREGS sregs;
    PM_segread(&sregs);
    return PM_int386x(intno,in,out,&sregs);
}

/** @brief Reads a real mode interrupt vector through DOS (INT 21h, 35h). */
void cdecl _PM_getRMvect(int intno, long *realisr)
{
    RMREGS regs;
    RMSREGS sregs;

    PM_saveDS();
    regs.h.ah = 0x35;
    regs.h.al = intno;
    PM_int86x(0x21, &regs, &regs, &sregs);
    *realisr = ((long)sregs.es << 16) | regs.x.bx;
}

/** @brief Sets a real mode interrupt vector through DOS (INT 21h, 25h). */
void cdecl _PM_setRMvect(int intno, long realisr)
{
    RMREGS regs;
    RMSREGS sregs;

    PM_saveDS();
    regs.h.ah = 0x25;
    regs.h.al = intno;
    sregs.ds = (int)(realisr >> 16);
    regs.x.dx = (int)(realisr & 0xFFFF);
    PM_int86x(0x21, &regs, &regs, &sregs);
}

/** @brief Maps physical memory into the linear address space.  @return 0 when DPMI refuses */
long DPMI_mapPhysicalToLinear(long physAddr,long limit)
{
    PMREGS  r;

    r.x.ax = 0x800;                 /* DPMI map physical to linear */
    r.x.bx = physAddr >> 16;
    r.x.cx = physAddr & 0xFFFF;
    r.x.si = limit >> 16;
    r.x.di = limit & 0xFFFF;
    PM_int386(0x31, &r, &r);
    if (r.x.cflag)
        return 0;
    return (r.x.bx << 16) + r.x.cx;
}

/** @brief Sets the linear base of a selector. */
int DPMI_setSelectorBase(int sel,long linAddr)
{
    PMREGS  r;

    r.x.ax = 7;                     /* DPMI set selector base address */
    r.x.bx = sel;
    r.x.cx = linAddr >> 16;
    r.x.dx = linAddr & 0xFFFF;
    PM_int386(0x31, &r, &r);
    if (r.x.cflag)
        return 0;
    return 1;
}

/** @brief Reads the linear base of a selector. */
long DPMI_getSelectorBase(int sel)
{
    PMREGS  r;

    r.x.ax = 6;                     /* DPMI get selector base address */
    r.x.bx = sel;
    PM_int386(0x31, &r, &r);
    return (r.x.cx << 16) + r.x.dx;
}

/** @brief Sets the limit of a selector. */
int DPMI_setSelectorLimit(int sel,long limit)
{
    PMREGS  r;

    r.x.ax = 8;                     /* DPMI set selector limit */
    r.x.bx = sel;
    r.x.cx = limit >> 16;
    r.x.dx = limit & 0xFFFF;
    PM_int386(0x31, &r, &r);
    if (r.x.cflag)
        return 0;
    return 1;
}

/** @brief Maps physical memory and returns a near pointer to it: the data selector is opened to 4 GB for that. */
void * DPMI_mapPhysicalAddr(long base,long limit)
{
    PMSREGS sregs;
    long  linAddr;

    /* Map the memory to a linear address */
    if ((linAddr = DPMI_mapPhysicalToLinear(base,limit)) == 0)
        return NULL;

    /* Now expand the default DS selector to 4Gb so we can access it */
    PM_segread(&sregs);
    if (!DPMI_setSelectorLimit(sregs.ds,0xFFFFFFFF))
        return NULL;

    /* Now return the base address of the memory into the default DS */
    return linAddr - DPMI_getSelectorBase(sregs.ds);
}

/** @brief Allocates a selector for a physical address.  @return 0 on failure */
unsigned DPMI_createSelector(unsigned long base,unsigned long limit)
{
    unsigned sel;
    PMREGS  r;

    /* Allocate 1 descriptor */
    r.x.ax = 0;
    r.x.cx = 1;
    PM_int386(0x31, &r, &r);
    if (r.x.cflag) return 0;
    sel = r.x.ax;

    if (base > 0x100000L) {
        /* Set the descriptor access rights (for a 32 bit page granular
         * segment).
 */
        r.x.ax = 9;
        r.x.bx = sel;
        r.x.cx = 0x8092;
        PM_int386(0x31, &r, &r);

        /* Map physical memory above 1Mb */
        if ((base = DPMI_mapPhysicalToLinear(base,limit)) == 0)
            return 0;
        }

    if (!DPMI_setSelectorBase(sel,base))
        return 0;
    if (!DPMI_setSelectorLimit(sel,limit))
        return 0;
    return sel;
}

/** @brief Frees a selector. */
void DPMI_freeSelector(unsigned sel)
{
    PMREGS r;

    r.x.ax = 1;
    r.x.bx = sel;
    PM_int386(0x31, &r, &r);
}

/* Some DOS extender implementations do not directly support calling a
 * real mode procedure from protected mode. However we can simulate what
 * we need temporarily hooking the INT 2Fh vector with a small real mode
 * stub that will call our real mode code for us.
 */

/** @brief Calls a real mode procedure, by hooking INT 2Fh with a stub that calls it. */
void cdecl PM_callRealMode(unsigned seg,unsigned off, RMREGS *in,
    RMSREGS *sregs)
{
    unsigned  psel,poff;
    unsigned  oldSeg,oldOff;

    if (!g_pm_int_stub_selector) {
        /* Allocate and copy the memory block only once */
        PM_allocRealSeg(PM_INT_STUB_BYTES, &g_pm_int_stub_selector, &g_pm_int_stub_offset,
            &g_pm_int_stub_real_segment, &g_pm_int_stub_real_offset);
        PM_memcpyfn(g_pm_int_stub_selector,g_pm_int_stub_offset,g_pm_int_stub_code,PM_INT_STUB_BYTES);
        }
    PM_setWord(g_pm_int_stub_selector,g_pm_int_stub_offset,off);  /* Plug in address to call */
    PM_setWord(g_pm_int_stub_selector,g_pm_int_stub_offset+2,seg);
    PM_mapRealPointer(&psel,&poff,0,0x2F * 4);
    oldOff = PM_getWord(psel,poff);  /* Save old handler address */
    oldSeg = PM_getWord(psel,poff+2);
    PM_setWord(psel,poff,g_pm_int_stub_real_offset+4);  /* Hook 2F handler */
    PM_setWord(psel,poff+2,g_pm_int_stub_real_segment);
    PM_int86x(0x2F, in, in, sregs);  /* Call real mode code */
    PM_setWord(psel,poff,oldOff);  /* Restore old handler */
    PM_setWord(psel,poff+2,oldSeg);
}

/** @brief Returns a near pointer to physical memory; below 1 MB DOS/4GW already maps it. */
void * cdecl PM_mapPhysicalAddr(long base,long limit)
{
    if ((unsigned)base > 0x100000)
        return DPMI_mapPhysicalAddr(base,limit);
    return (void*)base;
}

/** @brief Turns a real mode segment:offset into a selector and offset over the first megabyte. */
void cdecl PM_mapRealPointer(unsigned *sel,unsigned *off,unsigned r_seg,
    unsigned r_off)
{
    if (!g_pm_real_memory_selector)
        g_pm_real_memory_selector = PM_createSelector(0, 0xFFFFF);
    *sel = g_pm_real_memory_selector;
    *off = MK_PHYS(r_seg,r_off);
}

/** @brief Allocates DOS memory.  @return 0 on failure */
int cdecl PM_allocRealSeg(unsigned size, unsigned *sel,unsigned *off,
    unsigned *r_seg, unsigned *r_off)
{
    PMREGS  r;

    r.x.ax = 0x100;  /* DPMI allocate DOS memory */
    r.x.bx = (size + 0xF) >> 4;  /* number of paragraphs */
    PM_int386(0x31, &r, &r);
    if (r.x.cflag) return NULL;  /* DPMI call failed */

    *sel = r.x.dx;  /* Protected mode selector */
    *off = 0;
    *r_seg = r.x.ax;  /* Real mode segment */
    *r_off = 0;
    return 1;
}

/** @brief Frees DOS memory. */
void cdecl PM_freeRealSeg(unsigned sel,unsigned off)
{
    PMREGS r;

    r.x.ax = 0x101;  /* DPMI free DOS memory */
    r.x.dx = sel;  /* DX := selector from 0x100 */
    off = off;
    PM_int386(0x31, &r, &r);
}

typedef struct {
    long edi;
    long esi;
    long ebp;
    long reserved;
    long ebx;
    long edx;
    long ecx;
    long eax;
    short flags;
    short es,ds,fs,gs,ip,cs,sp,ss;
    } _RMREGS;

#define IN(reg)     rmregs.e##reg = in->x.reg
#define OUT(reg)    out->x.reg = rmregs.e##reg

/** @brief Issues a real mode interrupt through DPMI. */
int cdecl PM_int86(int intno, RMREGS *in, RMREGS *out)
{
    _RMREGS rmregs;
    PMREGS r;
    PMSREGS sr;

    crt_memset(&rmregs, 0, sizeof(rmregs));
    IN(ax); IN(bx); IN(cx); IN(dx); IN(si); IN(di);

    PM_segread(&sr);
    r.x.ax = 0x300;  /* DPMI issue real interrupt */
    r.h.bl = intno;
    r.h.bh = 0;
    r.x.cx = 0;
    sr.es = sr.ds;
    r.e.edi = (unsigned)&rmregs;
    PM_int386x(0x31, &r, &r, &sr);  /* Issue the interrupt */

    OUT(ax); OUT(bx); OUT(cx); OUT(dx); OUT(si); OUT(di);
    out->x.cflag = rmregs.flags & 0x1;
    return out->x.ax;
}

/** @brief Issues a real mode interrupt through DPMI, with segment registers. */
int cdecl PM_int86x(int intno, RMREGS *in, RMREGS *out,
    RMSREGS *sregs)
{
    _RMREGS rmregs;
    PMREGS r;
    PMSREGS sr;

    crt_memset(&rmregs, 0, sizeof(rmregs));
    IN(ax); IN(bx); IN(cx); IN(dx); IN(si); IN(di);
    rmregs.es = sregs->es;
    rmregs.ds = sregs->ds;

    PM_segread(&sr);
    r.x.ax = 0x300;  /* DPMI issue real interrupt */
    r.h.bl = intno;
    r.h.bh = 0;
    r.x.cx = 0;
    sr.es = sr.ds;
    r.e.edi = (unsigned)&rmregs;
    PM_int386x(0x31, &r, &r, &sr);  /* Issue the interrupt */

    OUT(ax); OUT(bx); OUT(cx); OUT(dx); OUT(si); OUT(di);
    sregs->es = rmregs.es;
    sregs->cs = rmregs.cs;
    sregs->ss = rmregs.ss;
    sregs->ds = rmregs.ds;
    out->x.cflag = rmregs.flags & 0x1;
    return out->x.ax;
}

/** @brief Allocates a selector for a physical address. */
unsigned cdecl PM_createSelector(unsigned long base,unsigned long limit)
{ return DPMI_createSelector(base,limit); }

/** @brief Frees a selector. */
void cdecl PM_freeSelector(unsigned sel)
{ DPMI_freeSelector(sel); }
