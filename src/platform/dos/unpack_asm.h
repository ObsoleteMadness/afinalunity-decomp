/** @file unpack_asm.h
 *  @brief The original's assembly of lib/unpack.c, unpacking pictures, for the MS-DOS build (see asm_moves.h). */
#ifndef UNPACK_ASM_H
#define UNPACK_ASM_H
#include "asm_moves.h"

extern int g_screen_height;                 /**< DOS 0x105344 */
extern unsigned char *g_screen_row_table[];            /**< DOS 0x150350 address of each row */

/* parts of the original's routines that take their arguments in registers */
void rle_fill_run(void);
void rle_fill_run_exact(void);
void rle_fill_block(void);
void image_unpack_fixed(void);
void image_unpack_plain(void);
void screen_draw_packed_fixed(void);
void image_unpack(int width, int height, void *packed, void *image);
void screen_draw_packed(int x, int y, int width, int height, void *packed);

/* places inside them that code pointers lead to */
#define RLE_IMAGE_NEXT_CODE        ((void *)((char *)image_unpack_fixed + 0x44))
#define RLE_IMAGE_LONG_RUN         ((void *)((char *)image_unpack_fixed + 0x7b))
#define RLE_IMAGE_PIXEL            ((void *)((char *)image_unpack_fixed + 0x9d))
#define RLE_IMAGE_SHORT_RUN        ((void *)((char *)image_unpack_fixed + 0xb0))
#define RLE_IMAGE_RUN              ((void *)((char *)image_unpack_fixed + 0x10d))
#define UNPACK_NEXT_CODE           ((void *)((char *)image_unpack + 0x83))
#define UNPACK_ROW_OF_BACKGROUND   ((void *)((char *)image_unpack + 0xc4))
#define UNPACK_LONG_RUN            ((void *)((char *)image_unpack + 0xe2))
#define UNPACK_BRIGHT_RUN_16       ((void *)((char *)image_unpack + 0x11d))
#define UNPACK_BACKGROUND_RUN      ((void *)((char *)image_unpack + 0x161))
#define UNPACK_BRIGHT_RUN_2        ((void *)((char *)image_unpack + 0x188))
#define UNPACK_NEAR_RUN            ((void *)((char *)image_unpack + 0x1c3))
#define UNPACK_NEAR_PIXEL          ((void *)((char *)image_unpack + 0x20f))
#define RLE_SCREEN_NEXT_CODE       ((void *)((char *)screen_draw_packed_fixed + 0x69))
#define RLE_SCREEN_SKIP_RUN        ((void *)((char *)screen_draw_packed_fixed + 0xa0))
#define RLE_SCREEN_PIXEL           ((void *)((char *)screen_draw_packed_fixed + 0xc1))
#define RLE_SCREEN_SHORT_RUN       ((void *)((char *)screen_draw_packed_fixed + 0xe8))
#define RLE_SCREEN_RUN             ((void *)((char *)screen_draw_packed_fixed + 0x117))
#define DRAW_PACKED_NEXT_CODE      ((void *)((char *)screen_draw_packed + 0x98))
#define DRAW_PACKED_ROW_OF_BACKGROUND ((void *)((char *)screen_draw_packed + 0xcf))
#define DRAW_PACKED_LONG_RUN       ((void *)((char *)screen_draw_packed + 0xe5))
#define DRAW_PACKED_BRIGHT_RUN_16  ((void *)((char *)screen_draw_packed + 0x118))
#define DRAW_PACKED_BACKGROUND_RUN ((void *)((char *)screen_draw_packed + 0x14c))
#define DRAW_PACKED_BRIGHT_RUN_2   ((void *)((char *)screen_draw_packed + 0x16b))
#define DRAW_PACKED_NEAR_RUN       ((void *)((char *)screen_draw_packed + 0x19c))
#define DRAW_PACKED_NEAR_PIXEL     ((void *)((char *)screen_draw_packed + 0x1db))
extern void (*g_rle_run_writer)(void);
extern void *g_rle_fill_entries[], *g_rle_clipped_fill_entries[], *g_rle_image_ops[], *g_rle_screen_ops[];

void rle_fill_run_asm(void);
#pragma aux rle_fill_run_asm = \
    MOV_EBX_EDI \
    "and ebx, 3" \
    "je short fill_run_aligned" \
    "mov dword ptr [edi], eax" \
    "sub ebx, 4" \
    SUB_EDI_EBX \
    ADD_ECX_EBX \
    "jg short fill_run_aligned" \
    ADD_EDI_ECX \
    "ret" \
  "fill_run_aligned:" \
    MOV_EBX_ECX \
    "sub ecx, 80h" \
    "jle short fill_run_last_block" \
    "call rle_fill_block" \
    "add edi, 80h" \
    "jmp short fill_run_aligned" \
    /* jump into rle_fill_block so that only the needed dwords are stored (3 bytes a `mov`) */ \
  "fill_run_last_block:" \
    "push ebx" \
    "neg ecx" \
    "shr ecx, 2" \
    MOV_EBX_ECX \
    "lea ecx,[ebx+ecx*2+rle_fill_block]"    /* lea ecx, [ebx + ecx*2 + rle_fill_block] */ \
    "mov dword ptr [g_rle_run_writer], ecx" \
    "call dword ptr [g_rle_run_writer]" \
    "pop ebx" \
    ADD_EDI_EBX \
    modify exact [];

void rle_fill_run_exact_1(void);
#pragma aux rle_fill_run_exact_1 = \
    MOV_EDX_ECX \
    "cmp edx, 3" \
    "jle short fill_exact_tail" \
    MOV_EDX_EDI \
    "and edx, 3" \
    "je short fill_exact_aligned" \
    "mov dword ptr [edi], eax" \
    "sub edx, 4" \
    SUB_EDI_EDX \
    ADD_ECX_EDX \
  "fill_exact_aligned:" \
    MOV_EDX_ECX \
    "sub ecx, 80h" \
    "jle short fill_exact_last_block" \
    "call rle_fill_block" \
    "add edi, 80h" \
    "jmp short fill_exact_aligned" \
  "fill_exact_last_block:" \
    "neg ecx" \
    "add ecx, 3" \
    "shr ecx, 2" \
    MOV_ESI_ECX \
    "lea ecx,[esi+ecx*2+rle_fill_block]"    /* lea ecx, [esi + ecx*2 + rle_fill_block] */ \
    "mov dword ptr [g_rle_run_writer], ecx" \
    "call dword ptr [g_rle_run_writer]" \
    MOV_ECX_EDX \
    "and ecx, 0fffch" \
    ADD_EDI_ECX \
    "and edx, 3" \
    0x74 0x1b    /* je fill_exact_done */ \
    /* the last 1-3 bytes */ \
  "fill_exact_tail:" \
    "cmp edx, 2" \
    modify exact [];

