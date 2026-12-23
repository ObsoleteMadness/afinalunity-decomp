/** @file fvflock.c
 *  @brief FVF movie library, the DPMI and display-chipset part: locking the codec in memory, and choosing the SVGA bank switch.
 *  @compiler watcom95
 *  @cflags -5s -od -d1 -s
 *
 *  DOS VA 0xb2e51-0xb379a: one C translation unit of the FVF library, built with Watcom C 9.5 (`wcc386 -5s -od -d1 -s`), not the
 *  game's Watcom 10.0a.  Evidence [asm]: the jump table of svga_select_bank_switch sits 4-aligned relative to 0xb2e51, so this
 *  object starts at dpmi_lock_region; 10.0a codegen differs (see docs/engine/fvf-codec.md *Compiler*).  MS-DOS target only:
 *  DPMI int 31h 0600h/0601h (lock/unlock), 0100h/0101h (DOS memory) and 0300h (real-mode int 10h 4F01h).  The SDL target has
 *  nothing to lock and no banks.  The codec's buffers are locked separately, by FvdInit (trek/lib/fvf.c) through dpmi_lock_regions.
 *  The bank-switch routines are hand-written (platform/dos/fvfcodec.asm, 0xe8190-0xe83ec), with the classic chipset list
 *  (ET3000 ... Ibm Xga).  The FVF player calls svga_select_bank_switch when the codec settings name no routine of their own;
 *  the game passes its VESA routine, so on a VESA machine only case 7 matters. */

#include <string.h>
#include <i86.h>
#include "fvd_codec.h"
#include "vesa_vbe.h"
enum BankGranularity {                   /* how finely a video card can move its 64K window */
    GRANULARITY_1K = 1, GRANULARITY_2K = 2, GRANULARITY_4K = 4, GRANULARITY_8K = 8, GRANULARITY_16K = 16,
    GRANULARITY_32K = 32, GRANULARITY_64K = 64
};

/** Display chipset ids (svga_select_bank_switch). */
enum SvgaChipset {
    SVGA_UNKNOWN = 0, SVGA_ET3000 = 1, SVGA_PARADISE = 2, SVGA_VIDEO7 = 3, SVGA_ATI = 4, SVGA_ET4000 = 5, SVGA_TRIDENT = 6, SVGA_VESA = 7,
    SVGA_CIRRUS = 8, SVGA_OAK = 9, SVGA_S3 = 10, SVGA_QVISION = 11, SVGA_AHEAD = 12, SVGA_WEITEK = 13, SVGA_ADVANCE_LOGIC = 14, SVGA_NCR = 15,
    SVGA_XGA = 16, SVGA_ATI_B = 17, SVGA_CIRRUS_B = 18, SVGA_S3_B = 19
};
/** Bits of a VESA mode's window attributes. */
enum { VESA_WIN_EXISTS = 1, VESA_WIN_READABLE = 2, VESA_WIN_WRITEABLE = 4 };


extern short g_fvf_locked;                  /**< DOS 0x168a50: nonzero while the codec is locked */
extern unsigned char g_fvd_luma_row_skip[];      /**< DOS 0x16d25c: codec data (output state, 0x400 bytes locked) */
extern unsigned char g_fvd_luma_blocks_wide[];      /**< DOS 0x17139d: codec data (bank plan and blitter tables) */
extern unsigned char g_fvf_luma_offsets[];  /**< DOS 0x177180: block id -> luma offset */
extern unsigned char g_fvf_block_table[];   /**< DOS 0x17cf40: block lookup table */

void fvd_update_palette();                      /**< DOS 0xe3870 */
short fvd_make_color_lookup_table();       /**< DOS 0xe38a0 */
void fvd_display_frame();                      /**< DOS 0xe4130 */
short fvd_decode_frame();               /**< DOS 0xe5740 */

/** The high and low words of a 32-bit value, as the original computes them (`xor ax,ax; shr eax,16` for the high word). */
#define HIWORD32(x) (((unsigned long)(x) & 0xffff0000UL) >> 16)
#define LOWORD32(x) ((unsigned long)(x) & 0xffffUL)

