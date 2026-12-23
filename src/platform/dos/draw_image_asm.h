/** @file draw_image_asm.h
 *  @brief The original's assembly of lib/draw_image.c, copying pictures, for the MS-DOS build (see asm_moves.h). */
#ifndef DRAW_IMAGE_ASM_H
#define DRAW_IMAGE_ASM_H
#include "asm_moves.h"

extern unsigned char *g_frame_buffer;       /**< DOS 0x10534c */
extern int g_screen_page_size;              /**< DOS 0x105348 */
extern unsigned char *g_screen_row_table[];            /**< DOS 0x150350 address of each row */
extern int g_screen_width;                  /**< DOS 0x105340 */

/* parts of the original's routines that take their arguments in registers */
void blit_clip(void);
void blit_copy_transparent(void);
void blit_copy_opaque(void);
void scaled_draw(void);
void scaled_setup(void);
void scaled_blit(void);
void scaled_skip_steps(void);
void scaled_fill_steps(void);

void screen_draw_image_clipped_asm(void);
#pragma aux screen_draw_image_clipped_asm = \
    "push ebp" \
    MOV_EBP_ESP \
    "push ebx" \
    "push esi" \
    "push edi" \
    "movsx ebx, word ptr [ebp+8]" \
    "movsx edi, word ptr [ebp+0ch]" \
    "mov esi, dword ptr [ebp+10h]" \
    "call blit_clip" \
    "jb short draw_clipped_done" \
    "add esi, 4" \
    "movsx ecx, word ptr [g_blit_source_offset]" \
    "lea esi, [ecx+esi]" \
    "movsx ebp, word ptr [g_blit_visible_width]" \
    "mov cx, word ptr [g_blit_visible_rows]" \
    "movsx edx, word ptr [g_blit_row_skip]" \
    "call blit_copy_transparent" \
  "draw_clipped_done:" \
    "pop edi" \
    "pop esi" \
    "pop ebx" \
    "pop ebp" \
    modify exact [];

void blit_clip_1(void);
#pragma aux blit_clip_1 = \
    "mov word ptr [g_blit_source_offset], 0" \
    "movsx eax, word ptr [esi]" \
    "shr eax, 1" \
    MOV_EDX_EBX \
    SUB_EDX_EAX \
    "mov ax, word ptr [esi]" \
    ADD_EAX_EDX \
    "cmp dx, word ptr [g_blit_clip_right]" \
    "jle short blit_clip_starts_before_right" \
    0xe9 0x11 0x01 0x00 0x00    /* jmp blit_clip_invisible */ \
  "blit_clip_starts_before_right:" \
    "cmp ax, word ptr [g_blit_clip_left]" \
    "jge short blit_clip_columns_in_range" \
    0xe9 0x03 0x01 0x00 0x00    /* jmp blit_clip_invisible */ \
  "blit_clip_columns_in_range:" \
    "mov word ptr [g_blit_left], dx" \
    modify exact [];

void blit_clip_2(void);
#pragma aux blit_clip_2 = \
    "mov word ptr [g_blit_right], ax" \
    "mov ax, word ptr [esi+2]" \
    "shr eax, 1" \
    MOV_EDX_EDI \
    SUB_EDX_EAX \
    "mov ax, word ptr [esi+2]" \
    ADD_EAX_EDX \
    "cmp dx, word ptr [g_blit_clip_bottom]" \
    "jle short blit_clip_starts_above_bottom" \
    0xe9 0xd8 0x00 0x00 0x00    /* jmp blit_clip_invisible */ \
  "blit_clip_starts_above_bottom:" \
    "cmp ax, word ptr [g_blit_clip_top]" \
    "jge short blit_clip_rows_in_range" \
    0xe9 0xca 0x00 0x00 0x00    /* jmp blit_clip_invisible */ \
    /* left edge: how many columns are cut off */ \
  "blit_clip_rows_in_range:" \
    "mov word ptr [g_blit_top], dx" \
    modify exact [];

