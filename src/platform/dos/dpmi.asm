; dpmi.asm - DPMI memory helpers of the FVF movie player's library (DOS VA 0xc33e0..0xc3521), hand-written assembly.
; They call the DOS extender's DPMI services (int 31h: DOS/4GW); Watcom's libraries have no
; such functions.  FvdInit (src/lib/fvf.c) gets a selector for each of its buffers from dpmi_map_regions, and the decoder loads these
; into es, fs and gs.  Nothing is locked in memory here: that is fvflock.c.  All are C-callable with the arguments on the stack.  The last three have no caller in the game.

.386p

REGION_SIZE     EQU     12              ; FvfRegion: address, size, flags, selector
REGION_LENGTH   EQU     4
REGION_FLAGS    EQU     8
REGION_SELECTOR EQU     10

;; WASM's own code for these is another encoding (register to register) or, for a forced long forward jump, a wrong target
R_eax EQU 0
R_ecx EQU 1
R_edx EQU 2
R_ebx EQU 3
R_esp EQU 4
R_ebp EQU 5
R_esi EQU 6
R_edi EQU 7
op_r MACRO code, d, s
        db      code, 0c0h + R_&d*8 + R_&s
ENDM
op_r16 MACRO code, d, s
        db      66h, code, 0c0h + R_&d*8 + R_&s
ENDM
MOV_R   EQU     8bh
XOR_R   EQU     33h
OR_R    EQU     0bh
ADD_R   EQU     03h
OR_R8   EQU     0ah
jb_near MACRO target
        db      0fh, 82h
        dd      target - $ - 4
ENDM
je_near MACRO target
        db      0fh, 84h
        dd      target - $ - 4
ENDM

_TEXT   SEGMENT BYTE PUBLIC USE32 'CODE'
        ASSUME  cs:_TEXT

        PUBLIC  dpmi_map_regions
        PUBLIC  dpmi_unmap_regions
        PUBLIC  dpmi_dos_alloc
        PUBLIC  dpmi_dos_free
        PUBLIC  string_copy_from_selector

;; int dpmi_map_regions(int count, FvfRegion *regions)  (DOS VA 0xc33e0, 202 bytes)
;; Gives every region a selector of its own with its base, limit and access rights.  Returns 1, or 0 when a DPMI call fails.
dpmi_map_regions:
        push    ebp
        op_r    MOV_R, ebp, esp ; mov ebp, esp
        push    edi
        push    esi
        push    ebx
        mov     ecx, [ebp+8]
        op_r    MOV_R, edi, ecx ; mov edi, ecx
        mov     ax, 0                   ; DPMI 0000h: allocate selectors
        int     31h
        jb_near lock_failed
        mov     ebp, [ebp+0ch]
        op_r16  MOV_R, ebx, eax ; mov bx, ax
        mov     ax, 3                   ; DPMI 0003h: distance between two selectors
        int     31h
        op_r    MOV_R, esi, ebp ; mov esi, ebp
store_selector:
        mov     [esi+REGION_SELECTOR], bx
        op_r16  ADD_R, ebx, eax ; add bx, ax
        add     esi, REGION_SIZE
        dec     ecx
        jne     short store_selector
        op_r    MOV_R, esi, ebp ; mov esi, ebp
set_region:
        op_r    XOR_R, ebx, ebx ; xor ebx, ebx
        mov     bx, [esi+REGION_SELECTOR]
        mov     edx, [esi]
        shld    ecx, edx, 10h
        mov     ax, 7                   ; DPMI 0007h: set the base address
        int     31h
        jb_near free_selectors
        mov     edx, [esi+REGION_LENGTH]
        dec     edx
        mov     cx, [esi+REGION_FLAGS]
        push    ecx
        and     cx, 8000h               ; limit in pages?
        je_near set_limit
        shr     edx, 0ch
        or      dx, 0fffh
