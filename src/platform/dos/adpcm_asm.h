/** @file adpcm_asm.h
 *  @brief The original's assembly of lib/adpcm.c, the ADPCM decoder, for the MS-DOS build (see asm_moves.h). */
#ifndef ADPCM_ASM_H
#define ADPCM_ASM_H
#include "asm_moves.h"


void adpcm_decode_mono_1(void);
#pragma aux adpcm_decode_mono_1 = \
    "push ebp" \
    MOV_EBP_ESP \
    "sub esp, 0ch" \
    "push edi" \
    "push esi" \
    "push ebx" \
    "mov esi, dword ptr [ebp+0ch]" \
    "mov edi, dword ptr [ebp+14h]" \
    "movsx edi, word ptr [edi+8]" \
    "mov dword ptr [ebp-8], edi" \
    "mov edx, dword ptr [ebp+14h]" \
    "mov ecx, dword ptr [edx]" \
    "mov bx, word ptr [edx+0ah]" \
    "mov eax, dword ptr [ebp+10h]" \
    "shr eax, 1fh" \
    "add eax, dword ptr [ebp+10h]" \
    "sar eax, 1" \
    "mov dword ptr [ebp+10h], eax" \
    "cmp word ptr [edx+0ch], 10h" \
    0x0f 0x85 0x82 0x01 0x00 0x00    /* jne mono_w8 */ \
    "mov dword ptr [ebp-0ch], 0" \
    "cmp dword ptr [ebp-0ch], eax" \
    0x0f 0x8d 0x7d 0x02 0x00 0x00    /* jge mono_done */ \
    modify exact [];

void adpcm_decode_mono_2(void);
#pragma aux adpcm_decode_mono_2 = \
    /* difference = (2 * code + 1) * step / 8 */ \
    /* mono_w16_loop: */ \
    "mov edx, dword ptr [ebp+8]" \
    "mov dl, byte ptr [edx]" \
    "and dl, 0fh" \
    MOV_AL_DL \
    "and eax, 7" \
    ADD_EAX_EAX \
    "inc eax" \
    "imul eax, dword ptr [ebp-8]" \
    "sar eax, 3" \
    "test dl, 8" \
    "je short mono_w16_low_add" \
    "neg eax" \
  "mono_w16_low_add:" \
    ADD_ECX_EAX \
    "cmp ecx, 0ffff8000h" \
    0x0f 0x8c 0xc4 0x00 0x00 0x00    /* jl mono_w16_low_min */ \
    "cmp ecx, 7fffh" \
    0x0f 0x8f 0xc2 0x00 0x00 0x00    /* jg mono_w16_low_max */ \
    /* mono_w16_low_store: */ \
    "mov word ptr [esi], cx" \
    "add esi, 2" \
    "movsx eax, dl" \
    "movsx ax, byte ptr cs:[eax+adpcm_index_change]" \
    ADD_BX_AX \
    MOV_EAX_EBX \
    "shr ax, 0fh" \
    "test al, al" \
    0x0f 0x85 0xa9 0x00 0x00 0x00    /* jne mono_w16_low_index_min */ \
    "cmp bx, 58h"    /* the last step */ \
    modify exact [];