void rle_fill_run_exact_2(void);
#pragma aux rle_fill_run_exact_2 = \
    "je short fill_exact_tail_2" \
    "jl short fill_exact_tail_1" \
    "mov word ptr [edi], ax" \
    "mov byte ptr [edi+2], al" \
    "add edi, 3" \
    "ret" \
  "fill_exact_tail_2:" \
    "mov word ptr [edi], ax" \
    "add edi, 2" \
    "ret" \
  "fill_exact_tail_1:" \
    "mov byte ptr [edi], al" \
    "inc edi" \
    modify exact [];

void rle_fill_block_asm(void);
#pragma aux rle_fill_block_asm = \
    "mov dword ptr [edi+7ch], eax" \
    "mov dword ptr [edi+78h], eax" \
    "mov dword ptr [edi+74h], eax" \
    "mov dword ptr [edi+70h], eax" \
    "mov dword ptr [edi+6ch], eax" \
    "mov dword ptr [edi+68h], eax" \
    "mov dword ptr [edi+64h], eax" \
    "mov dword ptr [edi+60h], eax" \
    "mov dword ptr [edi+5ch], eax" \
    "mov dword ptr [edi+58h], eax" \
    "mov dword ptr [edi+54h], eax" \
    "mov dword ptr [edi+50h], eax" \
    "mov dword ptr [edi+4ch], eax" \
    "mov dword ptr [edi+48h], eax" \
    "mov dword ptr [edi+44h], eax" \
    "mov dword ptr [edi+40h], eax" \
    "mov dword ptr [edi+3ch], eax" \
    "mov dword ptr [edi+38h], eax" \
    "mov dword ptr [edi+34h], eax" \
    "mov dword ptr [edi+30h], eax" \
    "mov dword ptr [edi+2ch], eax" \
    "mov dword ptr [edi+28h], eax" \
    "mov dword ptr [edi+24h], eax" \
    "mov dword ptr [edi+20h], eax" \
    "mov dword ptr [edi+1ch], eax" \
    "mov dword ptr [edi+18h], eax" \
    "mov dword ptr [edi+14h], eax" \
    "mov dword ptr [edi+10h], eax" \
    "mov dword ptr [edi+0ch], eax" \
    "mov dword ptr [edi+8], eax" \
    "mov dword ptr [edi+4], eax" \
    0x89 0x47 0x00    /* mov dword ptr [edi], eax */ \
    modify exact [];

void image_unpack_fixed_1(void);
#pragma aux image_unpack_fixed_1 = \
    "push ebp" \
    MOV_EBP_ESP \
    "add esp, 0fffffff4h" \
    "push ebx" \
    "push esi" \
    "push edi" \
    /* from image_unpack: type 2 */ \
    /* image_unpack_fixed_start: */ \
    "mov ebx, dword ptr [ebp+10h]" \
    "lea eax, [ebx+4]" \
    "mov dword ptr [ebp-4], eax" \
    "mov eax, dword ptr [ebx]" \
    MOV_AH_AL \
    MOV_BX_AX \
    "bswap eax" \
    MOV_AX_BX \
    "mov dword ptr [ebp-0ch], eax" \
    "mov edi, dword ptr [ebp+14h]" \
    "mov eax, dword ptr [ebp+8]" \
    modify exact [];

void image_unpack_fixed_2(void);
#pragma aux image_unpack_fixed_2 = \
    "mov ebx, dword ptr [ebp+0ch]" \
    "mov word ptr [edi], ax" \
    "mov word ptr [edi+2], bx" \
    "add edi, 4" \
    "imul eax, ebx" \
    "mov dword ptr [ebp-8], eax" \
    "mov esi, 0" \
    "mov edx, 0" \
    /* Type 2 pictures to memory: keeps 25 or more bits in ESI and jumps on the top two. A code is 2 bits, a colour of 8, and a length. */ \
    /* ESI = bits (top first), EDX = how many, EDI = destination, [ebp-4] = input, [ebp-8] = pixels left, [ebp-0ch] = background colour. */ \
    /* rle_image_next_code: */ \
    "cmp dword ptr [ebp-8], 0" \
    0x0f 0x8e 0xed 0x00 0x00 0x00    /* jle rle_image_done */ \
    "mov ebx, dword ptr [ebp-4]" \
  "image_next_refill:" \
    "cmp edx, 18h" \
    "jg short image_next_dispatch" \
    "movzx eax, byte ptr [ebx]" \
    "inc ebx" \
    "mov ecx, 18h" \
    SUB_ECX_EDX \
    "shl eax, cl" \
    OR_ESI_EAX \
    "add edx, 8" \
    "jmp short image_next_refill" \
  "image_next_dispatch:" \
    "mov dword ptr [ebp-4], ebx" \
    MOV_EBX_ESI \
    "shr ebx, 1ch" \
    "and ebx, 0fffffffch" \
    "jmp dword ptr [ebx+g_rle_image_ops]" \
    /* Code 00: 1-256 pixels of the background colour (10 bits). */ \
    /* rle_image_long_run: */ \
    MOV_ECX_ESI \
    "shr ecx, 16h" \
    "and ecx, 0ffh" \
    "inc ecx" \
    "sub dword ptr [ebp-8], ecx" \
    "mov eax, dword ptr [ebp-0ch]" \
    "sub edx, 0ah" \
    "shl esi, 0ah" \
    modify exact [];