/** @brief DPMI 0600h: lock `size` bytes at linear address `addr`.
 *  @return 1 on success, 0 when DPMI refused (carry set)
 *  @note DOS VA 0xb2e51, 128 bytes [asm]. */
short dpmi_lock_region(void *addr, unsigned long size)
{
    struct { unsigned long linear, unused[2]; } v;   /* 12 bytes at [ebp-0x10]: the original frame [asm: sub esp,0x2c] */
    union REGS r;

    v.linear = 0;
    v.linear = addr;
    r.x.edi = LOWORD32(size);
    r.x.esi = HIWORD32(size);
    r.x.ecx = LOWORD32(v.linear);
    r.x.ebx = HIWORD32(v.linear);
    r.x.eax = 0x600;
    int386(0x31, &r, &r);
    if (r.x.cflag != 0)
        return 0;
    return 1;
}

/** @brief DPMI 0601h: unlock a region locked by dpmi_lock_region.
 *  @note DOS VA 0xb2ed1, 128 bytes [asm].  Same code as dpmi_lock_region except that the original keeps the -d2 return slot at
 *  [ebp-0xc] (8 more bytes of locals above it): not reproduced yet, the only byte difference. */
int dpmi_unlock_region(void *addr, unsigned long size)
{
    struct { unsigned long linear, unused[2]; } v;   /* as in dpmi_lock_region */
    union REGS r;

    v.linear = 0;
    v.linear = addr;
    r.x.edi = LOWORD32(size);
    r.x.esi = HIWORD32(size);
    r.x.ecx = LOWORD32(v.linear);
    r.x.ebx = HIWORD32(v.linear);
    r.x.eax = 0x601;
    int386(0x31, &r, &r);
    if (r.x.cflag != 0)
        return 0;
    return 1;
}

/** @brief Locks the codec once: the C frame decoder, the DAC writer, the inverse-palette builder, the presenter, the block decoder
 *  (sizes rounded up to whole KB) and its four tables.
 *  @return 1, or 0 when a lock fails (the regions locked before it stay locked)
 *  @note DOS VA 0xb2f51, 367 bytes [asm]. */
short fvf_lock_memory(void)
{
    if (!g_fvf_locked) {
        if (!dpmi_lock_region(FvdProcessVideoFrame, 0x400)) return 0;
        if (!dpmi_lock_region(fvd_update_palette, 0x400)) return 0;
        if (!dpmi_lock_region(fvd_make_color_lookup_table, 0xc00)) return 0;
        if (!dpmi_lock_region(fvd_display_frame, 0x1800)) return 0;
        if (!dpmi_lock_region(fvd_decode_frame, 0x2c00)) return 0;
        if (!dpmi_lock_region(g_fvd_luma_row_skip, 0x400)) return 0;
        if (!dpmi_lock_region(g_fvd_luma_blocks_wide, 0x400)) return 0;
        if (!dpmi_lock_region(g_fvf_luma_offsets, 0x400)) return 0;
        if (!dpmi_lock_region(g_fvf_block_table, 0x400)) return 0;
        g_fvf_locked = 1;
    }
    return 1;
}

/** @brief Undoes fvf_lock_memory.
 *  @return 1, or 0 when it was not locked or an unlock fails
 *  @note DOS VA 0xb30c0, 363 bytes [asm]. */
short fvf_unlock_memory(void)
{
    if (!g_fvf_locked)
        return 0;
    g_fvf_locked = 0;
    if (!dpmi_unlock_region(FvdProcessVideoFrame, 0x400)) return 0;
    if (!dpmi_unlock_region(fvd_update_palette, 0x400)) return 0;
    if (!dpmi_unlock_region(fvd_make_color_lookup_table, 0xc00)) return 0;
    if (!dpmi_unlock_region(fvd_display_frame, 0x1800)) return 0;
    if (!dpmi_unlock_region(fvd_decode_frame, 0x2c00)) return 0;
    if (!dpmi_unlock_region(g_fvd_luma_row_skip, 0x400)) return 0;
    if (!dpmi_unlock_region(g_fvd_luma_blocks_wide, 0x400)) return 0;
    if (!dpmi_unlock_region(g_fvf_luma_offsets, 0x400)) return 0;
    if (!dpmi_unlock_region(g_fvf_block_table, 0x400)) return 0;
    return 1;
}