void blit_clip_3(void);
#pragma aux blit_clip_3 = \
    "mov word ptr [g_blit_bottom], ax" \
    "mov ax, word ptr [g_blit_clip_left]" \
    "sub ax, word ptr [g_blit_left]" \
    "jge short blit_clip_cut_left" \
    "mov bx, word ptr [g_blit_left]" \
    SUB_EAX_EAX \
    "jmp short blit_clip_cut_right" \
    /* the product with the height is thrown away (sic) */ \
  "blit_clip_cut_left:" \
    "mov bx, word ptr [g_blit_clip_left]" \
    "add word ptr [g_blit_source_offset], ax" \
    "push ax" \
    "mov dx, word ptr [esi+2]" \
    "mul dx" \
    "pop ax" \
  "blit_clip_cut_right:" \
    "mov dx, word ptr [g_blit_right]" \
    modify exact [];

void blit_clip_4(void);
#pragma aux blit_clip_4 = \
    "sub dx, word ptr [g_blit_clip_right]" \
    "dec dx" \
    "jge short blit_clip_columns_known" \
    SUB_EDX_EDX \
    /* AX = columns cut off left and right, DX = columns left */ \
  "blit_clip_columns_known:" \
    ADD_AX_DX \
    "mov dx, word ptr [esi]" \
    SUB_DX_AX \
    "jg short blit_clip_cut_top" \
    0xeb 0x69    /* jmp blit_clip_invisible */ \
  "blit_clip_cut_top:" \
    "mov word ptr [g_blit_row_skip], ax" \
    "mov word ptr [g_blit_visible_width], dx" \
    "mov cx, word ptr [esi+2]" \
    "mov di, word ptr [g_blit_top]" \
    "mov ax, word ptr [g_blit_clip_top]" \
    modify exact [];

void blit_clip_5(void);
#pragma aux blit_clip_5 = \
    SUB_AX_DI \
    "jle short blit_clip_cut_bottom" \
    SUB_CX_AX \
    "mov dx, word ptr [esi]" \
    "mul dx" \
    "add word ptr [g_blit_source_offset], ax" \
    "mov di, word ptr [g_blit_clip_top]" \
  "blit_clip_cut_bottom:" \
    "mov ax, word ptr [g_blit_bottom]" \
    "dec ax" \
    "sub ax, word ptr [g_blit_clip_bottom]" \
    "jle short blit_clip_rows_known" \
    SUB_CX_AX \
  "blit_clip_rows_known:" \
    "mov ax, word ptr [esi+2]" \
    SUB_AX_CX \
    OR_CX_CX \
    "jle short blit_clip_invisible" \
    "mov word ptr [g_blit_visible_rows], cx" \
    "movsx edi, di" \
    "movsx ebx, bx" \
    "clc" \
    "ret" \
  "blit_clip_invisible:" \
    "movsx edi, di" \
    "movsx ebx, bx" \
    "stc" \
    modify exact [];

void blit_copy_transparent_asm(void);
#pragma aux blit_copy_transparent_asm = \
    "push edx" \
    "ror ebp, 10h" \
    OR_ECX_EBP \
    "ror ebp, 10h" \
    "mov edi, dword ptr [edi*4+g_screen_row_table]" \
    "lea edi, [ebx+edi]" \
    XOR_EAX_EAX \
    MOV_EBX_EBP \
    MOV_EAX_EBP \
    "sub eax, dword ptr [g_screen_width]" \
    "neg eax" \
    "push eax" \
    "mov al, byte ptr [g_blit_transparent_color]" \
    MOV_AH_AL \
    "push ebp" \
  "blit_transparent_pixel:" \
    "cmp ah, byte ptr [esi]" \
    "je short blit_transparent_skip_pixel" \
    "movsb" \
    "dec ebp" \
    "jg short blit_transparent_pixel" \
    MOV_EBP_ESP \
    "add esi, dword ptr [ebp+8]" \
    "add edi, dword ptr [ebp+4]" \
    "mov ebp, dword ptr [ebp]" \
    "dec cx" \
    "jne short blit_transparent_pixel" \
    "jmp short blit_transparent_done" \
    /* transparent: step over it */ \
  "blit_transparent_skip_pixel:" \
    "inc esi" \
    "inc edi" \
    "dec ebp" \
    "jg short blit_transparent_pixel" \
    MOV_EBP_ESP \
    "add esi, dword ptr [ebp+8]" \
    "add edi, dword ptr [ebp+4]" \
    "mov ebp, dword ptr [ebp]" \
    "dec cx" \
    "jne short blit_transparent_pixel" \
  "blit_transparent_done:" \
    "pop ebp" \
    "pop eax" \
    "pop edx" \
    modify exact [];