void image_unpack_fixed_3(void *next);
#pragma aux image_unpack_fixed_3 = \
    /* the argument: push offset rle_image_next_code */ \
    "jmp rle_fill_run" \
    /* Code 01: one pixel of any colour (10 bits). */ \
    /* rle_image_pixel: */ \
    "dec dword ptr [ebp-8]" \
    MOV_EAX_ESI \
    "shr eax, 16h" \
    "mov byte ptr [edi], al" \
    "inc edi" \
    "sub edx, 0ah" \
    "shl esi, 0ah" \
    0xeb 0x94    /* jmp rle_image_next_code */ \
    /* Code 10: 1-8 pixels of any colour (13 bits). */ \
    /* rle_image_short_run: */ \
    MOV_EAX_ESI \
    "shr eax, 16h" \
    MOV_AH_AL \
    MOV_BX_AX \
    "bswap eax" \
    MOV_AX_BX \
    MOV_ECX_ESI \
    "shr ecx, 13h" \
    "and ecx, 7" \
    "inc ecx" \
    "sub dword ptr [ebp-8], ecx" \
    "sub edx, 0dh" \
    parm routine [] modify exact [];

void image_unpack_fixed_4(void);
#pragma aux image_unpack_fixed_4 = \
    "shl esi, 0dh" \
  "image_short_run_store:" \
    "cmp ecx, 4" \
    "jge short image_short_run_store_4" \
    "cmp ecx, 2" \
    "jl short image_short_run_store_1" \
    "je short image_short_run_store_2" \
    "mov word ptr [edi], ax" \
    "mov byte ptr [edi+2], al" \
    "add edi, 3" \
    0xe9 0x59 0xff 0xff 0xff    /* jmp rle_image_next_code */ \
  "image_short_run_store_1:" \
    "mov byte ptr [edi], al" \
    "inc edi" \
    0xe9 0x51 0xff 0xff 0xff    /* jmp rle_image_next_code */ \
  "image_short_run_store_2:" \
    "mov word ptr [edi], ax" \
    "add edi, 2" \
    0xe9 0x46 0xff 0xff 0xff    /* jmp rle_image_next_code */ \
  "image_short_run_store_4:" \
    "mov dword ptr [edi], eax" \
    "add edi, 4" \
    "sub ecx, 4" \
    "jne short image_short_run_store" \
    0xe9 0x37 0xff 0xff 0xff    /* jmp rle_image_next_code */ \
    /* Code 11: 1-256 pixels of any colour (18 bits). */ \
    /* rle_image_run: */ \
    MOV_ECX_ESI \
    "shr ecx, 0eh" \
    "and ecx, 0ffh" \
    "inc ecx" \
    "sub dword ptr [ebp-8], ecx" \
    MOV_EAX_ESI \
    "shr eax, 16h" \
    MOV_AH_AL \
    MOV_BX_AX \
    "bswap eax" \
    MOV_AX_BX \
    "sub edx, 12h" \
    "shl esi, 12h" \
    modify exact [];

void image_unpack_fixed_5(void *next);
#pragma aux image_unpack_fixed_5 = \
    /* the argument: push offset rle_image_next_code */ \
    "jmp rle_fill_run" \
    /* rle_image_done: */ \
    "pop edi" \
    "pop esi" \
    "pop ebx" \
    "leave" \
    parm routine [] modify exact [];

void image_unpack_plain_asm(void);
#pragma aux image_unpack_plain_asm = \
    "push ebp" \
    MOV_EBP_ESP \
    "push ebx" \
    "push esi" \
    "push edi" \
    /* type 4: plain pixels; those of the header's colour are skipped */ \
    /* image_unpack_plain_start: */ \
    "mov ebx, dword ptr [ebp+10h]" \
    "lea esi, [ebx+4]" \
    "mov dl, byte ptr [ebx]" \
    "mov edi, dword ptr [ebp+14h]" \
    "mov eax, dword ptr [ebp+8]" \
    "mov ecx, dword ptr [ebp+0ch]" \
    "mov word ptr [edi], ax" \
    "mov word ptr [edi+2], cx" \
    "add edi, 4" \
    "imul ecx, eax" \
  "image_unpack_plain_pixel:" \
    "mov al, byte ptr [esi]" \
    "inc esi" \
    "cmp al, dl" \
    "je short image_unpack_plain_next" \
    "mov byte ptr [edi], al" \
  "image_unpack_plain_next:" \
    "inc edi" \
    "dec ecx" \
    "jne short image_unpack_plain_pixel" \
    "pop edi" \
    "pop esi" \
    "pop ebx" \
    "leave" \
    modify exact [];

void image_unpack_1(void);
#pragma aux image_unpack_1 = \
    "push ebp" \
    MOV_EBP_ESP \
    "add esp, 0ffffffe8h" \
    "push ebx" \
    "push esi" \
    "push edi" \
    "mov ebx, dword ptr [ebp+10h]" \
    "lea eax, [ebx+4]" \
    "mov dword ptr [ebp-0ch], eax" \
    "mov eax, dword ptr [ebx]" \
    MOV_ECX_EAX \
    "shr ecx, 10h" \
    "cmp ecx, 4" \
    0x74 0xb2    /* je image_unpack_plain_start */ \
    "cmp ecx, 3" \
    "jne short unpack_have_type" \
    "sub ebx, dword ptr [ebx+4]" \
    "mov dword ptr [ebp+10h], ebx" \
    "lea eax, [ebx+4]" \
    "mov dword ptr [ebp-0ch], eax" \
    "mov eax, dword ptr [ebx]" \
    MOV_ECX_EAX \
    "shr ecx, 10h" \
  "unpack_have_type:" \
    "cmp ecx, 2" \
    "je image_unpack_fixed+9"    /* image_unpack_fixed_start */ \
    "cmp ecx, 1" \
    0x0f 0x85 0x07 0x02 0x00 0x00    /* jne unpack_done */ \
    MOV_AH_AL \
    MOV_BX_AX \
    "bswap eax" \
    MOV_AX_BX \
    "mov dword ptr [ebp-18h], eax" \
    "mov dword ptr [ebp-4], 0" \
    "mov dword ptr [ebp-8], 0" \
    "mov dword ptr [ebp-14h], 0ffffffffh" \
    modify exact [];

