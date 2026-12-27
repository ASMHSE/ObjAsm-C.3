; ==================================================================================================
; Title:      SLR_Calc_AB_MSE_DW.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.1, July 2022
;               - Initial release.
;             Version C.1.2, December 2026
;               - Replaced by SLR_Calc_AB_MSE_DW_SCL, SLR_Calc_AB_MSE_DW_SSE2 and
;                 SLR_Calc_AB_MSE_DW_AVX. ObjMem.inc selects one of them for the base name.
;               - Only the symbol SLR_Calc_AB_MSE_DW is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it redefines
;                 the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

SLR_Calc_AB_MSE_DW_SCL proto :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  SLR_Calc_AB_MSE_DW
; Purpose:    Calculate the Slope (A) and Intercept (B) values of the linear equation y = A*x + B
;             that minimize mean squared error (MSE) and the MSE value of an array of SDWORDs.
; Arguments:  Arg1: -> SLR_DATA structure, prepared with SLR_Init.
; Return:     eax = TRUE is succeeded, otherwise FALSE.

OPTION PROC:NONE

.code
align 16
SLR_Calc_AB_MSE_DW proc pSlrData:PTR
  jmp SLR_Calc_AB_MSE_DW_SCL
SLR_Calc_AB_MSE_DW endp

OPTION PROC:DEFAULT

end
