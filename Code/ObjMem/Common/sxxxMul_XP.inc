; ==================================================================================================
; Title:      sxxxMul_XP.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, March 2024.
;               - Initial release.
;               - Bitness and Platform independent code.
;             Version C.1.1, December 2026
;               - No stack frame and no jumps.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  sooyMul / sqqoMul
; Purpose:    Calculate a signed extended precision multiplication, emulating the imul x86 instr.
;             (128/64-bit) Multiplicand multiplied by (128/64-bit) Multiplier = (256/128-bit) Prod.
; Arguments:  Arg1: Multiplicand signed low word.
;             Arg2: Multiplicand signed high word.
;             Arg3: Multiplier signed low word.
;             Arg4: Multiplier signed high word.
; Return:     xbx:xcx:xdx:xax = Signed product (256/128-bit).
; Note:       Don't include xbx in the uses clause.
OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc xMultiplicandLo:SXWORD, xMultiplicandHi:SXWORD, \
              xMultiplierLo:SXWORD, xMultiplierHi:SXWORD
if TARGET_BITNESS eq 32
  push esi
  push edi
  mov ebx, [esp + 12]                                   ;Multiplicand low
  mov ecx, [esp + 20]                                   ;Multiplier low
  mov eax, ebx
  mul ecx
  push eax                                              ;1st word of the product
  mov esi, edx
  mov eax, [esp + 20]                                   ;Multiplicand high
  mul ecx
  add esi, eax
  adc edx, 0
  mov edi, edx
  mov eax, [esp + 28]                                   ;Multiplier high
  mul ebx
  add esi, eax                                          ;2nd word of the product
  adc edi, edx
  sbb ebx, ebx                                          ;Carry
  mov eax, [esp + 20]
  mul DWORD ptr [esp + 28]
  add eax, edi
  adc edx, 0
  sub edx, ebx
  ;Correction for negative numbers. ecx = multiplier low
  mov ebx, [esp + 20]
  sar ebx, 31
  mov edi, [esp + 28]
  and ecx, ebx
  and edi, ebx
  sub eax, ecx
  sbb edx, edi
  mov ebx, [esp + 28]
  sar ebx, 31
  mov edi, [esp + 20]
  mov ecx, [esp + 16]                                   ;Multiplicand low
  and edi, ebx
  and ecx, ebx
  sub eax, ecx
  sbb edx, edi
  mov ecx, eax
  mov ebx, edx
  pop eax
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
  ;Correction for negative numbers
  mov rbx, r10
  sar rbx, 63
  and r8, rbx
  and rbx, r9
  sub rax, r8
  sbb rdx, rbx
  sar r9, 63
  and rcx, r9
  and r10, r9
  sub rax, rcx
  sbb rdx, r10
  mov rcx, rax
  mov rbx, rdx
  mov rax, [rsp + 8]
  mov rdx, r11
  ret
endif
ProcName endp

OPTION PROC:DEFAULT