/** @brief Returns 1.  No caller and no reference anywhere in the binary [asm]: dead code that the original kept in this file.
 *  @note DOS VA 0xb322b, 29 bytes [asm]. */
int fvflock_unused_return_one(void)
{
    return 1;
}

#pragma pack(1)
/** DPMI 0300h real-mode register structure (0x32 bytes). */
typedef struct {
    unsigned long edi, esi, ebp, reserved, ebx, edx, ecx, eax;
    unsigned short flags, es, ds, fs, gs, ip, cs, sp, ss;
} DpmiRealRegs;
#pragma pack()

extern char *g_svga_chipset_name;           /**< DOS 0x21170c: name of the selected chipset */
extern void *g_svga_bank_fn;                /**< DOS 0x211708: the selected bank-switch routine */
extern short g_svga_bank_step;              /**< DOS 0x168a4e: chipset bank step (8 for 4K-granular chipsets) [inf] */
extern short g_svga_second_window_step;            /**< DOS 0x168a4c: second-window bank step [inf] */
extern short g_vesa_no_winfunc;             /**< DOS 0x186970: nonzero: the mode has no window function, svga_bank_vesa uses int 10h */
extern unsigned long g_vesa_winfunc;        /**< DOS 0x18692c: the mode's real-mode window function (far pointer) */
/** The part of the VBE mode information block that is copied. */
#define VBE_COPIED_BYTES 0x6d
extern VBE_modeInfo g_vesa_mode_info;        /**< DOS 0x211742: the mode info vesa_get_mode_info copied out */
extern DpmiRealRegs g_vesa_rm_regs;         /**< DOS 0x211710: real-mode registers of the 4F01h call */
extern unsigned long g_vesa_dos_buffer;     /**< DOS 0x211704: linear address of the DOS buffer the BIOS fills */
extern unsigned char g_vesa_win_a_usable;   /**< DOS 0x186973: 3 when window A is readable and writable or present, else 0 */
extern unsigned char g_vesa_win_b_usable;   /**< DOS 0x186974: same for window B */
extern unsigned char g_vesa_gran_shift;     /**< DOS 0x186975: 64 KB / granularity as a shift (64 KB 0 ... 1 KB 6) */

short vesa_get_mode_info(unsigned short mode);

/* platform/dos/fvfcodec.asm */
void svga_bank_weitek(void);
void svga_bank_paradise(void);
void svga_bank_ati(void);
void svga_bank_trident(void);
void svga_bank_ncr(void);
void svga_bank_video7(void);
void svga_bank_tseng(void);
void svga_bank_s3(void);
void svga_bank_ahead(void);
void svga_bank_advance(void);
void svga_bank_oak(void);
void svga_bank_qvision(void);
void svga_bank_vesa(void);

/** @brief The bank-switch routine for a chipset id; also records it and the chipset's name.
 *  @param chipset 1 ET3000, 2 Paradise, 3 Video 7, 4/17 ATI VGA Wonder, 5 ET4000, 6 Trident, 7 VESA, 8/18 Cirrus Logic, 9 Oak, 10/19 S3,
 *         11 Compaq Qvision, 12 Ahead, 13 Weitek, 14 Advance Logic, 15 NCR, 16 IBM XGA (no routine)
 *  @return the routine, or 0 (no chipset, XGA, or a VESA mode 101h the BIOS does not support)
 *  @note DOS VA 0xb3248, 707 bytes [asm].  An id above 19 records whatever the routine variable held (the original does not set it).
 *  Case 9 sets 0x168a4e twice and never 0x168a4c [asm b3433/b343c]: kept as the original has it. */