void adpcm_decode_mono_3(void);
#pragma aux adpcm_decode_mono_3 = \
    0x0f 0x8f 0xa6 0x00 0x00 0x00    /* jg mono_w16_low_index_max */ \
    /* mono_w16_high: */ \
    "movsx eax, bx" \
    "movsx eax, word ptr cs:[eax*2+adpcm_step_sizes]" \
    "mov dword ptr [ebp-8], eax" \
    "mov edx, dword ptr [ebp+8]" \
    "mov dl, byte ptr [edx]" \
    "shr dl, 4" \
    "inc dword ptr [ebp+8]" \
    MOV_AL_DL \
    "and eax, 7" \
    ADD_EAX_EAX \
    "inc eax" \
    "imul eax, dword ptr [ebp-8]" \
    "sar eax, 3" \
    "test dl, 8" \
    "je short mono_w16_high_add" \
    "neg eax" \
  "mono_w16_high_add:" \
    ADD_ECX_EAX \
    "cmp ecx, 0ffff8000h" \
    0x7c 0x76    /* jl mono_w16_high_min */ \
    "cmp ecx, 7fffh" \
    0x7f 0x75    /* jg mono_w16_high_max */ \
    /* mono_w16_high_store: */ \
    "mov word ptr [esi], cx" \
    "add esi, 2" \
    "movsx eax, dl" \
    "movsx ax, byte ptr cs:[eax+adpcm_index_change]" \
    ADD_BX_AX \
    MOV_EAX_EBX \
    "shr ax, 0fh" \
    "test al, al" \
    0x75 0x5d    /* jne mono_w16_high_index_min */ \
    modify exact [];

void adpcm_decode_mono_4(void);
#pragma aux adpcm_decode_mono_4 = \
    "cmp bx, 58h"    /* the last step */ \
    0x7f 0x5b    /* jg mono_w16_high_index_max */ \
    /* mono_w16_next: */ \
    "movsx eax, bx" \
    "movsx eax, word ptr cs:[eax*2+adpcm_step_sizes]" \
    "mov dword ptr [ebp-8], eax" \
    "add dword ptr [ebp-0ch], 2" \
    "mov edi, dword ptr [ebp+10h]" \
    "cmp dword ptr [ebp-0ch], edi" \
    0x0f 0x8c 0x15 0xff 0xff 0xff    /* jl mono_w16_loop */ \
    0xe9 0x8d 0x01 0x00 0x00    /* jmp mono_done */ \
    /* mono_w16_low_min: */ \
    "mov ecx, 0ffff8000h" \
    0xe9 0x3e 0xff 0xff 0xff    /* jmp mono_w16_low_store */ \
    /* mono_w16_low_max: */ \
    "mov ecx, 7fffh" \
    0xe9 0x34 0xff 0xff 0xff    /* jmp mono_w16_low_store */ \
    /* mono_w16_low_index_min: */ \
    XOR_EBX_EBX \
    0xe9 0x5a 0xff 0xff 0xff    /* jmp mono_w16_high */ \
    /* mono_w16_low_index_max: */ \
    "mov ebx, 58h"    /* the last step */ \
    0xe9 0x50 0xff 0xff 0xff    /* jmp mono_w16_high */ \
    /* mono_w16_high_min: */ \
    "mov ecx, 0ffff8000h" \
    modify exact [];

void adpcm_decode_mono_5(void);
#pragma aux adpcm_decode_mono_5 = \
    0xeb 0x8b    /* jmp mono_w16_high_store */ \
    /* mono_w16_high_max: */ \
    "mov ecx, 7fffh" \
    0xeb 0x84    /* jmp mono_w16_high_store */ \
    /* mono_w16_high_index_min: */ \
    XOR_EBX_EBX \
    0xeb 0xa5    /* jmp mono_w16_next */ \
    /* mono_w16_high_index_max: */ \
    "mov ebx, 58h"    /* the last step */ \
    0xeb 0x9e    /* jmp mono_w16_next */ \
    /* mono_w8_low_min: */ \
    "mov ecx, 0ffff8000h" \
    0xeb 0x7d    /* jmp mono_w8_low_store */ \
    /* mono_w8_low_max: */ \
    "mov ecx, 7fffh" \
    0xeb 0x76    /* jmp mono_w8_low_store */ \
    /* mono_w8_low_index_min: */ \
    XOR_EBX_EBX \
    0xe9 0xa0 0x00 0x00 0x00    /* jmp mono_w8_high */ \
    /* mono_w8_low_index_max: */ \
    "mov ebx, 58h"    /* the last step */ \
    0xe9 0x96 0x00 0x00 0x00    /* jmp mono_w8_high */ \
    /* mono_w8_high_min: */ \
    "mov ecx, 0ffff8000h" \
    0xe9 0xd6 0x00 0x00 0x00    /* jmp mono_w8_high_store */ \
    /* mono_w8_high_max: */ \
    "mov ecx, 7fffh" \
    0xe9 0xcc 0x00 0x00 0x00    /* jmp mono_w8_high_store */ \
    /* mono_w8_high_index_min: */ \
    XOR_EBX_EBX \
    0xe9 0xf6 0x00 0x00 0x00    /* jmp mono_w8_next */ \
    /* mono_w8_high_index_max: */ \
    "mov ebx, 58h"    /* the last step */ \
    0xe9 0xec 0x00 0x00 0x00    /* jmp mono_w8_next */ \
    modify exact [];

