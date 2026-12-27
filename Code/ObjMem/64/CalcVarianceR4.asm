; ==================================================================================================
; Title:      CalcVarianceR4.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.1, July 2022
;               - Initial release.
;             Version C.1.2, December 2026
;               - Replaced by CalcVarianceR4_SCL, CalcVarianceR4_SSE2 and
;                 CalcVarianceR4_AVX. ObjMem.inc selects one of them for the base name.
;               - Only the symbol CalcVarianceR4 is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it redefines
;                 the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

CalcVarianceR4_SCL proto :PTR, :QWORD, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcVarianceR4
; Purpose:    Calculate the population variance of an array of REAL4s.
; Arguments:  Arg1: -> Array of REAL4s.
;             Arg2: Array count.
;             Arg3: -> REAL8 Variance.
; Return:     eax = TRUE is succeeded, otherwise FALSE.

OPTION PROC:NONE

.code
align 16
CalcVarianceR4 proc pArray:PTR, xCount:QWORD, pVariance:PTR
  jmp CalcVarianceR4_SCL
CalcVarianceR4 endp

OPTION PROC:DEFAULT

end