set_limit:
        shld    ecx, edx, 10h
        mov     ax, 8                   ; DPMI 0008h: set the limit
        int     31h
        jb_near free_selectors
        pop     ecx
        or      cx, 90h
        and     cx, 0c09eh
        lar     eax, ebx
        shr     eax, 8
        and     ax, 3f70h
        op_r16  OR_R, ecx, eax  ; or cx, ax
        mov     ax, 9                   ; DPMI 0009h: set the access rights
        int     31h
        jb_near free_selectors
        add     esi, REGION_SIZE
        dec     edi
        jne     short set_region
        mov     eax, 1
        pop     ebx
        pop     esi
        pop     edi
        pop     ebp
        ret
free_selectors:
        mov     esi, ds:[ebp]
free_selector:
        mov     bx, [esi+REGION_SELECTOR]
        mov     ax, 1                   ; DPMI 0001h: free a selector
        int     31h
        jb_near lock_failed
        dec     edi
        jne     short free_selector
lock_failed:
        op_r    XOR_R, eax, eax ; xor eax, eax
        pop     ebx
        pop     esi
        pop     edi
        pop     ebp
        ret

;; void dpmi_unmap_regions(int count, FvfRegion *regions)  (DOS VA 0xc34aa, 29 bytes): frees the regions' selectors
dpmi_unmap_regions:
        push    ebp
        op_r    MOV_R, ebp, esp ; mov ebp, esp
        push    ebx
        mov     ecx, [ebp+8]
        mov     edx, [ebp+0ch]
unlock_region:
        mov     ax, 1                   ; DPMI 0001h: free a selector
        mov     bx, [edx+REGION_SELECTOR]
        int     31h
        add     edx, REGION_SIZE
        dec     ecx
        jne     short unlock_region
        pop     ebx
        pop     ebp
        ret

;; int dpmi_dos_alloc(int *segment, int *selector, short paragraphs)  (DOS VA 0xc34c7, 37 bytes): 0 on success; no caller
dpmi_dos_alloc:
        push    ebp
        op_r    MOV_R, ebp, esp ; mov ebp, esp
        op_r    XOR_R, eax, eax ; xor eax, eax
        op_r    XOR_R, edx, edx ; xor edx, edx
        mov     bx, [ebp+10h]
        mov     ax, 100h                ; DPMI 0100h: allocate DOS memory
        int     31h
        jb_near dos_alloc_done
        mov     ecx, [ebp+8]
        mov     [ecx], eax
        mov     ecx, [ebp+0ch]
        mov     [ecx], edx
        op_r    XOR_R, eax, eax ; xor eax, eax
dos_alloc_done:
        pop     ebp
        ret

;; int dpmi_dos_free(int selector)  (DOS VA 0xc34ec, 22 bytes): 0 on success; no caller
dpmi_dos_free:
        push    ebp
        op_r    MOV_R, ebp, esp ; mov ebp, esp
        mov     edx, [ebp+8]
        mov     ax, 101h                ; DPMI 0101h: free DOS memory
        int     31h
        jb_near dos_free_done
        op_r    XOR_R, eax, eax ; xor eax, eax
dos_free_done:
        pop     ebp
        ret

;; void string_copy_from_selector(int selector, char *to)  (DOS VA 0xc3502, 32 bytes): copies the string at selector:0; no caller
string_copy_from_selector:
        push    ebp
        op_r    MOV_R, ebp, esp ; mov ebp, esp
        db      8ch, 0c0h               ; mov eax, es
        push    eax
        mov     eax, [ebp+8]
        db      8eh, 0c0h               ; mov es, eax
        mov     ecx, [ebp+0ch]
        op_r    XOR_R, edx, edx ; xor edx, edx
copy_byte:
        mov     al, es:[edx]
        mov     [ecx], al
        inc     ecx
        inc     edx
        op_r    OR_R8, eax, eax ; or al, al
        jne     short copy_byte
        pop     eax
        db      8eh, 0c0h               ; mov es, eax
        pop     ebp
        ret

_TEXT   ENDS
        END