void image_unpack_2(void);
#pragma aux image_unpack_2 = \
    "mov edi, dword ptr [ebp+14h]" \
    "mov eax, dword ptr [ebp+8]" \
    "mov ebx, dword ptr [ebp+0ch]" \
    "mov word ptr [edi], ax" \
    "mov word ptr [edi+2], bx" \
    "add edi, 4" \
    "imul eax, ebx" \
    "mov dword ptr [ebp-10h], eax" \
    /* unpack_next_code: */ \
    "cmp dword ptr [ebp-10h], 0" \
    0x0f 0x8e 0xc2 0x01 0x00 0x00    /* jle unpack_done */ \
    "mov eax, dword ptr [ebp-8]" \
    "mov ebx, dword ptr [ebp-0ch]" \
    "mov esi, dword ptr [ebp-4]" \
  "unpack_refill:" \
    "cmp eax, 18h" \
    "jg short unpack_dispatch" \
    "movzx edx, byte ptr [ebx]" \
    "inc ebx" \
    "mov ecx, 18h" \
    SUB_ECX_EAX \
    "shl edx, cl" \
    OR_ESI_EDX \
    "add eax, 8" \
    "jmp short unpack_refill" \
    /* the top six bits choose the code */ \
  "unpack_dispatch:" \
    "mov dword ptr [ebp-8], eax" \
    "mov dword ptr [ebp-4], esi" \
    "mov dword ptr [ebp-0ch], ebx" \
    "shr esi, 18h" \
    "and esi, 0fffffffch" \
    "jmp dword ptr [esi+g_rle_fill_entries]" \
    /* 1111111: a whole row of the background colour */ \
    /* unpack_row_of_background: */ \
    "mov ecx, dword ptr [ebp+8]" \
    "sub dword ptr [ebp-10h], ecx" \
    "mov eax, dword ptr [ebp-18h]" \
    "mov dword ptr [ebp-14h], eax" \
    "shl dword ptr [ebp-4], 7" \
    "sub dword ptr [ebp-8], 7" \
    modify exact [];

void image_unpack_3(void *next);
#pragma aux image_unpack_3 = \
    /* the argument: push offset unpack_next_code */ \
    "jmp rle_fill_run" \
    /* 111110 + colour (8) + length (8) */ \
    /* unpack_long_run: */ \
    "mov eax, dword ptr [ebp-4]" \
    "shr eax, 0ah" \
    "and eax, 0ffh" \
    "inc eax" \
    MOV_ECX_EAX \
    "sub dword ptr [ebp-10h], eax" \
    "mov eax, dword ptr [ebp-4]" \
    "shr eax, 12h" \
    "and eax, 0ffh" \
    MOV_AH_AL \
    MOV_BX_AX \
    "bswap eax" \
    MOV_AX_BX \
    "mov dword ptr [ebp-14h], eax" \
    "shl dword ptr [ebp-4], 16h" \
    "sub dword ptr [ebp-8], 16h" \
    parm routine [] modify exact [];

void image_unpack_4(void *next);
#pragma aux image_unpack_4 = \
    /* the argument: push offset unpack_next_code */ \
    parm routine [] modify exact [];

void image_unpack_5(void);
#pragma aux image_unpack_5 = \
    "jmp rle_fill_run" \
    /* 11110x: colour 80h-0ffh (7), length 1-16 (4) */ \
    /* unpack_bright_run_16: */ \
    "mov eax, dword ptr [ebp-4]" \
    "shr eax, 10h" \
    "and eax, 0fh" \
    "inc eax" \
    MOV_ECX_EAX \
    "sub dword ptr [ebp-10h], eax" \
    "mov eax, dword ptr [ebp-4]" \
    "shr eax, 14h" \
    "and eax, 7fh" \
    "add eax, 80h" \
    MOV_AH_AL \
    MOV_BX_AX \
    "bswap eax" \
    MOV_AX_BX \
    "mov dword ptr [ebp-14h], eax" \
    "shl dword ptr [ebp-4], 10h" \
    "sub dword ptr [ebp-8], 10h" \
    "mov dword ptr [edi], eax" \
    "mov dword ptr [edi+4], eax" \
    "mov dword ptr [edi+8], eax" \
    "mov dword ptr [edi+0ch], eax" \
    ADD_EDI_ECX \
    0xe9 0x22 0xff 0xff 0xff    /* jmp unpack_next_code */ \
    /* 1110: length 1-32 (5) of the background colour */ \
    /* unpack_background_run: */ \
    "mov eax, dword ptr [ebp-4]" \
    "shr eax, 17h" \
    "and eax, 1fh" \
    "inc eax" \
    MOV_ECX_EAX \
    "sub dword ptr [ebp-10h], eax" \
    "mov eax, dword ptr [ebp-18h]" \
    "mov dword ptr [ebp-14h], eax" \
    "shl dword ptr [ebp-4], 9" \
    "sub dword ptr [ebp-8], 9" \
    modify exact [];

void image_unpack_6(void *next);
#pragma aux image_unpack_6 = \
    /* the argument: push offset unpack_next_code */ \
    parm routine [] modify exact [];

void image_unpack_7(void);
#pragma aux image_unpack_7 = \
    "jmp rle_fill_run" \
    /* 110: colour 80h-0ffh (7), length 1-2 (1) */ \
    /* unpack_bright_run_2: */ \
    "mov eax, dword ptr [ebp-4]" \
    "shr eax, 15h" \
    "and eax, 1" \
    "inc eax" \
    MOV_ECX_EAX \
    "sub dword ptr [ebp-10h], eax" \
    "mov eax, dword ptr [ebp-4]" \
    "shr eax, 16h" \
    "and eax, 7fh" \
    "add eax, 80h" \
    MOV_AH_AL \
    MOV_BX_AX \
    "bswap eax" \
    MOV_AX_BX \
    "mov dword ptr [ebp-14h], eax" \
    "shl dword ptr [ebp-4], 0bh" \
    "sub dword ptr [ebp-8], 0bh" \
    "mov dword ptr [edi], eax" \
    ADD_EDI_ECX \
    0xe9 0xc0 0xfe 0xff 0xff    /* jmp unpack_next_code */ \
    /* 10: colour within 2 of the last one (2), length 1-8 (3) */ \
    /* unpack_near_run: */ \
    "mov eax, dword ptr [ebp-4]" \
    "shr eax, 19h" \
    "and eax, 7" \
    "inc eax" \
    MOV_ECX_EAX \
    "sub dword ptr [ebp-10h], eax" \
    "mov eax, dword ptr [ebp-4]" \
    "shr eax, 1ch" \
    "and eax, 3" \
    "mov ebx, dword ptr [ebp-14h]" \
    "inc ebx" \
    "test eax, 2" \
    "jne short unpack_near_run_down" \
    ADD_AL_BL \
    "jmp short unpack_near_run_store" \
  "unpack_near_run_down:" \
    SUB_AL_BL \
    "neg al" \
  "unpack_near_run_store:" \
    MOV_AH_AL \
    modify exact [];