void *svga_select_bank_switch(unsigned short chipset)
{
    void *fn;

    if (!chipset)
        return 0;
    switch (chipset) {
    case SVGA_UNKNOWN:
        fn = 0;
        g_svga_chipset_name = "Unknown";
        break;
    case SVGA_ET3000:
        fn = svga_bank_tseng;
        g_svga_chipset_name = "ET3000";
        break;
    case SVGA_PARADISE:
        fn = svga_bank_paradise;
        g_svga_chipset_name = "Paradise";
        break;
    case SVGA_VIDEO7:
        fn = svga_bank_video7;
        g_svga_chipset_name = "Video 7";
        break;
    case SVGA_ATI:
    case SVGA_ATI_B:
        fn = svga_bank_ati;
        g_svga_chipset_name = "VGA Wonder";
        break;
    case SVGA_ET4000:
        fn = svga_bank_tseng;
        g_svga_chipset_name = "ET4000";
        break;
    case SVGA_TRIDENT:
        g_svga_bank_step = 8;
        g_svga_second_window_step = 8;
        fn = svga_bank_trident;
        g_svga_chipset_name = "TRIDENT";
        break;
    case SVGA_VESA:
        fn = svga_bank_vesa;
        g_svga_bank_fn = fn;
        if (vesa_get_mode_info(0x101) != 0x4f)
            return 0;
        g_vesa_no_winfunc = 0;
        if (g_vesa_mode_info.WinFuncPtr == 0)
            g_vesa_no_winfunc = 1;
        else
            g_vesa_winfunc = g_vesa_mode_info.WinFuncPtr;
        _fmemcpy((void __far *)&g_vesa_winfunc, (void __far *)&g_vesa_mode_info.WinFuncPtr, sizeof(g_vesa_winfunc));
        g_svga_chipset_name = "Vesa";
        break;
    case SVGA_CIRRUS:
    case SVGA_CIRRUS_B:
        g_svga_bank_step = 1;
        g_svga_second_window_step = 1;
        fn = svga_bank_paradise;
        g_svga_chipset_name = "Cirrus Logic";
        break;
    case SVGA_OAK:
        g_svga_bank_step = 8;
        g_svga_bank_step = 8;
        fn = svga_bank_oak;
        g_svga_chipset_name = "Oak";
        break;
    case SVGA_S3:
    case SVGA_S3_B:
        fn = svga_bank_s3;
        g_svga_chipset_name = "S3 Chipset";
        break;
    case SVGA_QVISION:
        fn = svga_bank_qvision;
        g_svga_chipset_name = "Qvision";
        break;
    case SVGA_AHEAD:
        fn = svga_bank_ahead;
        g_svga_chipset_name = "Ahead";
        break;
    case SVGA_WEITEK:
        g_svga_bank_step = 1;
        g_svga_second_window_step = 0;
        fn = svga_bank_weitek;
        g_svga_chipset_name = "Weitek";
        break;
    case SVGA_ADVANCE_LOGIC:
        fn = svga_bank_advance;
        g_svga_chipset_name = "Advance";
        break;
    case SVGA_NCR:
        fn = svga_bank_ncr;
        g_svga_chipset_name = "Ncr";
        break;
    case SVGA_XGA:
        fn = 0;
        g_svga_chipset_name = "Ibm Xga";
        break;
    }
    g_svga_bank_fn = fn;
    return fn;
}

