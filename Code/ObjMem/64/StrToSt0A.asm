; ==================================================================================================
; Title:      StrToSt0A.asm
; Author:     G. Friedrich
; Version:    C.1.3
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\StrToSt0_AX.inc.
;             Version C.1.2, December 2026
;               - TARGET_STR_TYPE is set.
;             Version C.1.3, December 2026
;               - New code in Common\StrToSt0_TX.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <StrToSt0A>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrToSt0A
; Purpose:    Load an ANSI string representation of a floating point number into the st(0)
;             FPU register.
; Arguments:  Arg1: -> ANSI string floating point number.
; Return:     eax = Result code f_OK or f_ERROR.
; Notes:      - Based on the work of Raymond Filiatreault (FpuLib).
;             - Source string should not be greater than 19 chars + zero terminator.

% include &ObjMemPath&Common\StrToSt0_TX.inc

end
