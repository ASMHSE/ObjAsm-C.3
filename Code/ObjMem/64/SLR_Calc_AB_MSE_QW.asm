; ==================================================================================================
; Title:      SLR_Calc_AB_MSE_QW.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.1, July 2022
;               - Initial release.
;             Version C.1.2, December 2026
;               - Replaced by SLR_Calc_AB_MSE_QW_SCL, SLR_Calc_AB_MSE_QW_SSE2 and
;                 SLR_Calc_AB_MSE_QW_AVX. ObjMem.inc selects one of them for the base name.
;               - Only the symbol SLR_Calc_AB_MSE_QW is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it redefines
;                 the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

SLR_Calc_AB_MSE_QW_SCL proto :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  SLR_Calc_AB_MSE_QW
; Purpose:    Calculate the Slope (A) and Intercept (B) values of the linear equation y = A*x + B
;             that minimize mean squared error (MSE) and the MSE value of an array of SQWORDs.
; Arguments:  Arg1: -> SLR_DATA structure, prepared with SLR_Init.
; Return:     eax = TRUE is succeeded, otherwise FALSE.

OPTION PROC:NONE

.code
align 16
SLR_Calc_AB_MSE_QW proc pSlrData:PTR
  jmp SLR_Calc_AB_MSE_QW_SCL
SLR_Calc_AB_MSE_QW endp

OPTION PROC:DEFAULT

end
