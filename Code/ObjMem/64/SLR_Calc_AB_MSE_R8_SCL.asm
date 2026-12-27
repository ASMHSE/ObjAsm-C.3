; ==================================================================================================
; Title:      SLR_Calc_AB_MSE_R8_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop

SRC_TYPE textequ <REAL8>
ProcName textequ <SLR_Calc_AB_MSE_R8_SCL>
SLR_MSE = 1

; --------------------------------------------------------------------------------------------------
; Procedure:  SLR_Calc_AB_MSE_R8_SCL
; Purpose:    Calculate the Slope (A) and Intercept (B) values of the linear equation y = A*x + B
;             that minimize mean squared error (MSE) and the MSE value of an array of REAL8s.
; Arguments:  Arg1: -> SLR_DATA structure, prepared with SLR_Init.
; Return:     eax = TRUE is succeeded, otherwise FALSE.

% include &ObjMemPath&Common\SLR_Calc_SCL_XP.inc

end