void image_unpack_8(void);
#pragma aux image_unpack_8 = \
    MOV_BX_AX \
    "bswap eax" \
    MOV_AX_BX \
    "mov dword ptr [ebp-14h], eax" \
    "shl dword ptr [ebp-4], 7" \
    "sub dword ptr [ebp-8], 7" \
    "mov dword ptr [edi], eax" \
    "mov dword ptr [edi+4], eax" \
    ADD_EDI_ECX \
    0xe9 0x74 0xfe 0xff 0xff    /* jmp unpack_next_code */ \
    /* 0: one pixel, colour within 4 of the last one (3) */ \
    /* unpack_near_pixel: */ \
    "dec dword ptr [ebp-10h]" \
    "mov eax, dword ptr [ebp-4]" \
    "shr eax, 1ch" \
    "and eax, 7" \
    "mov ebx, dword ptr [ebp-14h]" \
    "test eax, 4" \
    "jne short unpack_near_pixel_down" \
    "inc ebx" \
    ADD_AL_BL \
    "jmp short unpack_near_pixel_store" \
  "unpack_near_pixel_down:" \
    "dec ebx" \
    "and eax, 3" \
    SUB_AL_BL \
    "neg al" \
  "unpack_near_pixel_store:" \
    MOV_AH_AL \
    MOV_BX_AX \
    "bswap eax" \
    MOV_AX_BX \
    "mov dword ptr [ebp-14h], eax" \
    "shl dword ptr [ebp-4], 4" \
    "sub dword ptr [ebp-8], 4" \
    "mov byte ptr [edi], al" \
    "inc edi" \
    0xe9 0x34 0xfe 0xff 0xff    /* jmp unpack_next_code */ \
    /* unpack_done: */ \
    "pop edi" \
    "pop esi" \
    "pop ebx" \
    "leave" \
    modify exact [];

void screen_draw_packed_fixed_1(void);
#pragma aux screen_draw_packed_fixed_1 = \
    "push ebp" \
    MOV_EBP_ESP \
    "add esp, 0ffffffe0h" \
    "push ebx" \
    "push esi" \
    "push edi" \
    /* from screen_draw_packed: type 2 */ \
    /* screen_draw_packed_fixed_start: */ \
    "mov ebx, dword ptr [ebp+18h]" \
    "lea eax, [ebx+4]" \
    "mov dword ptr [ebp-0ch], eax" \
    "mov eax, dword ptr [ebx]" \
    MOV_AH_AL \
    MOV_BX_AX \
    "bswap eax" \
    MOV_AX_BX \
    "mov dword ptr [ebp-14h], eax" \
    "mov eax, dword ptr [ebp+0ch]" \
    "add eax, dword ptr [ebp+14h]" \
    "cmp eax, dword ptr [g_screen_height]" \
    "jl short screen_packed_fixed_rows_known" \
    "mov eax, dword ptr [g_screen_height]" \
  "screen_packed_fixed_rows_known:" \
    "sub eax, dword ptr [ebp+0ch]" \
    "mov dword ptr [ebp-18h], eax" \
    "mov dword ptr [ebp-4], 0" \
    "mov dword ptr [ebp-8], 0" \
    "mov dword ptr [ebp-10h], 0ffffffffh" \
    "mov edi, dword ptr [ebp+0ch]" \
    "shl edi, 2" \
    "add edi, offset g_screen_row_table" \
    "mov dword ptr [ebp-1ch], edi" \
    "mov edi, dword ptr [edi]" \
    "add edi, dword ptr [ebp+8]" \
    modify exact [];

void screen_draw_packed_fixed_2(void);
#pragma aux screen_draw_packed_fixed_2 = \
    "mov eax, dword ptr [ebp+10h]" \
    "mov dword ptr [ebp-20h], eax" \
    /* Type 2 pictures straight to the screen: the same codes as rle_image_next_code; the locals are those of screen_draw_packed. */ \
    /* rle_screen_next_code: */ \
    "mov eax, dword ptr [ebp-8]" \
    "mov ebx, dword ptr [ebp-0ch]" \
    "mov esi, dword ptr [ebp-4]" \
  "screen_next_refill:" \
    "cmp eax, 18h" \
    "jg short screen_next_dispatch" \
    "movzx edx, byte ptr [ebx]" \
    "inc ebx" \
    "mov ecx, 18h" \
    SUB_ECX_EAX \
    "shl edx, cl" \
    OR_ESI_EDX \
    "add eax, 8" \
    "jmp short screen_next_refill" \
  "screen_next_dispatch:" \
    "mov dword ptr [ebp-8], eax" \
    "mov dword ptr [ebp-4], esi" \
    "mov dword ptr [ebp-0ch], ebx" \
    "shr esi, 1ch" \
    "and esi, 0fffffffch" \
    "jmp dword ptr [esi+g_rle_screen_ops]" \
    /* Code 00: 1-256 pixels of the background colour: nothing is drawn. */ \
    /* rle_screen_skip_run: */ \
    "mov eax, dword ptr [ebp-4]" \
    "shr eax, 16h" \
    "and eax, 0ffh" \
    "inc eax" \
    MOV_ECX_EAX \
    "mov eax, dword ptr [ebp-14h]" \
    "mov dword ptr [ebp-10h], eax" \
    "shl dword ptr [ebp-4], 0ah" \
    "sub dword ptr [ebp-8], 0ah" \
    0xe9 0x84 0x00 0x00 0x00    /* jmp screen_run_emit */ \
    /* Code 01: one pixel. */ \
    /* rle_screen_pixel: */ \
    "mov ecx, 1" \
    "mov eax, dword ptr [ebp-4]" \
    "shr eax, 16h" \
    "and eax, 0ffh" \
    modify exact [];

