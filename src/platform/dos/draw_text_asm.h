/** @file draw_text_asm.h
 *  @brief The original's assembly of lib/draw_text.c, text, for the MS-DOS build (see asm_moves.h). */
#ifndef DRAW_TEXT_ASM_H
#define DRAW_TEXT_ASM_H
#include "asm_moves.h"

extern unsigned char *g_frame_buffer;       /**< DOS 0x10534c */
extern unsigned char *g_screen_row_table[];            /**< DOS 0x150350 address of each row */
extern int g_screen_width;                  /**< DOS 0x105340 */

/* parts of the original's routines that take their arguments in registers */
void text_draw_clipped(void);
void text_draw_chars(void);

void screen_set_text_colors_asm(void);
#pragma aux screen_set_text_colors_asm = \
    "push ebp" \
    MOV_EBP_ESP \
    "push ebx" \
    "mov ax, word ptr [ebp+8]" \
    "mov bx, word ptr [ebp+0ch]" \
    MOV_AH_BL \
    "mov byte ptr [g_text_color], al" \
    "mov byte ptr [g_text_shadow_color], ah" \
    "pop ebx" \
    "pop ebp" \
    modify exact [];

int text_pixel_width_asm(void);
#pragma aux text_pixel_width_asm = \
    "push ebp" \
    MOV_EBP_ESP \
    "push ebx" \
    "push esi" \
    "push edi" \
    "mov edi, dword ptr [g_current_font]" \
    "mov bx, word ptr [edi+4]" \
    "mov word ptr [g_font_char_size], bx" \
    "mov dh, byte ptr [edi+2]" \
    "add edi, 9" \
    "mov cx, word ptr [ebp+0ch]" \
    XOR_EBX_EBX \
    MOV_EAX_EBX \
    "mov esi, dword ptr [ebp+8]" \
    OR_CX_CX \
    "je short text_width_done" \
  "text_width_character:" \
    XOR_EAX_EAX \
    "lodsb" \
    OR_AL_AL \
    "je short text_width_done" \
    SUB_AL_DH \
    "imul ax, word ptr [g_font_char_size]" \
    ADD_EDI_EAX \
    "add bl, byte ptr [edi]" \
    "adc bh, 0" \
    SUB_EDI_EAX \
    "dec cx" \
    "jne short text_width_character" \
  "text_width_done:" \
    MOV_EAX_EBX \
    "pop edi" \
    "pop esi" \
    "pop ebx" \
    "pop ebp" \
    value [eax] modify exact [];

void screen_save_text_state_asm(void);
#pragma aux screen_save_text_state_asm = \
    "mov eax, dword ptr [g_current_font]" \
    "mov dword ptr [g_font_saved], eax" \
    "movzx eax, byte ptr [g_text_style_flags]" \
    "mov byte ptr [g_text_saved_style_flags], al" \
    "mov al, byte ptr [g_text_color]" \
    "mov byte ptr [g_text_saved_color], al" \
    "mov al, byte ptr [g_text_shadow_color]" \
    "mov byte ptr [g_text_saved_shadow_color], al" \
    modify exact [];

void screen_restore_text_state_asm(void);
#pragma aux screen_restore_text_state_asm = \
    "mov eax, dword ptr [g_font_saved]" \
    "mov dword ptr [g_current_font], eax" \
    "movzx eax, byte ptr [g_text_saved_style_flags]" \
    "mov byte ptr [g_text_style_flags], al" \
    "mov al, byte ptr [g_text_saved_color]" \
    "mov byte ptr [g_text_color], al" \
    "mov al, byte ptr [g_text_saved_shadow_color]" \
    "mov byte ptr [g_text_shadow_color], al" \
    modify exact [];

void screen_select_font_asm(void);
#pragma aux screen_select_font_asm = \
    "push ebp" \
    MOV_EBP_ESP \
    "push ebx" \
    "mov bx, word ptr [ebp+8]" \
    "mov byte ptr [g_text_style_flags], bh" \
    "and ebx, 3fffh" \
    "shl bx, 2" \
    "mov eax, dword ptr [ebx+g_font_table]" \
    "mov dword ptr [g_current_font], eax" \
    "pop ebx" \
    "pop ebp" \
    modify exact [];

void screen_draw_string_asm(void);
#pragma aux screen_draw_string_asm = \
    0xeb 0x00    /* jmp screen_draw_text */ \
    modify exact [];

