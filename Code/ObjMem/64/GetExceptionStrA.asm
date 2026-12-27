; ==================================================================================================
; Title:      GetExceptionStrA.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\GetExceptionStr_TX.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <GetExceptionStrA>

; --------------------------------------------------------------------------------------------------
; Procedure:  GetExceptionStrA
; Purpose:    Translate an exception code to an ANSI string.
; Arguments:  Arg1: Exception code.
; Return:     rax -> ANSI string.

% include &ObjMemPath&Common\GetExceptionStr_TX.inc

end