void screen_draw_packed_fixed_3(void);
#pragma aux screen_draw_packed_fixed_3 = \
    MOV_AH_AL \
    MOV_BX_AX \
    "bswap eax" \
    MOV_AX_BX \
    "mov dword ptr [ebp-10h], eax" \
    "shl dword ptr [ebp-4], 0ah" \
    "sub dword ptr [ebp-8], 0ah" \
    "jmp short screen_run_emit" \
    /* Code 10: 1-8 pixels. */ \
    /* rle_screen_short_run: */ \
    "mov eax, dword ptr [ebp-4]" \
    "shr eax, 16h" \
    "and eax, 0ffh" \
    MOV_AH_AL \
    MOV_BX_AX \
    "bswap eax" \
    MOV_AX_BX \
    "mov dword ptr [ebp-10h], eax" \
    MOV_ECX_EAX \
    "mov eax, dword ptr [ebp-4]" \
    "shr eax, 13h" \
    "and eax, 7" \
    "inc eax" \
    "xchg ecx, eax" \
    "shl dword ptr [ebp-4], 0dh" \
    "sub dword ptr [ebp-8], 0dh" \
    "jmp short screen_run_emit" \
    /* Code 11: 1-256 pixels. The four codes meet at rle_screen_run_emit. */ \
    /* rle_screen_run: */ \
    "mov eax, dword ptr [ebp-4]" \
    "shr eax, 0eh" \
    "and eax, 0ffh" \
    "inc eax" \
    MOV_ECX_EAX \
    "mov eax, dword ptr [ebp-4]" \
    "shr eax, 16h" \
    "and eax, 0ffh" \
    MOV_AH_AL \
    MOV_BX_AX \
    "bswap eax" \
    MOV_AX_BX \
    "mov dword ptr [ebp-10h], eax" \
    "shl dword ptr [ebp-4], 12h" \
    "sub dword ptr [ebp-8], 12h" \
    /* ECX = length: does it end inside this row, with it, or behind it? */ \
  "screen_run_emit:" \
    "mov eax, dword ptr [ebp-10h]" \
    modify exact [];

void screen_draw_packed_fixed_4(void);
#pragma aux screen_draw_packed_fixed_4 = \
    "mov ebx, dword ptr [ebp-20h]" \
    SUB_EBX_ECX \
    0x7c 0x43    /* jl screen_run_crosses_row */ \
    0x74 0x19    /* je screen_run_ends_row */ \
    "mov dword ptr [ebp-20h], ebx" \
    "cmp eax, dword ptr [ebp-14h]" \
    0x75 0x07    /* jne screen_run_inside */ \
    ADD_EDI_ECX \
    0xe9 0x09 0xff 0xff 0xff    /* jmp rle_screen_next_code */ \
    modify exact [];

void screen_draw_packed_fixed_5(void *next);
#pragma aux screen_draw_packed_fixed_5 = \
    /* screen_run_inside: */ \
    /* the argument: push offset rle_screen_next_code */ \
    "jmp rle_fill_run_exact" \
    parm routine [] modify exact [];

void screen_draw_packed_fixed_6(void);
#pragma aux screen_draw_packed_fixed_6 = \
  "screen_run_ends_row:" \
    "mov ebx, dword ptr [ebp+10h]" \
    "mov dword ptr [ebp-20h], ebx" \
    "cmp eax, dword ptr [ebp-14h]" \
    "je short screen_run_next_row" \
    "call rle_fill_run_exact" \
  "screen_run_next_row:" \
    "dec dword ptr [ebp-18h]" \
    0x7e 0x5a    /* jle screen_run_done */ \
    "mov edi, dword ptr [ebp-1ch]" \
    "add edi, 4" \
    "mov dword ptr [ebp-1ch], edi" \
    "mov edi, dword ptr [edi]" \
    "add edi, dword ptr [ebp+8]" \
    0xe9 0xd7 0xfe 0xff 0xff    /* jmp rle_screen_next_code */ \
    /* draw up to the row's end, then the rest */ \
  "screen_run_crosses_row:" \
    ADD_EBX_ECX \
    SUB_ECX_EBX \
    "xchg ebx, ecx" \
    "cmp eax, dword ptr [ebp-14h]" \
    "je short screen_run_rest_of_run" \
    "call rle_fill_run_exact" \
  "screen_run_rest_of_run:" \
    MOV_ECX_EBX \
    "dec dword ptr [ebp-18h]" \
    0x7e 0x30    /* jle screen_run_done */ \
    "mov ebx, dword ptr [ebp-1ch]" \
    "add ebx, 4" \
    "mov dword ptr [ebp-1ch], ebx" \
    "mov edi, dword ptr [ebx]" \
    "add edi, dword ptr [ebp+8]" \
    "mov ebx, dword ptr [ebp+10h]" \
    SUB_EBX_ECX \
    "jl short screen_run_crosses_row" \
    "je short screen_run_ends_row" \
    "mov dword ptr [ebp-20h], ebx" \
    "cmp eax, dword ptr [ebp-14h]" \
    0x75 0x07    /* jne screen_run_rest_inside */ \
    ADD_EDI_ECX \
    0xe9 0x9a 0xfe 0xff 0xff    /* jmp rle_screen_next_code */ \
    modify exact [];

void screen_draw_packed_fixed_7(void *next);
#pragma aux screen_draw_packed_fixed_7 = \
    /* screen_run_rest_inside: */ \
    /* the argument: push offset rle_screen_next_code */ \
    "jmp rle_fill_run_exact" \
    /* screen_run_done: */ \
    "pop edi" \
    "pop esi" \
    "pop ebx" \
    "leave" \
    parm routine [] modify exact [];