void adpcm_decode_mono_6(void);
#pragma aux adpcm_decode_mono_6 = \
    /* mono_w8: */ \
    "mov dword ptr [ebp-0ch], 0" \
    "cmp dword ptr [ebp-0ch], eax" \
    0x0f 0x8d 0xfb 0x00 0x00 0x00    /* jge mono_done */ \
    /* mono_w8_loop: */ \
    "mov edx, dword ptr [ebp+8]" \
    "mov dl, byte ptr [edx]" \
    "and dl, 0fh" \
    MOV_AL_DL \
    "and eax, 7" \
    ADD_EAX_EAX \
    "inc eax" \
    "imul eax, dword ptr [ebp-8]" \
    "sar eax, 3" \
    "test dl, 8" \
    "je short mono_w8_low_add" \
    "neg eax" \
  "mono_w8_low_add:" \
    ADD_ECX_EAX \
    "cmp ecx, 0ffff8000h" \
    0x7c 0x84    /* jl mono_w8_low_min */ \
    "cmp ecx, 7fffh" \
    0x7f 0x83    /* jg mono_w8_low_max */ \
    /* 8 bit samples are unsigned: the upper byte of sample + 8000h */ \
    /* mono_w8_low_store: */ \
    MOV_EAX_ECX \
    "add eax, 8000h" \
    "mov byte ptr [esi], ah" \
    "inc esi" \
    "movsx eax, dl" \
    "movsx ax, byte ptr cs:[eax+adpcm_index_change]" \
    ADD_BX_AX \
    MOV_EAX_EBX \
    "shr ax, 0fh" \
    "test al, al" \
    0x0f 0x85 0x63 0xff 0xff 0xff    /* jne mono_w8_low_index_min */ \
    modify exact [];

void adpcm_decode_mono_7(void);
#pragma aux adpcm_decode_mono_7 = \
    "cmp bx, 58h"    /* the last step */ \
    0x0f 0x8f 0x60 0xff 0xff 0xff    /* jg mono_w8_low_index_max */ \
    /* mono_w8_high: */ \
    "movsx eax, bx" \
    "movsx eax, word ptr cs:[eax*2+adpcm_step_sizes]" \
    "mov dword ptr [ebp-8], eax" \
    "mov edx, dword ptr [ebp+8]" \
    "mov dl, byte ptr [edx]" \
    "shr dl, 4" \
    "inc dword ptr [ebp+8]" \
    MOV_AL_DL \
    "and eax, 7" \
    ADD_EAX_EAX \
    "inc eax" \
    "imul eax, dword ptr [ebp-8]" \
    "sar eax, 3" \
    "test dl, 8" \
    "je short mono_w8_high_add" \
    "neg eax" \
  "mono_w8_high_add:" \
    ADD_ECX_EAX \
    "cmp ecx, 0ffff8000h" \
    0x0f 0x8c 0x2c 0xff 0xff 0xff    /* jl mono_w8_high_min */ \
    "cmp ecx, 7fffh" \
    0x0f 0x8f 0x2a 0xff 0xff 0xff    /* jg mono_w8_high_max */ \
    /* mono_w8_high_store: */ \
    MOV_EAX_ECX \
    "add eax, 8000h" \
    "mov byte ptr [esi], ah" \
    modify exact [];

