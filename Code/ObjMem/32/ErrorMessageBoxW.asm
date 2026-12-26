; ==================================================================================================
; Title:      ErrorMessageBoxW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to ErrorMessageBox_TX.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <ErrorMessageBoxW>

; --------------------------------------------------------------------------------------------------
; Procedure:  ErrorMessageBoxW
; Purpose:    Show a messagebox containing an user string and the system error string.
; Arguments:  Arg1: Messagebox parent window HANDLE.
;             Arg2: -> User WIDE string.
;             Arg3: Locale ID.
;             Arg4: API error code.
; Return:     Nothing.

% include &ObjMemPath&Common\ErrorMessageBox_TX.inc

end