void screen_draw_image_asm(void);
#pragma aux screen_draw_image_asm = \
    "push ebp" \
    MOV_EBP_ESP \
    "push ebx" \
    "push esi" \
    "push edi" \
    "movsx ebx, word ptr [ebp+8]" \
    "movsx edi, word ptr [ebp+0ch]" \
    "mov esi, dword ptr [ebp+10h]" \
    "call blit_copy_opaque" \
    "pop edi" \
    "pop esi" \
    "pop ebx" \
    "pop ebp" \
    modify exact [];

void blit_copy_opaque_asm(void);
#pragma aux blit_copy_opaque_asm = \
    "lodsd" \
    "movzx ebp, ax" \
    MOV_ECX_EAX \
    "rol ecx, 10h" \
    "movzx ecx, cx" \
    "mov edi, dword ptr [edi*4+g_screen_row_table]" \
    "lea edi, [ebx+edi]" \
    MOV_EAX_EBP \
    "sub eax, dword ptr [g_screen_width]" \
    "neg eax" \
    MOV_EBX_ECX \
    MOV_EDX_EBP \
    "sar ebp, 2" \
    "and edx, 3" \
    /* whole dwords, then the 0-3 bytes left */ \
  "blit_opaque_row:" \
    MOV_ECX_EBP \
    "rep movsd" \
    MOV_ECX_EDX \
    "rep movsb" \
    "lea edi, [eax+edi]" \
    "dec ebx" \
    "jne short blit_opaque_row" \
    modify exact [];

void screen_draw_scaled_asm(void);
#pragma aux screen_draw_scaled_asm = \
    "push ebp" \
    MOV_EBP_ESP \
    "push ebx" \
    "push esi" \
    "push edi" \
    "mov eax, dword ptr [ebp+10h]" \
    "add eax, 4" \
    "mov dword ptr [g_scaled_source], eax" \
    "mov esi, dword ptr [ebp+10h]" \
    "push esi" \
    "mov bx, word ptr [ebp+8]" \
    "mov di, word ptr [ebp+0ch]" \
    "lodsw" \
    MOV_ECX_EAX \
    "lodsw" \
    "push dword ptr [ebp+20h]" \
    "push dword ptr [ebp+1ch]" \
    "push eax" \
    "push ecx" \
    "push dword ptr [ebp+18h]" \
    "push edi" \
    "push ebx" \
    "call scaled_draw" \
    "add esp, 20h" \
    "pop edi" \
    "pop esi" \
    "pop ebx" \
    "pop ebp" \
    modify exact [];

void scaled_draw_1(void);
#pragma aux scaled_draw_1 = \
    "push ebp" \
    MOV_EBP_ESP \
    "movsx ebx, word ptr [ebp+10h]" \
    "movsx eax, word ptr [ebp+14h]" \
    "mov word ptr [g_scaled_src_width], ax" \
    "mul ebx" \
    "mov dword ptr [g_scaled_width_256], eax" \
    "movsx eax, word ptr [ebp+18h]" \
    "mov word ptr [g_scaled_src_height], ax" \
    "mul ebx" \
    "mov dword ptr [g_scaled_height_256], eax" \
    "mov ecx, 100h" \
    "mov edi, dword ptr [ebp+24h]" \
    modify exact [];

void scaled_draw_2(void);
#pragma aux scaled_draw_2 = \
    "movsx eax, word ptr [ebp+8]" \
    "movsx ebx, word ptr [ebp+0ch]" \
    "movsx edx, word ptr [ebp+1ch]" \
    "movsx ebp, word ptr [ebp+20h]" \
    "call scaled_setup" \
    "jb short scaled_draw_done" \
    "mov esi, dword ptr [g_scaled_source]" \
    "movsx ecx, word ptr [g_scaled_visible_height]" \
    "movsx ebp, word ptr [g_scaled_visible_width]" \
    "movsx ebx, word ptr [g_scaled_x]" \
    "movsx edi, word ptr [g_scaled_y]" \
    "mov eax, offset g_scaled_col_steps" \
    "mov edx, offset g_scaled_row_steps" \
    "call scaled_blit" \
  "scaled_draw_done:" \
    "pop ebp" \
    modify exact [];

