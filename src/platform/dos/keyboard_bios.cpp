/** @file keyboard_bios.cpp
 *  @brief BIOS keyboard reads (INT 16h) used by the help screens.  MS-DOS target only.
 *
 *  The original's two functions are C around an inline INT 16h sequence: the prologue and the `[ebp-4]` result slot are Watcom's.
 *  The sequence's `mov dx,ax` is `66 89 c2` (Watcom's encoding, not MASM's `8b`), so it was inline code in the C source (rebuilt here with `#pragma aux`).  Evidence: [asm] STTNG.OVL 0x9a62c-0x9a69f. */

#include "platform.h"
#include "types.h"
#include "keyboard_bios.h"

#ifdef PLATFORM_DOS

/** @brief The inline INT 16h sequence both functions contain (27 bytes, [asm] 0x9a638-0x9a652):
 *  @code
 *      mov ah,1 / int 16h / mov eax,0 / je done
 *  next: mov ah,0 / int 16h / mov dx,ax / mov ah,1 / int 16h / jne next
 *      mov ax,dx
 *  done:
 *  @endcode
 *  `mov ah,1; int 16h` peeks (ZF set: buffer empty), `mov ah,0; int 16h` reads one key.  Given as bytes: Watcom 10.0a's C++ compiler
 *  has no `_asm` blocks, and a `#pragma aux` text sequence cannot hold the two local labels. */
int bios_drain_keys(void);
#pragma aux bios_drain_keys = \
    0xb4 0x01 0xcd 0x16 0xb8 0x00 0x00 0x00 0x00 0x74 0x10 \
    0xb4 0x00 0xcd 0x16 0x66 0x89 0xc2 0xb4 0x01 0xcd 0x16 0x75 0xf3 \
    0x66 0x89 0xd0 \
    value [eax] modify [edx];

/** @brief Drains the BIOS keyboard buffer and returns the last key in it.
 *  @return The last key (AH = scan code, AL = ASCII) in the low word, or 0 when no key was waiting.
 *          The upper word is whatever EAX held: the original returns EAX after `mov ax,dx`.
 *  @note [asm] DOS 0x9a62c (bios_key_poll).  Byte-identical. */
int bios_key_poll(void)
{
    return bios_drain_keys();
}

/** @brief Waits for a key: drains the BIOS keyboard buffer until it held at least one key.
 *  @return The last key read (AH = scan code, AL = ASCII in the low word).
 *  @note [asm] DOS 0x9a660 (bios_key_wait): the INT 16h sequence in a `do ... while (key == 0)` loop.  The `[ebp-8]`
 *        copy before the return is Watcom's return temporary.  Byte-identical. */
int bios_key_wait(void)
{
    int key;
    do {
        key = bios_drain_keys();
    } while (key == 0);
    return key;
}

#endif /* PLATFORM_DOS */