void adpcm_decode_mono_8(void);
#pragma aux adpcm_decode_mono_8 = \
    "inc esi" \
    "movsx eax, dl" \
    "movsx ax, byte ptr cs:[eax+adpcm_index_change]" \
    ADD_BX_AX \
    MOV_EAX_EBX \
    "shr ax, 0fh" \
    "test al, al" \
    0x0f 0x85 0x0d 0xff 0xff 0xff    /* jne mono_w8_high_index_min */ \
    "cmp bx, 58h"    /* the last step */ \
    0x0f 0x8f 0x0a 0xff 0xff 0xff    /* jg mono_w8_high_index_max */ \
    /* mono_w8_next: */ \
    "movsx eax, bx" \
    "movsx eax, word ptr cs:[eax*2+adpcm_step_sizes]" \
    "mov dword ptr [ebp-8], eax" \
    "add dword ptr [ebp-0ch], 2" \
    "mov edi, dword ptr [ebp+10h]" \
    "cmp dword ptr [ebp-0ch], edi" \
    0x0f 0x8c 0x05 0xff 0xff 0xff    /* jl mono_w8_loop */ \
    /* mono_done: */ \
    "mov di, word ptr [ebp-8]" \
    "mov edx, dword ptr [ebp+14h]" \
    "mov word ptr [edx+8], di" \
    "mov dword ptr [edx], ecx" \
    "mov word ptr [edx+0ah], bx" \
    "pop ebx" \
    "pop esi" \
    "pop edi" \
    MOV_ESP_EBP \
    "pop ebp" \
    modify exact [];

void adpcm_decode_stereo_1(void);
#pragma aux adpcm_decode_stereo_1 = \
    "push ebp" \
    MOV_EBP_ESP \
    "sub esp, 8" \
    "push edi" \
    "push esi" \
    "push ebx" \
    "mov esi, dword ptr [ebp+8]" \
    "mov edi, dword ptr [ebp+0ch]" \
    "mov edx, dword ptr [ebp+10h]" \
    "shr edx, 1" \
    "mov dword ptr [ebp-4], edx" \
    "mov edx, dword ptr [ebp+14h]" \
    "shr dword ptr [ebp-4], 1" \
    "cmp word ptr [edx+0ch], 10h" \
    0x0f 0x85 0x6b 0x01 0x00 0x00    /* jne stereo_w8 */ \
    "mov dword ptr [ebp-8], 0" \
    "mov edx, dword ptr [ebp-4]" \
    "cmp dword ptr [ebp-8], edx" \
    0x0f 0x83 0xbc 0x02 0x00 0x00    /* jae stereo_done */ \
    /* stereo_w16_loop: */ \
    "mov ecx, dword ptr [ebp+14h]" \
    "mov ax, word ptr [ecx+0eh]" \
    "xor al, 1" \
    "mov word ptr [ecx+0eh], ax" \
    0x74 0x29    /* je stereo_w16_left_waiting */ \
    "movzx ax, byte ptr [esi]" \
    "mov word ptr [ecx+4], ax" \
    MOV_BL_AL \
    "and bl, 0fh" \
    "inc esi" \
    0xeb 0x21    /* jmp stereo_w16_left_code */ \
    modify exact [];

