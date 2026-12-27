; ==================================================================================================
; Title:      CalcVarianceQW.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.1, July 2022
;               - Initial release.
;             Version C.1.2, December 2026
;               - Replaced by CalcVarianceQW_SCL, CalcVarianceQW_SSE2 and
;                 CalcVarianceQW_AVX. ObjMem.inc selects one of them for the base name.
;               - Only the symbol CalcVarianceQW is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it redefines
;                 the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

CalcVarianceQW_SCL proto :PTR, :DWORD, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcVarianceQW
; Purpose:    Calculate the population variance of an array of SQWORDs.
; Arguments:  Arg1: -> Array of SQWORDs.
;             Arg2: Array count.
;             Arg3: -> REAL8 Variance.
; Return:     eax = TRUE is succeeded, otherwise FALSE.

OPTION PROC:NONE

.code
align 16
CalcVarianceQW proc pArray:PTR, xCount:DWORD, pVariance:PTR
  jmp CalcVarianceQW_SCL
CalcVarianceQW endp

OPTION PROC:DEFAULT

end