void scaled_setup_1(void);
#pragma aux scaled_setup_1 = \
    "mov word ptr [g_scaled_x], ax" \
    "mov word ptr [g_scaled_y], bx" \
    "mov word ptr [g_scaled_origin_x], dx" \
    "mov word ptr [g_scaled_origin_y], bp" \
    modify exact [];

void scaled_setup_2(void);
#pragma aux scaled_setup_2 = \
    "mov eax, dword ptr [g_scaled_width_256]" \
    "cdq" \
    "div ecx" \
    "cmp ax, 7fffh" \
    "je short scaled_setup_reject" \
    "mov word ptr [g_scaled_visible_width], ax" \
    "mov word ptr [g_scaled_width], ax" \
    "mov eax, dword ptr [g_scaled_height_256]" \
    "cdq" \
    "div ecx" \
    "cmp ax, 7fffh" \
    "je short scaled_setup_reject" \
    "mov word ptr [g_scaled_visible_height], ax" \
    "mov word ptr [g_scaled_height], ax" \
    "jmp short scaled_setup_place" \
  "scaled_setup_reject:" \
    0xe9 0xe7 0x01 0x00 0x00    /* jmp scaled_setup_invisible */ \
    /* screen position = x + origin * scaled size / source size */ \
  "scaled_setup_place:" \
    "movsx ebx, word ptr [g_scaled_x]" \
    modify exact [];

void scaled_setup_3(void);
#pragma aux scaled_setup_3 = \
    "movsx ebp, word ptr [g_scaled_visible_width]" \
    "movsx esi, word ptr [g_scaled_src_width]" \
    "movsx eax, word ptr [g_scaled_origin_x]" \
    "imul ebp" \
    "idiv esi" \
    ADD_EBX_EAX \
    "cmp bx, word ptr [g_blit_clip_right]" \
    0x7f 0xd0    /* jg scaled_setup_reject */ \
    MOV_EAX_EBP \
    ADD_EAX_EBX \
    "cmp ax, word ptr [g_blit_clip_left]" \
    modify exact [];

void scaled_setup_4(void);
#pragma aux scaled_setup_4 = \
    0x7e 0xc3    /* jle scaled_setup_reject */ \
    "movsx edi, word ptr [g_scaled_y]" \
    "movsx ecx, word ptr [g_scaled_visible_height]" \
    "movsx esi, word ptr [g_scaled_src_height]" \
    "movsx eax, word ptr [g_scaled_origin_y]" \
    "imul ecx" \
    "idiv esi" \
    ADD_EDI_EAX \
    "cmp di, word ptr [g_blit_clip_bottom]" \
    0x7d 0x98    /* jge scaled_setup_reject */ \
    "lea eax, [edi+ecx]" \
    "cmp ax, word ptr [g_blit_clip_top]" \
    0x7e 0x8c    /* jle scaled_setup_reject */ \
    "mov word ptr [g_scaled_skip_cols], 0" \
    modify exact [];

void scaled_setup_5(void);
#pragma aux scaled_setup_5 = \
    "mov word ptr [g_scaled_skip_rows], 0" \
    "mov edx, offset g_scaled_col_steps" \
    "cmp bx, word ptr [g_blit_clip_left]" \
    "jge short scaled_setup_left_done" \
    "mov ax, word ptr [g_blit_clip_left]" \
    SUB_EAX_EBX \
    SUB_EBP_EAX \
    "mov word ptr [g_scaled_visible_width], bp" \
    "mov word ptr [g_scaled_skip_cols], ax" \
    "lea edx, [edx+eax*2]" \
    "movsx ebx, word ptr [g_blit_clip_left]" \
  "scaled_setup_left_done:" \
    "mov word ptr [g_scaled_x], bx" \
    modify exact [];