void adpcm_decode_stereo_2(void);
#pragma aux adpcm_decode_stereo_2 = \
  "stereo_w16_left_min:" \
    "mov eax, 0ffff8000h" \
    "jmp short stereo_w16_left_store" \
  "stereo_w16_left_max:" \
    "mov eax, 7fffh" \
    "jmp short stereo_w16_left_store" \
  "stereo_w16_left_index_min:" \
    XOR_AX_AX \
    "jmp short stereo_w16_right" \
  "stereo_w16_left_index_max:" \
    "mov ax, 58h"    /* the last step */ \
    "jmp short stereo_w16_right" \
    /* the upper half of the byte read last time */ \
    /* stereo_w16_left_waiting: */ \
    "mov bx, word ptr [ecx+4]" \
    "shr bx, 4" \
    /* stereo_w16_left_code: */ \
    MOV_EAX_EBX \
    "and eax, 7" \
    ADD_EAX_EAX \
    "inc eax" \
    "movsx edx, word ptr [ecx+8]" \
    "imul eax, edx" \
    "sar eax, 3" \
    "test bl, 8" \
    "je short stereo_w16_left_add" \
    "neg eax" \
  "stereo_w16_left_add:" \
    "add eax, dword ptr [ecx]" \
    "cmp eax, 0ffff8000h" \
    "jl short stereo_w16_left_min" \
    "cmp eax, 7fffh" \
    "jg short stereo_w16_left_max" \
  "stereo_w16_left_store:" \
    "mov dword ptr [ecx], eax" \
    "mov word ptr [edi], ax" \
    "add edi, 2" \
    "movsx eax, bl" \
    "movsx ax, byte ptr cs:[eax+adpcm_index_change]" \
    "add ax, word ptr [ecx+0ah]" \
    "test ax, 8000h" \
    "jne short stereo_w16_left_index_min" \
    "cmp ax, 58h"    /* the last step */ \
    "jg short stereo_w16_left_index_max" \
  "stereo_w16_right:" \
    "mov word ptr [ecx+0ah], ax" \
    modify exact [];

void adpcm_decode_stereo_3(void);
#pragma aux adpcm_decode_stereo_3 = \
    "mov ax, word ptr cs:[eax*2+adpcm_step_sizes]" \
    "mov word ptr [ecx+8], ax" \
    "mov ecx, dword ptr [ebp+14h]" \
    MOV_EDX_ECX \
    "add ecx, 10h" \
    "mov ax, word ptr [edx+1eh]" \
    "xor al, 1" \
    "mov word ptr [edx+1eh], ax" \
    0x74 0x29    /* je stereo_w16_right_waiting */ \
    "movzx ax, byte ptr [esi]" \
    "mov word ptr [edx+14h], ax" \
    MOV_BL_AL \
    "and bl, 0fh" \
    "inc esi" \
    modify exact [];

void adpcm_decode_stereo_4(void);
#pragma aux adpcm_decode_stereo_4 = \
    "jmp short stereo_w16_right_code" \
  "stereo_w16_right_min:" \
    "mov eax, 0ffff8000h" \
    "jmp short stereo_w16_right_store" \
  "stereo_w16_right_max:" \
    "mov eax, 7fffh" \
    "jmp short stereo_w16_right_store" \
  "stereo_w16_right_index_min:" \
    XOR_AX_AX \
    0xeb 0x5e    /* jmp stereo_w16_next */ \
  "stereo_w16_right_index_max:" \
    "mov ax, 58h"    /* the last step */ \
    0xeb 0x58    /* jmp stereo_w16_next */ \
    /* stereo_w16_right_waiting: */ \
    "mov edx, dword ptr [ebp+14h]" \
    "mov bx, word ptr [edx+14h]" \
    "shr bx, 4" \
  "stereo_w16_right_code:" \
    MOV_EAX_EBX \
    "and eax, 7" \
    ADD_EAX_EAX \
    "inc eax" \
    "movsx edx, word ptr [ecx+8]" \
    "imul eax, edx" \
    "sar eax, 3" \
    "test bl, 8" \
    "je short stereo_w16_right_add" \
    "neg eax" \
  "stereo_w16_right_add:" \
    "add eax, dword ptr [ecx]" \
    "cmp eax, 0ffff8000h" \
    "jl short stereo_w16_right_min" \
    "cmp eax, 7fffh" \
    "jg short stereo_w16_right_max" \
  "stereo_w16_right_store:" \
    "mov dword ptr [ecx], eax" \
    "mov word ptr [edi], ax" \
    "add edi, 2" \
    "movsx eax, bl" \
    "movsx ax, byte ptr cs:[eax+adpcm_index_change]" \
    "add ax, word ptr [ecx+0ah]" \
    "test ax, 8000h" \
    "jne short stereo_w16_right_index_min" \
    "cmp ax, 58h"    /* the last step */ \
    "jg short stereo_w16_right_index_max" \
    modify exact [];