void screen_draw_packed_1(void);
#pragma aux screen_draw_packed_1 = \
    "push ebp" \
    MOV_EBP_ESP \
    "add esp, 0ffffffe0h" \
    "push ebx" \
    "push esi" \
    "push edi" \
    "mov ebx, dword ptr [ebp+18h]" \
    "lea eax, [ebx+4]" \
    "mov dword ptr [ebp-0ch], eax" \
    "mov eax, dword ptr [ebx]" \
    MOV_ECX_EAX \
    "shr ecx, 10h" \
    "cmp ecx, 3" \
    "jne short draw_packed_have_type" \
    "sub ebx, dword ptr [ebx+4]" \
    "mov dword ptr [ebp+18h], ebx" \
    "lea eax, [ebx+4]" \
    "mov dword ptr [ebp-0ch], eax" \
    "mov eax, dword ptr [ebx]" \
    MOV_ECX_EAX \
    "shr ecx, 10h" \
  "draw_packed_have_type:" \
    "cmp ecx, 2" \
    modify exact [];

void screen_draw_packed_2(void);
#pragma aux screen_draw_packed_2 = \
    "je screen_draw_packed_fixed+9"    /* screen_draw_packed_fixed_start */ \
    "cmp ecx, 1" \
    0x0f 0x85 0x66 0x02 0x00 0x00    /* jne draw_packed_done */ \
    MOV_AH_AL \
    MOV_BX_AX \
    "bswap eax" \
    MOV_AX_BX \
    "mov dword ptr [ebp-14h], eax" \
    "mov eax, dword ptr [ebp+0ch]" \
    "add eax, dword ptr [ebp+14h]" \
    "cmp eax, dword ptr [g_screen_height]" \
    "jl short draw_packed_rows_known" \
    "mov eax, dword ptr [g_screen_height]" \
  "draw_packed_rows_known:" \
    "sub eax, dword ptr [ebp+0ch]" \
    "mov dword ptr [ebp-18h], eax" \
    "mov dword ptr [ebp-4], 0" \
    "mov dword ptr [ebp-8], 0" \
    "mov dword ptr [ebp-10h], 0ffffffffh" \
    "mov edi, dword ptr [ebp+0ch]" \
    modify exact [];

void screen_draw_packed_3(void);
#pragma aux screen_draw_packed_3 = \
    "shl edi, 2" \
    "add edi, offset g_screen_row_table" \
    "mov dword ptr [ebp-1ch], edi" \
    "mov edi, dword ptr [edi]" \
    "add edi, dword ptr [ebp+8]" \
    "mov eax, dword ptr [ebp+10h]" \
    "mov dword ptr [ebp-20h], eax" \
    /* draw_packed_next_code: */ \
    "mov eax, dword ptr [ebp-8]" \
    "mov ebx, dword ptr [ebp-0ch]" \
    "mov esi, dword ptr [ebp-4]" \
  "draw_packed_refill:" \
    "cmp eax, 18h" \
    "jg short draw_packed_dispatch" \
    "movzx edx, byte ptr [ebx]" \
    "inc ebx" \
    "mov ecx, 18h" \
    SUB_ECX_EAX \
    "shl edx, cl" \
    OR_ESI_EDX \
    "add eax, 8" \
    "jmp short draw_packed_refill" \
  "draw_packed_dispatch:" \
    "mov dword ptr [ebp-8], eax" \
    "mov dword ptr [ebp-4], esi" \
    "mov dword ptr [ebp-0ch], ebx" \
    "shr esi, 18h" \
    "and esi, 0fffffffch" \
    "jmp dword ptr [esi+g_rle_clipped_fill_entries]" \
    /* the codes are those of image_unpack */ \
    /* draw_packed_row_of_background: */ \
    "mov ecx, dword ptr [ebp+10h]" \
    "mov eax, dword ptr [ebp-14h]" \
    "mov dword ptr [ebp-10h], eax" \
    "shl dword ptr [ebp-4], 7" \
    "sub dword ptr [ebp-8], 7" \
    0xe9 0x30 0x01 0x00 0x00    /* jmp draw_packed_emit */ \
    /* draw_packed_long_run: */ \
    "mov eax, dword ptr [ebp-4]" \
    modify exact [];

void screen_draw_packed_4(void);
#pragma aux screen_draw_packed_4 = \
    "shr eax, 0ah" \
    "and eax, 0ffh" \
    "inc eax" \
    MOV_ECX_EAX \
    "mov eax, dword ptr [ebp-4]" \
    "shr eax, 12h" \
    "and eax, 0ffh" \
    MOV_AH_AL \
    MOV_BX_AX \
    "bswap eax" \
    MOV_AX_BX \
    "mov dword ptr [ebp-10h], eax" \
    "shl dword ptr [ebp-4], 16h" \
    "sub dword ptr [ebp-8], 16h" \
    0xe9 0xfd 0x00 0x00 0x00    /* jmp draw_packed_emit */ \
    /* draw_packed_bright_run_16: */ \
    "mov eax, dword ptr [ebp-4]" \
    "shr eax, 10h" \
    "and eax, 0fh" \
    "inc eax" \
    MOV_ECX_EAX \
    "mov eax, dword ptr [ebp-4]" \
    "shr eax, 14h" \
    "and eax, 7fh" \
    "add eax, 80h" \
    MOV_AH_AL \
    MOV_BX_AX \
    "bswap eax" \
    MOV_AX_BX \
    "mov dword ptr [ebp-10h], eax" \
    "shl dword ptr [ebp-4], 10h" \
    "sub dword ptr [ebp-8], 10h" \
    0xe9 0xc9 0x00 0x00 0x00    /* jmp draw_packed_emit */ \
    /* draw_packed_background_run: */ \
    "mov eax, dword ptr [ebp-4]" \
    "shr eax, 17h" \
    "and eax, 1fh" \
    modify exact [];

