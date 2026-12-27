; ==================================================================================================
; Title:      GetBottomWindow.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\GetBottomWindow_X.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
% include &ObjMemPath&ObjMemWin.cop

; --------------------------------------------------------------------------------------------------
; Procedure:  GetBottomWindow
; Purpose:    Get the Z order bottom child window HANDLE.
; Arguments:  Arg1: Parent HWND.
; Return:     eax = Z order bottom child window HANDLE.

% include &ObjMemPath&Common\GetBottomWindow_X.inc

end
