; ==================================================================================================
; Title:      StrDispose.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\StrDispose_X.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop

; --------------------------------------------------------------------------------------------------
; Procedure:  StrDispose
; Purpose:    Free the memory allocated for the string using StrNew, StrCNew, StrLENew or
;             StrAlloc.
;             If the pointer to the string is NULL, StrDispose does nothing.
; Arguments:  Arg1: -> String.
; Return:     Nothing.

% include &ObjMemPath&Common\StrDispose_X.inc

end
