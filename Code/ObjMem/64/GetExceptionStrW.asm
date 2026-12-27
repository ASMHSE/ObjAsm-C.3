; ==================================================================================================
; Title:      GetExceptionStrW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\GetExceptionStr_TX.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <GetExceptionStrW>

; --------------------------------------------------------------------------------------------------
; Procedure:  GetExceptionStrW
; Purpose:    Translate an exception code to a WIDE string.
; Arguments:  Arg1: Exception code.
; Return:     rax -> WIDE string.

% include &ObjMemPath&Common\GetExceptionStr_TX.inc

end