void adpcm_decode_stereo_5(void);
#pragma aux adpcm_decode_stereo_5 = \
    /* stereo_w16_next: */ \
    "mov word ptr [ecx+0ah], ax" \
    "mov ax, word ptr cs:[eax*2+adpcm_step_sizes]" \
    "mov word ptr [ecx+8], ax" \
    "inc dword ptr [ebp-8]" \
    "mov edx, dword ptr [ebp-4]" \
    "cmp dword ptr [ebp-8], edx" \
    0x0f 0x82 0xad 0xfe 0xff 0xff    /* jb stereo_w16_loop */ \
    0xe9 0x64 0x01 0x00 0x00    /* jmp stereo_done */ \
    /* stereo_w8: */ \
    "mov dword ptr [ebp-8], 0" \
    0xe9 0x4c 0x01 0x00 0x00    /* jmp stereo_w8_test */ \
    /* stereo_w8_loop: */ \
    "mov ecx, dword ptr [ebp+14h]" \
    "mov ax, word ptr [ecx+0eh]" \
    "xor al, 1" \
    "mov word ptr [ecx+0eh], ax" \
    0x74 0x29    /* je stereo_w8_left_waiting */ \
    "movzx ax, byte ptr [esi]" \
    "mov word ptr [ecx+4], ax" \
    MOV_BL_AL \
    "and bl, 0fh" \
    modify exact [];

void adpcm_decode_stereo_6(void);
#pragma aux adpcm_decode_stereo_6 = \
    "inc esi" \
    "jmp short stereo_w8_left_code" \
  "stereo_w8_left_min:" \
    "mov eax, 0ffff8000h" \
    "jmp short stereo_w8_left_store" \
  "stereo_w8_left_max:" \
    "mov eax, 7fffh" \
    "jmp short stereo_w8_left_store" \
  "stereo_w8_left_index_min:" \
    XOR_AX_AX \
    0xeb 0x5d    /* jmp stereo_w8_right */ \
  "stereo_w8_left_index_max:" \
    "mov ax, 58h"    /* the last step */ \
    0xeb 0x57    /* jmp stereo_w8_right */ \
    /* stereo_w8_left_waiting: */ \
    "mov bx, word ptr [ecx+4]" \
    "shr bx, 4" \
  "stereo_w8_left_code:" \
    MOV_EAX_EBX \
    "and eax, 7" \
    ADD_EAX_EAX \
    "inc eax" \
    "movsx edx, word ptr [ecx+8]" \
    "imul eax, edx" \
    "sar eax, 3" \
    "test bl, 8" \
    "je short stereo_w8_left_add" \
    "neg eax" \
  "stereo_w8_left_add:" \
    "add eax, dword ptr [ecx]" \
    "cmp eax, 0ffff8000h" \
    "jl short stereo_w8_left_min" \
    "cmp eax, 7fffh" \
    "jg short stereo_w8_left_max" \
  "stereo_w8_left_store:" \
    "mov dword ptr [ecx], eax" \
    "add eax, 8000h" \
    "mov byte ptr [edi], ah" \
    "inc edi" \
    "movsx eax, bl" \
    "movsx ax, byte ptr cs:[eax+adpcm_index_change]" \
    "add ax, word ptr [ecx+0ah]" \
    "test ax, 8000h" \
    "jne short stereo_w8_left_index_min" \
    "cmp ax, 58h"    /* the last step */ \
    "jg short stereo_w8_left_index_max" \
    modify exact [];

