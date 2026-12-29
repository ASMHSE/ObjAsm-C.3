; ==================================================================================================
; Title:      uxxxMul_XP.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, March 2024.
;               - Initial release.
;               - Bitness and Platform independent code.
;             Version C.1.1, December 2026
;               - No stack frame and no jumps.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  uooywordMul / uqqowordMul
; Purpose:    Calculate an extended precision unsigned multiplication, emulating the mul x86 instr.
; Arguments:  Arg1: Multiplicand unsigned low word.
;             Arg2: Multiplicand unsigned high word.
;             Arg3: Multiplier unsigned low word.
;             Arg4: Multiplier unsigned high word.
; Return:     xbx:xcx:xdx:xax = Unsigned product (128/256-bit).
; Note:       Don't include xbx in the uses clause.

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc xMultiplicandLo:XWORD, xMultiplicandHi:XWORD, \
              xMultiplierLo:XWORD, xMultiplierHi:XWORD
if TARGET_BITNESS eq 32
  push esi
  push edi
  mov ebx, [esp + 12]                                   ;Multiplicand low
  mov ecx, [esp + 20]                                   ;Multiplier low
  mov eax, ebx
  mul ecx
  mov [esp + 12], eax                                   ;1st word of the product
  mov esi, edx
  mov eax, [esp + 16]                                   ;Multiplicand high
  mul ecx
  add esi, eax
  adc edx, 0
  mov edi, edx
  mov eax, [esp + 24]                                   ;Multiplier high
  mul ebx
  add esi, eax                                          ;2nd word of the product
  adc edi, edx
  sbb ebx, ebx                                          ;Carry
  mov eax, [esp + 16]
  mul DWORD ptr [esp + 24]
  add eax, edi
  adc edx, 0
  sub edx, ebx
  mov ecx, eax
  mov ebx, edx
  mov eax, [esp + 12]
  mov edx, esi
  pop edi
  pop esi
  ret 16
else
  mov r10, rdx                                          ;r10 = Multiplicand high
  mov rax, rcx
  mul r8
  mov [rsp + 8], rax                                    ;1st word of the product
  mov r11, rdx
  mov rax, r10
  mul r8
  add r11, rax
  adc rdx, 0
  mov rbx, rdx
  mov rax, rcx
  mul r9
  add r11, rax                                          ;2nd word of the product
  adc rbx, rdx
  sbb rax, rax
  mov [rsp + 16], rax                                   ;Carry
  mov rax, r10
  mul r9
  add rax, rbx
  adc rdx, 0
  sub rdx, [rsp + 16]
  mov rcx, rax
  mov rbx, rdx
  mov rax, [rsp + 8]
  mov rdx, r11
  ret
endif
ProcName endp

OPTION PROC:DEFAULT
