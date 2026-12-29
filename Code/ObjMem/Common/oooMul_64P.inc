; ==================================================================================================
; Title:      oooMul_64P.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, March 2024.
;               - Initial release.
;               - Platform independent code.
;             Version C.1.1, December 2026
;               - No stack frame and no jumps.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  uoooMul/soooMul
; Purpose:    Multiply 2 signed/unsigned OWORDs.
;             (128-bit) Multiplicand multiplied by (128-bit) Multiplier = (128-bit) Product.
; Arguments:  Arg1: Multiplicand low signed/unsigned word.
;             Arg2: Multiplicand high signed/unsigned word.
;             Arg3: Multiplier low signed/unsigned word.
;             Arg4: Multiplier high signed/unsigned word.
; Return:     rdx:rax = Signed/Unsigned Product.
; Note:       Both signed and unsigned routines are the same, since multiply's
;             work out the same in 2's complement.

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc qMultiplicandLo:TypeArg, qMultiplicandHi:TypeArg, \
              qMultiplierLo:TypeArg, qMultiplierHi:TypeArg
  mov rax, rcx
  imul r9, rcx                                          ;Low word * high word
  imul rdx, r8                                          ;High word * low word
  add r9, rdx
  mul r8
  add rdx, r9
  ret
ProcName endp

OPTION PROC:DEFAULT