void adpcm_decode_stereo_7(void);
#pragma aux adpcm_decode_stereo_7 = \
    /* stereo_w8_right: */ \
    "mov word ptr [ecx+0ah], ax" \
    "mov ax, word ptr cs:[eax*2+adpcm_step_sizes]" \
    "mov word ptr [ecx+8], ax" \
    "mov ecx, dword ptr [ebp+14h]" \
    MOV_EDX_ECX \
    "add ecx, 10h" \
    "mov ax, word ptr [edx+1eh]" \
    "xor al, 1" \
    "mov word ptr [edx+1eh], ax" \
    0x74 0x2a    /* je stereo_w8_right_waiting */ \
    "movzx ax, byte ptr [esi]" \
    "mov word ptr [edx+14h], ax" \
    MOV_BL_AL \
    "and bl, 0fh" \
    "inc esi" \
    0xeb 0x25    /* jmp stereo_w8_right_code */ \
    /* stereo_w8_right_min: */ \
    "mov eax, 0ffff8000h" \
    modify exact [];

void adpcm_decode_stereo_8(void);
#pragma aux adpcm_decode_stereo_8 = \
    "jmp short stereo_w8_right_store" \
  "stereo_w8_right_max:" \
    "mov eax, 7fffh" \
    "jmp short stereo_w8_right_store" \
  "stereo_w8_right_index_min:" \
    "mov ax, 0" \
    "jmp short stereo_w8_next" \
  "stereo_w8_right_index_max:" \
    "mov ax, 58h"    /* the last step */ \
    "jmp short stereo_w8_next" \
    /* stereo_w8_right_waiting: */ \
    "mov edx, dword ptr [ebp+14h]" \
    "mov bx, word ptr [edx+14h]" \
    "shr bx, 4" \
    /* stereo_w8_right_code: */ \
    MOV_EAX_EBX \
    "and eax, 7" \
    ADD_EAX_EAX \
    "inc eax" \
    "movsx edx, word ptr [ecx+8]" \
    "imul eax, edx" \
    "sar eax, 3" \
    "test bl, 8" \
    "je short stereo_w8_right_add" \
    "neg eax" \
  "stereo_w8_right_add:" \
    "add eax, dword ptr [ecx]" \
    "cmp eax, 0ffff8000h" \
    0x7c 0xb9    /* jl stereo_w8_right_min */ \
    "cmp eax, 7fffh" \
    "jg short stereo_w8_right_max" \
  "stereo_w8_right_store:" \
    "mov dword ptr [ecx], eax" \
    "add eax, 8000h" \
    "mov byte ptr [edi], ah" \
    "inc edi" \
    "movsx eax, bl" \
    "movsx ax, byte ptr cs:[eax+adpcm_index_change]" \
    "add ax, word ptr [ecx+0ah]" \
    "test ax, 8000h" \
    "jne short stereo_w8_right_index_min" \
    "cmp ax, 58h"    /* the last step */ \
    "jg short stereo_w8_right_index_max" \
  "stereo_w8_next:" \
    "mov word ptr [ecx+0ah], ax" \
    modify exact [];

void adpcm_decode_stereo_9(void);
#pragma aux adpcm_decode_stereo_9 = \
    "mov ax, word ptr cs:[eax*2+adpcm_step_sizes]" \
    "mov word ptr [ecx+8], ax" \
    "inc dword ptr [ebp-8]" \
    /* stereo_w8_test: */ \
    "mov edx, dword ptr [ebp-4]" \
    "cmp dword ptr [ebp-8], edx" \
    0x0f 0x82 0xa8 0xfe 0xff 0xff    /* jb stereo_w8_loop */ \
    /* stereo_done: */ \
    "pop ebx" \
    "pop esi" \
    "pop edi" \
    MOV_ESP_EBP \
    "pop ebp" \
    modify exact [];

#endif