void scaled_setup_6(void);
#pragma aux scaled_setup_6 = \
    "mov dword ptr [g_scaled_first_col_step], edx" \
    "lea eax, [ebp+ebx]" \
    "cmp ax, word ptr [g_blit_clip_right]" \
    "jle short scaled_setup_right_done" \
    "sub ax, word ptr [g_blit_clip_right]" \
    "cwde" \
    SUB_EBP_EAX \
    "inc ebp" \
    "mov word ptr [g_scaled_visible_width], bp" \
  "scaled_setup_right_done:" \
    "mov edx, offset g_scaled_row_steps" \
    modify exact [];

void scaled_setup_7(void);
#pragma aux scaled_setup_7 = \
    "cmp di, word ptr [g_blit_clip_top]" \
    "jge short scaled_setup_top_done" \
    "movsx eax, word ptr [g_blit_clip_top]" \
    SUB_EAX_EDI \
    SUB_ECX_EAX \
    "mov word ptr [g_scaled_skip_rows], ax" \
    "lea edx, [edx+eax*2]" \
    "mov word ptr [g_scaled_visible_height], cx" \
    "movsx edi, word ptr [g_blit_clip_top]" \
    /* EAX is always 0 here: a removed feature */ \
  "scaled_setup_top_done:" \
    XOR_EAX_EAX \
    modify exact [];

void scaled_setup_8(void);
#pragma aux scaled_setup_8 = \
    OR_EAX_EAX \
    "je short scaled_setup_rows_offset_done" \
    CMP_AX_CX \
    0x0f 0x8d 0xcc 0x00 0x00 0x00    /* jge scaled_setup_invisible */ \
    "add word ptr [g_scaled_skip_rows], ax" \
    SUB_ECX_EAX \
    "lea edi, [eax+edi]" \
    "mov word ptr [g_scaled_visible_height], cx" \
    "lea edx, [eax+edx]" \
  "scaled_setup_rows_offset_done:" \
    "mov word ptr [g_scaled_y], di" \
    modify exact [];

void scaled_setup_9(void);
#pragma aux scaled_setup_9 = \
    "mov dword ptr [g_scaled_first_row_step], edx" \
    "lea eax, [edi+ecx]" \
    "cmp ax, word ptr [g_blit_clip_bottom]" \
    "jle short scaled_setup_fill_tables" \
    "sub ax, word ptr [g_blit_clip_bottom]" \
    SUB_CX_AX \
    "mov word ptr [g_scaled_visible_height], cx" \
    /* first run over the hidden steps, then store the visible ones */ \
  "scaled_setup_fill_tables:" \
    "movsx ebx, word ptr [g_scaled_src_width]" \
    modify exact [];

void scaled_setup_10(void);
#pragma aux scaled_setup_10 = \
    "movsx edx, word ptr [g_scaled_width]" \
    "movsx ecx, word ptr [g_scaled_skip_cols]" \
    "mov esi, 1" \
    "call scaled_skip_steps" \
    "mov edi, offset g_scaled_col_steps" \
    "movsx ebx, word ptr [g_scaled_src_width]" \
    "movsx edx, word ptr [g_scaled_width]" \
    "movsx ecx, word ptr [g_scaled_visible_width]" \
    "mov esi, 1" \
    "call scaled_fill_steps" \
    "movsx ebx, word ptr [g_scaled_src_height]" \
    modify exact [];

void scaled_setup_11(void);
#pragma aux scaled_setup_11 = \
    "movsx edx, word ptr [g_scaled_height]" \
    "movsx ecx, word ptr [g_scaled_skip_rows]" \
    "movsx esi, word ptr [g_scaled_src_width]" \
    "call scaled_skip_steps" \
    "mov edi, offset g_scaled_row_steps" \
    "movsx ebx, word ptr [g_scaled_src_height]" \
    "movsx edx, word ptr [g_scaled_height]" \
    "movsx ecx, word ptr [g_scaled_visible_height]" \
    "movsx esi, word ptr [g_scaled_src_width]" \
    "call scaled_fill_steps" \
    "clc" \
    "ret" \
    /* scaled_setup_invisible: */ \
    "stc" \
    modify exact [];