void screen_draw_packed_5(void);
#pragma aux screen_draw_packed_5 = \
    "inc eax" \
    MOV_ECX_EAX \
    "mov eax, dword ptr [ebp-14h]" \
    "mov dword ptr [ebp-10h], eax" \
    "shl dword ptr [ebp-4], 9" \
    "sub dword ptr [ebp-8], 9" \
    0xe9 0xaa 0x00 0x00 0x00    /* jmp draw_packed_emit */ \
    /* draw_packed_bright_run_2: */ \
    "mov eax, dword ptr [ebp-4]" \
    "shr eax, 15h" \
    "and eax, 1" \
    "inc eax" \
    MOV_ECX_EAX \
    "mov eax, dword ptr [ebp-4]" \
    "shr eax, 16h" \
    "and eax, 7fh" \
    "add eax, 80h" \
    MOV_AH_AL \
    MOV_BX_AX \
    "bswap eax" \
    MOV_AX_BX \
    "mov dword ptr [ebp-10h], eax" \
    "shl dword ptr [ebp-4], 0bh" \
    "sub dword ptr [ebp-8], 0bh" \
    0xeb 0x79    /* jmp draw_packed_emit */ \
    /* draw_packed_near_run: */ \
    "mov eax, dword ptr [ebp-4]" \
    "shr eax, 19h" \
    "and eax, 7" \
    "inc eax" \
    MOV_ECX_EAX \
    "mov eax, dword ptr [ebp-4]" \
    "shr eax, 1ch" \
    "and eax, 3" \
    "mov ebx, dword ptr [ebp-10h]" \
    "inc ebx" \
    "test eax, 2" \
    "jne short draw_packed_near_run_down" \
    ADD_AL_BL \
    "jmp short draw_packed_near_run_store" \
  "draw_packed_near_run_down:" \
    SUB_AL_BL \
    "neg al" \
  "draw_packed_near_run_store:" \
    MOV_AH_AL \
    modify exact [];

void screen_draw_packed_6(void);
#pragma aux screen_draw_packed_6 = \
    MOV_BX_AX \
    "bswap eax" \
    MOV_AX_BX \
    "mov dword ptr [ebp-10h], eax" \
    "shl dword ptr [ebp-4], 7" \
    "sub dword ptr [ebp-8], 7" \
    "jmp short draw_packed_emit" \
    /* draw_packed_near_pixel: */ \
    "mov ecx, 1" \
    "mov eax, dword ptr [ebp-4]" \
    "shr eax, 1ch" \
    "and eax, 7" \
    "mov ebx, dword ptr [ebp-10h]" \
    "test eax, 4" \
    "jne short draw_packed_near_pixel_down" \
    "inc ebx" \
    ADD_AL_BL \
    "jmp short draw_packed_near_pixel_store" \
  "draw_packed_near_pixel_down:" \
    "dec ebx" \
    "and eax, 3" \
    SUB_AL_BL \
    "neg al" \
  "draw_packed_near_pixel_store:" \
    MOV_AH_AL \
    MOV_BX_AX \
    "bswap eax" \
    MOV_AX_BX \
    "mov dword ptr [ebp-10h], eax" \
    "shl dword ptr [ebp-4], 4" \
    "sub dword ptr [ebp-8], 4" \
    /* ECX = length: does it end inside this row, with it, or behind it? */ \
  "draw_packed_emit:" \
    "mov eax, dword ptr [ebp-10h]" \
    "mov ebx, dword ptr [ebp-20h]" \
    SUB_EBX_ECX \
    0x7c 0x43    /* jl draw_packed_crosses_row */ \
    0x74 0x19    /* je draw_packed_ends_row */ \
    "mov dword ptr [ebp-20h], ebx" \
    "cmp eax, dword ptr [ebp-14h]" \
    0x75 0x07    /* jne draw_packed_inside */ \
    ADD_EDI_ECX \
    0xe9 0x68 0xfe 0xff 0xff    /* jmp draw_packed_next_code */ \
    modify exact [];

void screen_draw_packed_7(void *next);
#pragma aux screen_draw_packed_7 = \
    /* draw_packed_inside: */ \
    /* the argument: push offset draw_packed_next_code */ \
    "jmp rle_fill_run_exact" \
    parm routine [] modify exact [];

void screen_draw_packed_8(void);
#pragma aux screen_draw_packed_8 = \
  "draw_packed_ends_row:" \
    "mov ebx, dword ptr [ebp+10h]" \
    "mov dword ptr [ebp-20h], ebx" \
    "cmp eax, dword ptr [ebp-14h]" \
    "je short draw_packed_next_row" \
    "call rle_fill_run_exact" \
  "draw_packed_next_row:" \
    "dec dword ptr [ebp-18h]" \
    0x7e 0x5a    /* jle draw_packed_done */ \
    "mov edi, dword ptr [ebp-1ch]" \
    "add edi, 4" \
    "mov dword ptr [ebp-1ch], edi" \
    "mov edi, dword ptr [edi]" \
    "add edi, dword ptr [ebp+8]" \
    0xe9 0x36 0xfe 0xff 0xff    /* jmp draw_packed_next_code */ \
  "draw_packed_crosses_row:" \
    ADD_EBX_ECX \
    SUB_ECX_EBX \
    "xchg ebx, ecx" \
    "cmp eax, dword ptr [ebp-14h]" \
    "je short draw_packed_rest_of_run" \
    "call rle_fill_run_exact" \
  "draw_packed_rest_of_run:" \
    MOV_ECX_EBX \
    "dec dword ptr [ebp-18h]" \
    0x7e 0x30    /* jle draw_packed_done */ \
    "mov ebx, dword ptr [ebp-1ch]" \
    "add ebx, 4" \
    "mov dword ptr [ebp-1ch], ebx" \
    "mov edi, dword ptr [ebx]" \
    "add edi, dword ptr [ebp+8]" \
    "mov ebx, dword ptr [ebp+10h]" \
    SUB_EBX_ECX \
    "jl short draw_packed_crosses_row" \
    "je short draw_packed_ends_row" \
    "mov dword ptr [ebp-20h], ebx" \
    "cmp eax, dword ptr [ebp-14h]" \
    0x75 0x07    /* jne draw_packed_rest_inside */ \
    ADD_EDI_ECX \
    0xe9 0xf9 0xfd 0xff 0xff    /* jmp draw_packed_next_code */ \
    modify exact [];

void screen_draw_packed_9(void *next);
#pragma aux screen_draw_packed_9 = \
    /* draw_packed_rest_inside: */ \
    /* the argument: push offset draw_packed_next_code */ \
    "jmp rle_fill_run_exact" \
    parm routine [] modify exact [];

void screen_draw_packed_10(void);
#pragma aux screen_draw_packed_10 = \
    /* draw_packed_done: */ \
    "pop edi" \
    "pop esi" \
    "pop ebx" \
    "leave" \
    modify exact [];

#endif
