; ==================================================================================================
; Title:      CalcVarianceDW.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.1, July 2022
;               - Initial release.
;             Version C.1.2, December 2026
;               - Replaced by CalcVarianceDW_SCL, CalcVarianceDW_SSE2 and
;                 CalcVarianceDW_AVX. ObjMem.inc selects one of them for the base name.
;               - Only the symbol CalcVarianceDW is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it redefines
;                 the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

CalcVarianceDW_SCL proto :PTR, :QWORD, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcVarianceDW
; Purpose:    Calculate the population variance of an array of SDWORDs.
; Arguments:  Arg1: -> Array of SDWORDs.
;             Arg2: Array count.
;             Arg3: -> REAL8 Variance.
; Return:     eax = TRUE is succeeded, otherwise FALSE.

OPTION PROC:NONE

.code
align 16
CalcVarianceDW proc pArray:PTR, xCount:QWORD, pVariance:PTR
  jmp CalcVarianceDW_SCL
CalcVarianceDW endp

OPTION PROC:DEFAULT

end