void screen_draw_text_1(void);
#pragma aux screen_draw_text_1 = \
    "push ebp" \
    MOV_EBP_ESP \
    "push ebx" \
    "push esi" \
    "push edi" \
    "mov ebx, dword ptr [ebp+8]" \
    "mov edi, dword ptr [ebp+0ch]" \
    "mov esi, dword ptr [ebp+10h]" \
    "push ebp" \
    "test byte ptr [g_text_style_flags], 0c0h" \
    "je short draw_text_text" \
    "push ebx" \
    "push esi" \
    "push edi" \
    "inc ebx" \
    "test byte ptr [g_text_style_flags], 40h" \
    "je short draw_text_shadow" \
    "inc edi" \
  "draw_text_shadow:" \
    "mov al, byte ptr [g_text_shadow_color]" \
    "mov ebp, dword ptr [g_current_font]" \
    "mov ah, byte ptr ds:[ebp+7]" \
    "test ah, 1" \
    "je short draw_text_shadow_bits" \
    "call text_draw_clipped" \
    "jmp short draw_text_shadow_done" \
  "draw_text_shadow_bits:" \
    "call text_draw_chars" \
  "draw_text_shadow_done:" \
    "pop edi" \
    "pop esi" \
    "pop ebx" \
  "draw_text_text:" \
    "mov ebp, dword ptr [g_current_font]" \
    modify exact [];

void screen_draw_text_2(void);
#pragma aux screen_draw_text_2 = \
    "mov al, byte ptr [g_text_color]" \
    "mov ah, byte ptr ds:[ebp+7]" \
    "test ah, 1" \
    "je short draw_text_text_bits" \
    "call text_draw_clipped" \
    "jmp short draw_text_done" \
  "draw_text_text_bits:" \
    "call text_draw_chars" \
  "draw_text_done:" \
    "pop ebp" \
    "pop edi" \
    "pop esi" \
    "pop ebx" \
    "pop ebp" \
    modify exact [];

void text_draw_clipped_1(void);
#pragma aux text_draw_clipped_1 = \
    "push ebp" \
    "push ebx" \
    "push esi" \
    "push edi" \
    "mov byte ptr [g_text_draw_color], al" \
    modify exact [];

void text_draw_clipped_2(void);
#pragma aux text_draw_clipped_2 = \
    "mov ax, ds" \
    0x66 0x8e 0xc0    /* mov es, ax */ \
    "mov edx, dword ptr es:[ebp]" \
    "mov dword ptr [g_font_header], edx" \
    "mov edx, dword ptr es:[ebp+4]" \
    "mov dword ptr [g_font_char_size], edx" \
    "mov ah, byte ptr es:[ebp+8]" \
    "mov byte ptr [g_font_char_stride], ah" \
    "add ebp, 9" \
    "mov edi, dword ptr [edi*4+g_screen_row_table]" \
  "text_bytes_next_character:" \
    "lodsb" \
    OR_AL_AL \
    "jne short text_bytes_character" \
    0xe9 0xb1 0x00 0x00 0x00    /* jmp text_bytes_done */ \
  "text_bytes_character:" \
    "cmp al, 0ffh" \
    "je short text_bytes_next_character" \
    SUB_AH_AH \
    "sub al, byte ptr [g_font_first_char]" \
    "jb short text_bytes_next_character" \
    modify exact [];

void text_draw_clipped_3(void);
#pragma aux text_draw_clipped_3 = \
    "push esi" \
    "push edi" \
    "mul word ptr [g_font_char_size]" \
    "movzx esi, ax" \
    ADD_ESI_EBP \
    SUB_CH_CH \
    "mov cl, byte ptr [esi]" \
    "mov byte ptr [g_text_char_width_raw], cl" \
    "cmp ch, byte ptr [g_font_max_width]" \
    "je short text_bytes_width_known" \
    "mov cl, byte ptr [g_font_max_width]" \
    /* a font with a maximum width of 0 is proportional */ \
  "text_bytes_width_known:" \
    "mov word ptr [g_text_char_x], bx" \
    ADD_BX_CX \
    "push ebx" \
    "inc esi" \
    XOR_EAX_EAX \
    "mov byte ptr [g_text_char_width], cl" \
    modify exact [];

void text_draw_clipped_4(void);
#pragma aux text_draw_clipped_4 = \
    "mov cl, byte ptr [g_font_height]" \
    "mov ah, byte ptr [g_text_draw_color]" \
    /* text_bytes_row: */ \
    "push edi" \
    "push ecx" \
    "mov cl, byte ptr [g_font_header]" \
    "mov bx, word ptr [g_text_char_x]" \
  "text_bytes_cell:" \
    "push ecx" \
    "mov al, byte ptr [g_text_char_width]" \
  "text_bytes_pixel:" \
    "mov ah, byte ptr [esi]" \
    "mov byte ptr es:[edi+ebx], ah" \
    "inc bx" \
    "inc esi" \
    "dec al" \
    "jne short text_bytes_pixel" \
    "mov al, byte ptr [g_font_char_stride]" \
    "sub al, byte ptr [g_text_char_width]" \
    "je short text_bytes_cell_done" \
  "text_bytes_skip_padding:" \
    "inc bx" \
    "inc esi" \
    "dec al" \
    "jne short text_bytes_skip_padding" \
  "text_bytes_cell_done:" \
    "pop ecx" \
    "dec cx" \
    "jne short text_bytes_cell" \
    modify exact [];

