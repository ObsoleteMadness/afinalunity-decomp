; The two small pieces of assembly of original_test.py: LOADER goes into the free end of the original's code and brings the test into
; memory; RUNTIME is linked with the test.  original_test.py assembles this file once with -dLOADER and once without.
.386
.model flat

ifdef LOADER
; main of the original jumps here.  Reads SAVETEST.BIN (original_test.py explains the file) into memory, adds to each address in it how far
; DOS/4GW has moved what it belongs to, and jumps to its start, with main's arguments still on the stack.
extrn   crt_fopen:near, crt_fread:near, crt_malloc:near

FILE_BYTES      equ 131072
HEADER_BYTES    equ 16                  ; start, first relocation, number of relocations (offsets from the header's end), 0

_TEXT   segment dword public 'CODE' use32
        public load_test
load_test:
        push    ebx
        push    esi
        push    edi
        push    ebp
        sub     esp,12                  ; what to add, by the kind of relocation
        call    here
here:   pop     ebx
        mov     eax,ebx                 ; 0: an address in the original's code
        sub     eax,[ebx + (here_address - here)]
        mov     [esp],eax
        ; 1: an address in the original's data
        mov     edx,[ebx + (operand_distance - here)]
        mov     eax,[ebx + edx]
        sub     eax,[ebx + (datum_address - here)]
        mov     [esp + 4],eax
        lea     eax,[ebx + (file_mode - here)]
        push    eax
        lea     eax,[ebx + (file_name - here)]
        push    eax
        call    crt_fopen
        add     esp,8
        mov     edi,eax
        push    FILE_BYTES
        call    crt_malloc
        add     esp,4
        mov     esi,eax
        push    edi
        push    FILE_BYTES
        push    1
        push    esi
        call    crt_fread
        add     esp,16
        lea     ebp,[esi + HEADER_BYTES]
        mov     [esp + 8],ebp           ; 2: an address in the test
        mov     edi,[esi + 4]
        add     edi,ebp
        mov     ecx,[esi + 8]
relocate:
        mov     eax,[edi]               ; the offset, and the kind in the two highest bits
        mov     edx,eax
        shr     edx,30
        and     eax,3FFFFFFFh
        mov     edx,[esp + edx*4]
        add     [ebp + eax],edx
        add     edi,4
        dec     ecx
        jnz     relocate
        mov     eax,[esi]
        add     eax,ebp
        add     esp,12
        pop     ebp
        pop     edi
        pop     esi
        pop     ebx
        jmp     eax
        public  here, here_address, operand_distance, datum_address
here_address     dd 0                   ; original_test.py fills in these three
operand_distance dd 0
datum_address    dd 0
file_name       db 'SAVETEST.BIN',0
file_mode       db 'rb',0
_TEXT   ends
        end

else
extrn   test_main:near

_TEXT   segment dword public 'CODE' use32
        public  test_start, __GETDS
test_start:
        call    next
next:   pop     ebx
        xor     eax,eax
        mov     ax,ds
        mov     dword ptr [ebx + (data_segment - next)],eax
        jmp     test_main

; An interrupt function calls this to get the program's data segment.
__GETDS:
        push    eax
        push    ebx
        call    next_ds
next_ds:
        pop     ebx
        mov     eax,dword ptr cs:[ebx + (data_segment - next_ds)]
        mov     ds,ax
        pop     ebx
        pop     eax
        ret
data_segment    dd 0
_TEXT   ends

_STACK  segment dword stack 'STACK' use32          ; only to please the linker
        dd 4 dup(?)
_STACK  ends
        end     test_start
endif
