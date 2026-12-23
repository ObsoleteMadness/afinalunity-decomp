/** @file draw_line_asm.h
 *  @brief The original's assembly of lib/draw_line.c, lines and pixels, for the MS-DOS build (see asm_moves.h). */
#ifndef DRAW_LINE_ASM_H
#define DRAW_LINE_ASM_H
#include "asm_moves.h"

extern unsigned char *g_screen_row_table[];            /**< DOS 0x150350 address of each row */
extern int g_screen_width;                  /**< DOS 0x105340 */

/* parts of the original's routines that take their arguments in registers */
void line_draw_solid(void);
void line_draw_core(void);
void line_fill_row(void);

void screen_draw_line_1(void);
#pragma aux screen_draw_line_1 = \
    "push ebp" \
    MOV_EBP_ESP \
    "push esi" \
    "push edi" \
    "push ebx" \
    "push ds" \
    MOV_ESI_EBP \
    "add esi, 8" \
    "mov eax, dword ptr [esi]" \
    "cmp ax, word ptr [g_line_clip_left]" \
    0x7c 0x50    /* jl draw_line_done */ \
    "cmp ax, word ptr [g_line_clip_right]" \
    modify exact [];

void screen_draw_line_2(void);
#pragma aux screen_draw_line_2 = \
    "jg short draw_line_done" \
    "mov eax, dword ptr [esi+4]" \
    "cmp ax, word ptr [g_line_clip_top]" \
    "jl short draw_line_done" \
    "cmp ax, word ptr [g_line_clip_bottom]" \
    "jg short draw_line_done" \
    "mov eax, dword ptr [esi+8]" \
    "cmp ax, word ptr [g_line_clip_left]" \
    "jl short draw_line_done" \
    "cmp ax, word ptr [g_line_clip_right]" \
    "jg short draw_line_done" \
    "mov eax, dword ptr [esi+0ch]" \
    "cmp ax, word ptr [g_line_clip_top]" \
    "jl short draw_line_done" \
    "cmp ax, word ptr [g_line_clip_bottom]" \
    "jg short draw_line_done" \
    "mov al, byte ptr [esi+10h]" \
    "call line_draw_solid" \
  "draw_line_done:" \
    "pop ds" \
    "pop ebx" \
    "pop edi" \
    "pop esi" \
    "pop ebp" \
    modify exact [];

void line_draw_solid_asm(void);
#pragma aux line_draw_solid_asm = \
    "push ebp" \
    "push ebx" \
    "push esi" \
    "push edi" \
    "mov dx, ds" \
    0x66 0x8e 0xc2    /* mov es, dx */ \
    MOV_AH_AL \
    MOV_DX_AX \
    "rol edx, 10h" \
    MOV_DX_AX \
    "mov dword ptr [g_line_color], edx" \
    "call line_draw_core" \
    "pop edi" \
    "pop esi" \
    "pop ebx" \
    "pop ebp" \
    modify exact [];

void line_draw_core_1(void);
#pragma aux line_draw_core_1 = \
    "mov eax, dword ptr [esi]" \
    modify exact [];

void line_draw_core_2(void);
#pragma aux line_draw_core_2 = \
    "mov ecx, dword ptr [esi+4]" \
    "mov ebp, dword ptr [esi+8]" \
    "mov ebx, dword ptr [esi+0ch]" \
    CMP_EBX_ECX \
    "jl short line_swap_ends" \
    "jg short line_not_horizontal" \
    0xe9 0xc5 0x00 0x00 0x00    /* jmp line_horizontal */ \
    /* always downwards */ \
  "line_swap_ends:" \
    "xchg ecx, ebx" \
    "xchg ebp, eax" \
  "line_not_horizontal:" \
    CMP_EAX_EBP \
    "jne short line_sloped" \
    MOV_ESI_EAX \
    MOV_EDI_ECX \
    SUB_EBX_ECX \
    MOV_ECX_EBX \
    0xe9 0xcc 0x00 0x00 0x00    /* jmp line_vertical */ \
  "line_sloped:" \
    MOV_ESI_EBX \
    "mov edi, 1" \
    "mov edx, dword ptr [g_screen_width]" \
    XOR_EBX_EBX \
    SUB_EBP_EAX \
    "jg short line_to_right" \
    "neg ebp" \
    "neg edi" \
  "line_to_right:" \
    SUB_ESI_ECX \
    "jg short line_compare" \
    "neg esi" \
    "neg edx" \
    /* BX = 0: more rows than columns, else more columns */ \
  "line_compare:" \
    CMP_EBP_ESI \
    "jl short line_set_steps" \
    "dec ebx" \
  "line_set_steps:" \
    "mov dword ptr [g_line_step_minor], edi" \
    "mov dword ptr [g_line_step_major], edx" \
    modify exact [];