void text_draw_clipped_5(void);
#pragma aux text_draw_clipped_5 = \
    "pop ecx" \
    "pop edi" \
    "add edi, dword ptr [g_screen_width]" \
    "mov eax, dword ptr [g_frame_buffer]" \
    "add eax, 4b000h" \
    CMP_EDI_EAX \
    "jge short text_bytes_character_done" \
    "dec cx" \
    0x75 0xab    /* jne text_bytes_row */ \
  "text_bytes_character_done:" \
    "pop ebx" \
    "pop edi" \
    "pop esi" \
    0xe9 0x45 0xff 0xff 0xff    /* jmp text_bytes_next_character */ \
    /* text_bytes_done: */ \
    "pop edi" \
    "pop esi" \
    "pop ebx" \
    "pop ebp" \
    modify exact [];

void text_draw_chars_1(void);
#pragma aux text_draw_chars_1 = \
    "push ebp" \
    "push ebx" \
    modify exact [];

void text_draw_chars_2(void);
#pragma aux text_draw_chars_2 = \
    "push esi" \
    "push edi" \
    "mov byte ptr [g_text_draw_color], al" \
    "mov ax, ds" \
    0x66 0x8e 0xc0    /* mov es, ax */ \
    "mov edx, dword ptr es:[ebp]" \
    "mov dword ptr [g_font_header], edx" \
    "mov edx, dword ptr es:[ebp+4]" \
    "mov dword ptr [g_font_char_size], edx" \
    "add ebp, 9" \
    "mov edi, dword ptr [edi*4+g_screen_row_table]" \
  "text_bits_next_character:" \
    "lodsb" \
    OR_AL_AL \
    "jne short text_bits_character" \
    0xe9 0x98 0x00 0x00 0x00    /* jmp text_bits_done */ \
  "text_bits_character:" \
    "cmp al, 0ffh" \
    "je short text_bits_next_character" \
    SUB_AH_AH \
    "sub al, byte ptr [g_font_first_char]" \
    "jge short text_bits_in_font" \
    "cbw" \
    "neg ax" \
    ADD_BX_AX \
    "jmp short text_bits_next_character" \
  "text_bits_in_font:" \
    "push esi" \
    modify exact [];

void text_draw_chars_3(void);
#pragma aux text_draw_chars_3 = \
    "push edi" \
    "mul word ptr [g_font_char_size]" \
    "movzx esi, ax" \
    ADD_ESI_EBP \
    SUB_CH_CH \
    "mov cl, byte ptr [esi]" \
    "cmp ch, byte ptr [g_font_max_width]" \
    "je short text_bits_width_known" \
    "mov cl, byte ptr [g_font_max_width]" \
  "text_bits_width_known:" \
    "mov word ptr [g_text_char_x], bx" \
    ADD_BX_CX \
    "push ebx" \
    "inc esi" \
    "mov cl, byte ptr [g_font_height]" \
    modify exact [];

void text_draw_chars_4(void);
#pragma aux text_draw_chars_4 = \
    "mov ah, byte ptr [g_text_draw_color]" \
  "text_bits_row:" \
    "push edi" \
    "push ecx" \
    "mov cl, byte ptr [g_font_header]" \
    "mov bx, word ptr [g_text_char_x]" \
  "text_bits_byte:" \
    "push ecx" \
    "mov cl, byte ptr [esi]" \
    OR_CL_CL \
    "jne short text_bits_bits" \
    "add bx, 8" \
    "jmp short text_bits_byte_done" \
  "text_bits_bits:" \
    "mov ch, 8" \
  "text_bits_bit:" \
    "shl cl, 1" \
    "jae short text_bits_next_bit" \
    "mov byte ptr es:[edi+ebx], ah" \
  "text_bits_next_bit:" \
    "inc bx" \
    "rol al, 1" \
    "dec ch" \
    "jg short text_bits_bit" \
  "text_bits_byte_done:" \
    "inc esi" \
    "pop ecx" \
    "dec cx" \
    "jne short text_bits_byte" \
    "pop ecx" \
    "pop edi" \
    "add edi, dword ptr [g_screen_width]" \
    "dec cx" \
    "jne short text_bits_row" \
    "pop ebx" \
    "pop edi" \
    "pop esi" \
    0xe9 0x5e 0xff 0xff 0xff    /* jmp text_bits_next_character */ \
    /* text_bits_done: */ \
    "pop edi" \
    "pop esi" \
    "pop ebx" \
    "pop ebp" \
    modify exact [];

#endif