void scaled_blit_1(void);
#pragma aux scaled_blit_1 = \
    "mov dword ptr [g_scaled_row_start], esi" \
    "mov dword ptr [g_scaled_first_col_step], eax" \
    "mov dword ptr [g_scaled_first_row_step], edx" \
    "mov edi, dword ptr [edi*4+g_screen_row_table]" \
    MOV_EAX_EBX \
    "lea edi, [ebx+edi]" \
    modify exact [];

void scaled_blit_2(void);
#pragma aux scaled_blit_2 = \
    "mov ah, 0dh"    /* the transparent colour */ \
    "mov esi, dword ptr [g_scaled_first_col_step]" \
    "mov edx, dword ptr [g_scaled_first_row_step]" \
    "xchg ecx, ebp" \
    "push esi" \
    "push eax" \
    "push edx" \
    "push ebp" \
    "push edi" \
  "scaled_blit_column:" \
    "movzx esi, word ptr [esi]" \
    /* source = pixels + column step + row step */ \
  "scaled_blit_pixel:" \
    MOV_EBX_EDX \
    "movzx ebx, word ptr [ebx]" \
    ADD_EBX_ESI \
    "add ebx, dword ptr [g_scaled_row_start]" \
    "mov bl, byte ptr [ebx]" \
    "cmp bl, ah" \
    "je short scaled_blit_next_row" \
    "mov byte ptr [edi], bl" \
  "scaled_blit_next_row:" \
    "add edi, dword ptr [g_screen_width]" \
    "add edx, 2" \
    "dec ebp" \
    "jg short scaled_blit_pixel" \
    MOV_EBP_ESP \
    "mov edi, dword ptr [ebp]" \
    "inc edi" \
    "mov dword ptr [ebp], edi" \
    "mov edx, dword ptr [ebp+8]" \
    "mov esi, dword ptr [ebp+10h]" \
    "add esi, 2" \
    "mov dword ptr [ebp+10h], esi" \
    "mov ebp, dword ptr [ebp+4]" \
    "dec ecx" \
    "jne short scaled_blit_column" \
    "add esp, 14h" \
    modify exact [];

void scaled_skip_steps_asm(void);
#pragma aux scaled_skip_steps_asm = \
    SUB_AX_AX \
    0x67 0xe3 0x14    /* jcxz skip_steps_done */ \
    MOV_BP_DX \
  "skip_steps_step:" \
    SUB_DX_BX \
    "jg short skip_steps_next" \
    /* the source moves on by one or more units */ \
  "skip_steps_advance:" \
    ADD_AX_SI \
    ADD_DX_BP \
    "jl short skip_steps_advance" \
  "skip_steps_next:" \
    "dec cx" \
    "jne short skip_steps_step" \
    modify exact [];

void scaled_fill_steps_asm(void);
#pragma aux scaled_fill_steps_asm = \
    MOV_BP_DX \
  "fill_steps_step:" \
    "stosw" \
    SUB_DX_BX \
    "jg short fill_steps_next" \
  "fill_steps_advance:" \
    ADD_AX_SI \
    ADD_DX_BP \
    "jl short fill_steps_advance" \
  "fill_steps_next:" \
    "dec cx" \
    "jne short fill_steps_step" \
    modify exact [];

void blit_set_transparent_color_asm(void);
#pragma aux blit_set_transparent_color_asm = \
    "push ebp" \
    MOV_EBP_ESP \
    "mov al, byte ptr [ebp+8]" \
    "mov byte ptr [g_blit_transparent_color], al" \
    "pop ebp" \
    modify exact [];

void screen_grab_rect_1(void);
#pragma aux screen_grab_rect_1 = \
    "push ebp" \
    modify exact [];

