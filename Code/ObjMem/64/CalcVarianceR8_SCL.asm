; ==================================================================================================
; Title:      CalcVarianceR8_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop

SRC_TYPE textequ <REAL8>
ProcName textequ <CalcVarianceR8_SCL>

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcVarianceR8_SCL
; Purpose:    Calculate the population variance of an array of REAL8s.
; Arguments:  Arg1: -> Array of REAL8s.
;             Arg2: Array count.
;             Arg3: -> REAL8 Variance.
; Return:     eax = TRUE is succeeded, otherwise FALSE.

% include &ObjMemPath&Common\CalcVariance_SCL_XP.inc

end
