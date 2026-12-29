; ==================================================================================================
; Title:      HnsecsToTime_X.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2023
;               - Initial release.
;             Version C.1.1, December 2026
;               - Divisions replaced by multiplications (32 bit: one division left).
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  HnsecsToTime
; Purpose:    Convert hecto-nano-seconds into DTL_TIME information.
; Arguments:  Arg1: -> DTL_TIME
;             Arg2: -> hecto-nano-seconds
; Return:     eax = TRUE if succeeded, otherwise FALSE.

OPTION PROC:NONE

.code
align ALIGN_CODE
HnsecsToTime proc pTime:PDTL_TIME, pHnsecs:PDTL_HNSECS
  if TARGET_BITNESS eq 32
    push ebx
    push esi
    mov ecx, [esp + 16]                                 ;ecx -> Hnsecs
    mov esi, [esp + 12]                                 ;esi -> Time
    mov eax, [ecx]
    mov edx, [ecx + 4]
    mov ebx, 10000000                                   ;Hnsecs per second
    xor ecx, ecx
    cmp edx, ebx
    jae @@Long
@@Seconds:
    div ebx                                             ;ecx::eax = seconds
    mov ebx, eax
    mov eax, edx                                        ;eax = 0..9'999'999
    mov edx, 3518437209                                 ;2^45/10000 + 1
    mul edx
    shr edx, 13
    mov [esi].DTL_TIME.wMilli, dx
    test ecx, ecx
    jnz @@Overflow
    mov eax, ebx
    mov edx, 2443359173                                 ;2^43/3600 + 1
    mul edx
    shr edx, 11                                         ;edx = hours
    imul eax, edx, 3600
    sub ebx, eax                                        ;ebx = seconds of the last hour
@@Store:
    mov [esi].DTL_TIME.wHour, dx
    imul eax, ebx, 34953                                ;2^21/60 + 1
    shr eax, 21                                         ;eax = minutes
    mov [esi].DTL_TIME.wMinute, ax
    imul eax, eax, 60
    sub ebx, eax
    mov [esi].DTL_TIME.wSecond, bx
    xor eax, eax
    cmp edx, 10000h
    adc eax, eax                                        ;TRUE if hours <= 0FFFFh
    pop esi
    pop ebx
    ret 8

@@Long:                                                 ;Seconds don't fit in a DWORD
    mov ecx, eax
    mov eax, edx
    xor edx, edx
    div ebx
    xchg eax, ecx
    jmp @@Seconds
@@Overflow:
    mov eax, ebx
    mov edx, ecx
    mov ebx, 3600
    div ebx                                             ;eax = hours
    mov ebx, edx
    mov edx, eax
    jmp @@Store
  else
    mov r8, rcx                                         ;r8 -> Time
    mov rax, 346DC5D63886594Bh                          ;2^75/10000 + 1
    mul QWORD ptr [rdx]
    mov rcx, rdx
    shr rcx, 11                                         ;rcx = milliseconds
    mov r9, 20C49BA5E353F7CFh                           ;2^68/125 + 1
    mov rax, rcx
    shr rax, 3
    mul r9
    shr rdx, 4                                          ;rdx = seconds
    imul rax, rdx, 1000
    sub rcx, rax
    mov [r8].DTL_TIME.wMilli, cx
    mov r9, 8888888888888889h                           ;2^69/60 + 1
    mov rcx, rdx
    mov rax, rdx
    mul r9
    shr rdx, 5                                          ;rdx = minutes
    imul rax, rdx, 60
    sub rcx, rax
    mov [r8].DTL_TIME.wSecond, cx
    mov rcx, rdx
    mov rax, rdx
    mul r9
    shr rdx, 5                                          ;rdx = hours
    imul rax, rdx, 60
    sub rcx, rax
    mov [r8].DTL_TIME.wMinute, cx
    mov [r8].DTL_TIME.wHour, dx
    xor eax, eax
    cmp rdx, 10000h
    adc eax, eax                                        ;TRUE if hours <= 0FFFFh
    ret
  endif
HnsecsToTime endp

OPTION PROC:DEFAULT