void screen_grab_rect_2(void);
#pragma aux screen_grab_rect_2 = \
    MOV_EBP_ESP \
    "push ebx" \
    "push esi" \
    "push edi" \
    "mov eax, dword ptr [ebp+1ch]" \
    "imul eax, dword ptr [g_screen_page_size]" \
    "movsx esi, word ptr [ebp+0ch]" \
    "mov esi, dword ptr [esi*4+g_screen_row_table]" \
    ADD_ESI_EAX \
    "movsx edi, word ptr [ebp+8]" \
    ADD_ESI_EDI \
    "movsx ebx, word ptr [ebp+14h]" \
    "mov edi, dword ptr [ebp+18h]" \
    "movsx ebp, word ptr [ebp+10h]" \
    "mov eax, dword ptr [g_screen_width]" \
    SUB_EAX_EBP \
    MOV_EDX_EBP \
    "shr edx, 2" \
    "and ebp, 3" \
    "jne short grab_rect_mixed_row" \
    /* the width is a multiple of four */ \
  "grab_rect_dword_row:" \
    MOV_ECX_EDX \
    "rep movsd" \
    ADD_ESI_EAX \
    "dec ebx" \
    "jne short grab_rect_dword_row" \
    "pop edi" \
    "pop esi" \
    "pop ebx" \
    "pop ebp" \
    "ret" \
  "grab_rect_mixed_row:" \
    MOV_ECX_EDX \
    "rep movsd" \
    MOV_ECX_EBP \
    "rep movsb" \
    ADD_ESI_EAX \
    "dec ebx" \
    "jne short grab_rect_mixed_row" \
    "pop edi" \
    "pop esi" \
    "pop ebx" \
    "pop ebp" \
    modify exact [];

void image_to_masked_words_asm(void);
#pragma aux image_to_masked_words_asm = \
    "push ebp" \
    MOV_EBP_ESP \
    "push esi" \
    "push edi" \
    "mov esi, dword ptr [ebp+8]" \
    "mov edi, dword ptr [ebp+0ch]" \
    "lodsw" \
    "movzx edx, ax" \
    "lodsw" \
    "movzx ecx, ax" \
  "to_words_row:" \
    "push ecx" \
    MOV_ECX_EDX \
  "to_words_pixel:" \
    XOR_AX_AX \
    "lodsb" \
    "cmp al, 0dh"    /* the transparent colour */ \
    "jne short to_words_store" \
    "mov ax, 0ff00h" \
  "to_words_store:" \
    "xchg ah, al" \
    "stosw" \
    "loop to_words_pixel" \
    "pop ecx" \
    "loop to_words_row" \
    "pop edi" \
    "pop esi" \
    "pop ebp" \
    modify exact [];

void screen_draw_transparent_1(void);
#pragma aux screen_draw_transparent_1 = \
    "push ebp" \
    MOV_EBP_ESP \
    "sub esp, 18h" \
    "push edi" \
    "push esi" \
    "push ebx" \
    "mov eax, dword ptr [ebp+10h]" \
    "lea esi, [eax+4]" \
    "movsx ecx, word ptr [eax]" \
    "mov edi, dword ptr [g_screen_width]" \
    SUB_EDI_ECX \
    "mov dword ptr [ebp-8], edi" \
    "mov edx, dword ptr [ebp+0ch]" \
    "imul edx, dword ptr [g_screen_width]" \
    "add edx, dword ptr [g_frame_buffer]" \
    "add edx, dword ptr [ebp+8]" \
    "movsx eax, word ptr [eax+2]" \
    "mov dword ptr [ebp-0ch], eax" \
    "mov dword ptr [ebp-10h], ecx" \
    MOV_EDI_ECX \
    modify exact [];

void screen_draw_transparent_2(void);
#pragma aux screen_draw_transparent_2 = \
    "add edi, 0fffffffdh" \
    "mov dword ptr [ebp-14h], edi" \
    "mov dword ptr [ebp-4], 0" \
    "cmp dword ptr [ebp-4], eax" \
    0x0f 0x8d 0xdc 0x00 0x00 0x00    /* jge transparent_done */ \
    /* transparent_row: */ \
    "mov dword ptr [ebp-18h], 0" \
    "jmp short transparent_next_four" \
    /* ECX = pixels XOR 0d0d0d0dh: a byte of 0 is a transparent pixel */ \
  "transparent_four:" \
    "add dword ptr [ebp-18h], 4" \
    "mov ebx, dword ptr [esi]" \
    "add esi, 4" \
    MOV_ECX_EBX \
    "xor ecx, 0d0d0d0dh"    /* the transparent colour, four times */ \
    "je short transparent_four_done" \
    "test cl, cl" \
    "sete al" \
    "test al, al" \
    0x75 0x67    /* jne transparent_first_clear */ \
    "test ch, 0ffh" \
    0x74 0x7d    /* je transparent_second_clear */ \
    "test ecx, 0ff0000h" \
    0x74 0x7c    /* je transparent_third_clear */ \
    "test ecx, 0ff000000h" \
    0x0f 0x84 0x8b 0x00 0x00 0x00    /* je transparent_fourth_clear */ \
    "mov dword ptr [edx], ebx" \
  "transparent_four_done:" \
    "add edx, 4" \
  "transparent_next_four:" \
    "mov edi, dword ptr [ebp-14h]" \
    "cmp dword ptr [ebp-18h], edi" \
    "jl short transparent_four" \
    modify exact [];

