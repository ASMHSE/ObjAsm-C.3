; ==================================================================================================
; Title:      SetExceptionMessageA.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, February 2026
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\SetExceptionMessage_TX.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <SetExceptionMessageA>

; --------------------------------------------------------------------------------------------------
; Procedure:  SetExceptionMessageA
; Purpose:    Install a final exception handler that displays a messagebox showing detailed exception
;             information and a user text.
; Arguments:  Arg1: -> User ANSI message string.
;             Arg2: -> Messagebox ANSI title string.
;             Arg3: -> Callback procedure fired when an exception reaches the final handler.
;                   If the callback returns zero, the messagebox is displayed, otherwise
;                   EXCEPTION_EXECUTE_HANDLER is passed to the OS without showing the messagebox.
;                   If this parameter is NULL, the messgebox is displayed.
; Return:     Nothing.

% include &ObjMemPath&Common\SetExceptionMessage_TX.inc

end