/** @brief Read the VBE mode information of a mode (4F01h) and derive what the VESA bank switch needs.
 *  Allocates a 4 KB DOS buffer (DPMI 0100h), calls int 10h 4F01h through DPMI 0300h, copies the 0x6d-byte block to g_vesa_mode_info
 *  and frees the buffer (0101h).  Then g_vesa_gran_shift = log2(64 / granularity), and window A/B usable = 3 for attributes 3, 5 or 7.
 *  @param mode VBE mode number (the codec asks for 101h, 640x480x256)
 *  @return the VBE status in AX: 0x004f when the call is supported and succeeded
 *  @note DOS VA 0xb350b [asm].  The original stores the granularity's low byte into g_vesa_gran_shift and overwrites it with 0 at once
 *  [asm b364c-b3656]; the attribute switches have no `break`, so cases 3 and 5 store 2 and 1 before falling through to 3 [asm b3731-b373f]. */
short vesa_get_mode_info(unsigned short mode)
{
    union REGS r;
    struct SREGS s;
    unsigned long spare[2];
    int intno;
    unsigned short seg;
    short status;
    unsigned short sel;

    intno = 0x31;
    memset(&s, 0, sizeof(s));
    r.w.ax = 0x100;
    r.w.bx = 0x100;
    ((int (*)())int386x)(intno, &r, &r, &s);
    seg = r.w.ax;
    sel = r.w.dx;
    g_vesa_dos_buffer = r.w.ax << 4;
    memset(&g_vesa_rm_regs, 0, sizeof(g_vesa_rm_regs));
    g_vesa_rm_regs.eax = 0x4f01;
    g_vesa_rm_regs.es = seg;
    g_vesa_rm_regs.ecx = mode;
    g_vesa_rm_regs.edi = 0;
    g_vesa_rm_regs.edx = 0;
    r.w.ax = 0x300;
    r.h.bl = 0x10;
    r.h.bh = 0;
    r.w.cx = 0;
    s.es = FP_SEG(&g_vesa_rm_regs);
    r.x.edi = FP_OFF(&g_vesa_rm_regs);
    ((int (*)())int386x)(intno, &r, &r, &s);
    status = g_vesa_rm_regs.eax;
    memcpy(&g_vesa_mode_info, g_vesa_dos_buffer, VBE_COPIED_BYTES);
    memset(&s, 0, sizeof(s));
    r.w.ax = 0x101;
    r.w.dx = sel;
    ((int (*)())int386x)(intno, &r, &r, &s);

    g_vesa_gran_shift = g_vesa_mode_info.WinGranularity;
    g_vesa_gran_shift = 0;
    switch (g_vesa_mode_info.WinGranularity) {
    case GRANULARITY_1K:  g_vesa_gran_shift = 6; break;
    case GRANULARITY_2K:  g_vesa_gran_shift = 5; break;
    case GRANULARITY_4K:  g_vesa_gran_shift = 4; break;
    case GRANULARITY_8K:  g_vesa_gran_shift = 3; break;
    case GRANULARITY_16K: g_vesa_gran_shift = 2; break;
    case GRANULARITY_32K: g_vesa_gran_shift = 1; break;
    case GRANULARITY_64K: g_vesa_gran_shift = 0; break;
    }
    g_vesa_mode_info.WinAAttributes &= 7;
    g_vesa_win_a_usable = 0;
    switch (g_vesa_mode_info.WinAAttributes) {
    case VESA_WIN_EXISTS | VESA_WIN_READABLE: g_vesa_win_a_usable = 2;
    case VESA_WIN_EXISTS | VESA_WIN_WRITEABLE: g_vesa_win_a_usable = 1;
    case VESA_WIN_EXISTS | VESA_WIN_READABLE | VESA_WIN_WRITEABLE: g_vesa_win_a_usable = 3;
    }
    g_vesa_mode_info.WinBAttributes &= 7;
    g_vesa_win_b_usable = 0;
    switch (g_vesa_mode_info.WinBAttributes) {
    case VESA_WIN_EXISTS | VESA_WIN_READABLE: g_vesa_win_b_usable = 2;
    case VESA_WIN_EXISTS | VESA_WIN_WRITEABLE: g_vesa_win_b_usable = 1;
    case VESA_WIN_EXISTS | VESA_WIN_READABLE | VESA_WIN_WRITEABLE: g_vesa_win_b_usable = 3;
    }
    return status;
}
