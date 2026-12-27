; ==================================================================================================
; Title:      SLR_Calc_AB_MSE_DW_AVX.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_AVX

SRC_TYPE textequ <DWORD>
ProcName textequ <SLR_Calc_AB_MSE_DW_AVX>
SLR_MSE = 1

; --------------------------------------------------------------------------------------------------
; Procedure:  SLR_Calc_AB_MSE_DW_AVX
; Purpose:    Calculate the Slope (A) and Intercept (B) values of the linear equation y = A*x + B
;             that minimize mean squared error (MSE) and the MSE value of an array of SDWORDs.
; Arguments:  Arg1: -> SLR_DATA structure, prepared with SLR_Init.
; Return:     eax = TRUE is succeeded, otherwise FALSE.

% include &ObjMemPath&Common\SLR_Calc_AVX_XP.inc

end