void line_draw_core_3(void);
#pragma aux line_draw_core_3 = \
    MOV_EDI_ECX \
    "mov edi, dword ptr [edi*4+g_screen_row_table]" \
    "xchg edi, eax" \
    OR_BX_BX \
    "je short line_steep" \
    "mov word ptr [g_line_pixels_left], bp" \
    "shl esi, 1" \
    MOV_ECX_ESI \
    SUB_ECX_EBP \
    "shl ebp, 1" \
  "line_column:" \
    "push eax" \
    "push edi" \
    ADD_EDI_EAX \
    "mov al, byte ptr [g_line_color]" \
    "stosb" \
    "pop edi" \
    "pop eax" \
    OR_ECX_ECX \
    "jl short line_next_column" \
    "add eax, dword ptr [g_line_step_major]" \
    SUB_ECX_EBP \
  "line_next_column:" \
    "add edi, dword ptr [g_line_step_minor]" \
    ADD_ECX_ESI \
    "dec word ptr [g_line_pixels_left]" \
    "jge short line_column" \
    "ret" \
  "line_steep:" \
    "mov word ptr [g_line_pixels_left], si" \
    modify exact [];

void line_draw_core_4(void);
#pragma aux line_draw_core_4 = \
    "shl ebp, 1" \
    MOV_ECX_EBP \
    SUB_ECX_ESI \
    "shl esi, 1" \
  "line_row:" \
    "push eax" \
    "push edi" \
    ADD_EDI_EAX \
    "mov al, byte ptr [g_line_color]" \
    "stosb" \
    "pop edi" \
    "pop eax" \
    OR_ECX_ECX \
    "jl short line_next_row" \
    "add edi, dword ptr [g_line_step_minor]" \
    SUB_ECX_ESI \
  "line_next_row:" \
    "add eax, dword ptr [g_line_step_major]" \
    ADD_ECX_EBP \
    "dec word ptr [g_line_pixels_left]" \
    "jge short line_row" \
    modify exact [];

void line_draw_core_5(void);
#pragma aux line_draw_core_5 = \
    "ret" \
    /* line_horizontal: */ \
    "mov ecx, dword ptr [esi+8]" \
    "mov ebx, dword ptr [esi]" \
    CMP_EBX_ECX \
    "jle short line_ends_sorted" \
    "xchg ecx, ebx" \
  "line_ends_sorted:" \
    "mov edi, dword ptr [esi+4]" \
    "mov edi, dword ptr [edi*4+g_screen_row_table]" \
    "call line_fill_row" \
    "ret" \
    /* line_vertical: */ \
    "inc ecx" \
    "mov edi, dword ptr [edi*4+g_screen_row_table]" \
    ADD_EDI_ESI \
    "mov edx, dword ptr [g_screen_width]" \
    "dec edx" \
    "mov al, byte ptr [g_line_color]" \
  "line_vertical_pixel:" \
    "stosb" \
    ADD_EDI_EDX \
    "dec ecx" \
    "jne short line_vertical_pixel" \
    modify exact [];

void line_fill_row_asm(void);
#pragma aux line_fill_row_asm = \
    "push ebp" \
    "push ebx" \
    "push esi" \
    "push edi" \
    "push ds" \
    "pop es" \
    "mov ebp, 3" \
    MOV_EAX_EBX \
    AND_EBX_EBP \
    "neg ebx" \
    "add ebx, 4" \
    AND_EBP_ECX \
    ADD_EDI_EAX \
    "add eax, 3" \
    CMP_EAX_ECX \
    "jl short fill_row_long" \
    "sub eax, 4" \
    SUB_ECX_EAX \
    "mov al, byte ptr [g_line_color]" \
    "rep stosb" \
    "jmp short fill_row_done" \
    /* bytes up to the first dword, dwords, bytes */ \
  "fill_row_long:" \
    "sub eax, 3" \
    "shr eax, 2" \
    "shr ecx, 2" \
    SUB_ECX_EAX \
    "xchg ecx, ebx" \
    "mov al, byte ptr [g_line_color]" \
    "rep stosb" \
    MOV_ECX_EBX \
    "dec ecx" \
    "je short fill_row_tail" \
    "mov eax, dword ptr [g_line_color]" \
    "rep stosd" \
  "fill_row_tail:" \
    MOV_ECX_EBP \
    "mov al, byte ptr [g_line_color]" \
    "rep stosb" \
  "fill_row_done:" \
    "pop edi" \
    "pop esi" \
    "pop ebx" \
    "pop ebp" \
    modify exact [];