void screen_draw_transparent_3(void);
#pragma aux screen_draw_transparent_3 = \
    "mov eax, dword ptr [ebp-10h]" \
    "sub eax, dword ptr [ebp-18h]" \
    "dec eax" \
    "je short transparent_last_1" \
    "dec eax" \
    "je short transparent_last_2" \
    "dec eax" \
    "jne short transparent_next_row" \
    "mov al, byte ptr [esi]" \
    "cmp al, 0dh"    /* the transparent colour */ \
    "je short transparent_last_3_done" \
    "mov byte ptr [edx], al" \
  "transparent_last_3_done:" \
    "inc edx" \
    "inc esi" \
  "transparent_last_2:" \
    "mov al, byte ptr [esi]" \
    "cmp al, 0dh"    /* the transparent colour */ \
    "je short transparent_last_2_done" \
    "mov byte ptr [edx], al" \
  "transparent_last_2_done:" \
    "inc edx" \
    "inc esi" \
  "transparent_last_1:" \
    "mov al, byte ptr [esi]" \
    "cmp al, 0dh"    /* the transparent colour */ \
    "je short transparent_last_1_done" \
    "mov byte ptr [edx], al" \
  "transparent_last_1_done:" \
    "inc edx" \
    "inc esi" \
  "transparent_next_row:" \
    "add edx, dword ptr [ebp-8]" \
    "inc dword ptr [ebp-4]" \
    "mov edi, dword ptr [ebp-0ch]" \
    "cmp dword ptr [ebp-4], edi" \
    0x0f 0x8c 0x76 0xff 0xff 0xff    /* jl transparent_row */ \
    modify exact [];

void screen_draw_transparent_4(void);
#pragma aux screen_draw_transparent_4 = \
    "jmp short transparent_done" \
    /* the first of the four is transparent */ \
    /* transparent_first_clear: */ \
    "inc edx" \
    "test ch, 0ffh" \
    "je short transparent_second_done" \
    "mov byte ptr [edx], bh" \
  "transparent_second_done:" \
    "inc edx" \
  "transparent_third:" \
    "test ecx, 0ff0000h" \
    "je short transparent_third_done" \
    MOV_EAX_EBX \
    "shr eax, 10h" \
    "mov byte ptr [edx], al" \
  "transparent_third_done:" \
    "inc edx" \
    "jmp short transparent_fourth" \
    /* transparent_second_clear: */ \
    "mov byte ptr [edx], bl" \
    "add edx, 2" \
    "jmp short transparent_third" \
    /* transparent_third_clear: */ \
    "mov word ptr [edx], bx" \
    "add edx, 3" \
  "transparent_fourth:" \
    "test ecx, 0ff000000h" \
    "je short transparent_fourth_done" \
    MOV_EAX_EBX \
    "shr eax, 18h" \
    "mov byte ptr [edx], al" \
  "transparent_fourth_done:" \
    "inc edx" \
    0xe9 0x7a 0xff 0xff 0xff    /* jmp transparent_next_four */ \
    /* transparent_fourth_clear: */ \
    "mov word ptr [edx], bx" \
    "add edx, 2" \
    "shr ebx, 10h" \
    "mov byte ptr [edx], bl" \
    "add edx, 2" \
    0xe9 0x67 0xff 0xff 0xff    /* jmp transparent_next_four */ \
  "transparent_done:" \
    "pop ebx" \
    "pop esi" \
    "pop edi" \
    MOV_ESP_EBP \
    "pop ebp" \
    modify exact [];

#endif
