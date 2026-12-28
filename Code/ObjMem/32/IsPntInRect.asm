; ==================================================================================================
; Title:      IsPntInRect.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release. Based on code of The Svin.
;             Version C.1.1, December 2026
;               - Code moved to Common\IsPntInRect_X.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
% include &ObjMemPath&ObjMemWin.cop

; --------------------------------------------------------------------------------------------------
; Procedure:  IsPntInRect
; Purpose:    Check if a point is within a rect.
;             If rect.left = rect.right = 0, the point.x is considdered inside. Idem for y coord.
; Arguments:  Arg1: -> POINT.
;             ARg2: -> RECT
; Return:     eax = TRUE or FALSE.

% include &ObjMemPath&Common\IsPntInRect_X.inc

end