void screen_set_clip_asm(void);
#pragma aux screen_set_clip_asm = \
    "push ebp" \
    MOV_EBP_ESP \
    "push esi" \
    "mov esi, dword ptr [ebp+8]" \
    "lodsd" \
    "mov word ptr [g_line_clip_left], ax" \
    "lodsd" \
    "mov word ptr [g_line_clip_top], ax" \
    "lodsd" \
    "mov word ptr [g_line_clip_right], ax" \
    "lodsd" \
    "mov word ptr [g_line_clip_bottom], ax" \
    "pop esi" \
    "pop ebp" \
    modify exact [];

void screen_put_pixel_asm(void);
#pragma aux screen_put_pixel_asm = \
    "push ebp" \
    MOV_EBP_ESP \
    "push ebx" \
    "push edi" \
    "mov eax, dword ptr [ebp+8]" \
    "cmp ax, word ptr [g_line_clip_left]" \
    "jl short put_pixel_done" \
    "cmp ax, word ptr [g_line_clip_right]" \
    "jg short put_pixel_done" \
    "mov ebx, dword ptr [ebp+0ch]" \
    "cmp bx, word ptr [g_line_clip_top]" \
    "jl short put_pixel_done" \
    "cmp bx, word ptr [g_line_clip_bottom]" \
    "jg short put_pixel_done" \
    "mov edi, dword ptr [ebx*4+g_screen_row_table]" \
    ADD_EDI_EAX \
    "mov al, byte ptr [ebp+10h]" \
    "stosb" \
  "put_pixel_done:" \
    "pop edi" \
    "pop ebx" \
    "pop ebp" \
    modify exact [];

void screen_draw_vline_asm(void);
#pragma aux screen_draw_vline_asm = \
    "push ebp" \
    MOV_EBP_ESP \
    "push ebx" \
    "push esi" \
    "push edi" \
    "mov ebx, dword ptr [ebp+8]" \
    "mov edi, dword ptr [ebp+0ch]" \
    "mov ecx, dword ptr [ebp+10h]" \
    "mov eax, dword ptr [ebp+14h]" \
    "push ds" \
    "pop es" \
    SUB_CX_DI \
    "inc cx" \
    "mov edi, dword ptr [edi*4+g_screen_row_table]" \
    "movzx ebx, bx" \
    ADD_EDI_EBX \
    "mov ebx, dword ptr [g_screen_width]" \
    "dec ebx" \
  "draw_vline_pixel:" \
    "stosb" \
    ADD_EDI_EBX \
    "loop draw_vline_pixel" \
    "pop edi" \
    "pop esi" \
    "pop ebx" \
    "pop ebp" \
    modify exact [];

void screen_draw_hline_asm(void);
#pragma aux screen_draw_hline_asm = \
    "push ebp" \
    MOV_EBP_ESP \
    "push ebx" \
    "push esi" \
    "push edi" \
    "mov edi, dword ptr [ebp+8]" \
    "mov ebx, dword ptr [ebp+0ch]" \
    "mov ecx, dword ptr [ebp+10h]" \
    "mov al, byte ptr [ebp+14h]" \
    "push ds" \
    "pop es" \
    MOV_AH_AL \
    "push ax" \
    "push ax" \
    "pop eax" \
    "movzx edi, di" \
    "mov edi, dword ptr [edi*4+g_screen_row_table]" \
    "movzx ebx, bx" \
    ADD_EDI_EBX \
    SUB_CX_BX \
    "movsx ecx, cx" \
    "inc ecx" \
    "push ecx" \
    "shr ecx, 2" \
    "rep stosd" \
    "pop ecx" \
    "and ecx, 3" \
    "rep stosb" \
    "pop edi" \
    "pop esi" \
    "pop ebx" \
    "pop ebp" \
    modify exact [];

#endif
