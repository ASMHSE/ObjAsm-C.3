; ==================================================================================================
; Title:      StrToSt0W.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\StrToSt0_WX.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
% include &ObjMemPath&ObjMemWin.cop

; --------------------------------------------------------------------------------------------------
; Procedure:  StrToSt0W
; Purpose:    Load a WIDE string representation of a floating point number into the st(0)
;             FPU register.
; Arguments:  Arg1: -> WIDE string floating point number.
; Return:     eax = Result code f_OK or f_ERROR.
; Note:       - Based on the work of Raymond Filiatreault (FpuLib).
;             - Source string should not be greater than 19 chars + zero terminator.

% include &ObjMemPath&Common\StrToSt0_WX.inc

end
