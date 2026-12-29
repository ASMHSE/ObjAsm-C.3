; ==================================================================================================
; Title:      qqqMul_32P.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, March 2024.
;               - Initial release.
;               - Platform independent code.
;               - Inspired llmul.asm (nt5src-master).
;             Version C.1.1, December 2026
;               - No stack frame and no jumps.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  uqqqMul/sqqqMul
; Purpose:    Multiply 2 signed/unsigned QWORDs.
;             (64-bit) Multiplicand multiplied by (64-bit) Multiplier = (64-bit) Product.
; Arguments:  Arg1: Multiplicand low signed/unsigned word.
;             Arg2: Multiplicand high signed/unsigned word.
;             Arg3: Multiplier low signed/unsigned word.
;             Arg4: Multiplier high signed/unsigned word.
; Return:     edx::eax = Signed product.
; Note:       Both signed and unsigned routines are the same, since multiply's
;             work out the same in 2's complement.

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc dMultiplicandLo:TypeArg, dMultiplicandHi:TypeArg, \
              dMultiplierLo:TypeArg, dMultiplierHi:TypeArg
  mov eax, [esp + 4]                                    ;Multiplicand low
  mov ecx, [esp + 16]                                   ;Multiplier high
  mov edx, [esp + 12]                                   ;Multiplier low
  imul ecx, eax
  push ebx
  mov ebx, [esp + 12]                                   ;Multiplicand high
  imul ebx, edx
  add ecx, ebx
  mul edx
  add edx, ecx
  pop ebx
  ret 16
ProcName endp

OPTION PROC:DEFAULT
