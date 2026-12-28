; ==================================================================================================
; Title:      IsPntInRect.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\IsPntInRect_X.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop

; --------------------------------------------------------------------------------------------------
; Procedure:  IsPntInRect
; Purpose:    Check if a point is within a rect.
; Arguments:  Arg1: -> POINT.
;             Arg2: -> RECT
; Return:     rax = TRUE or FALSE.

% include &ObjMemPath&Common\IsPntInRect_X.inc

end
