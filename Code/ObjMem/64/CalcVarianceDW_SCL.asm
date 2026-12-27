; ==================================================================================================
; Title:      CalcVarianceDW_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop

SRC_TYPE textequ <DWORD>
ProcName textequ <CalcVarianceDW_SCL>

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcVarianceDW_SCL
; Purpose:    Calculate the population variance of an array of SDWORDs.
; Arguments:  Arg1: -> Array of SDWORDs.
;             Arg2: Array count.
;             Arg3: -> REAL8 Variance.
; Return:     eax = TRUE is succeeded, otherwise FALSE.

% include &ObjMemPath&Common\CalcVariance_SCL_XP.inc

end
