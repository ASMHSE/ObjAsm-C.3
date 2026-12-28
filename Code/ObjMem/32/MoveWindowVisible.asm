; ==================================================================================================
; Title:      MoveWindowVisible.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\MoveWindowVisible_X.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
% include &ObjMemPath&ObjMemWin.cop

; --------------------------------------------------------------------------------------------------
; Procedure:  MoveWindowVisible
; Purpose:    On a multimonitor system, move a window but remain always in the visible region.
; Arguments:  Arg1: HANDLE of the Window to move.
;             Arg2: Target X position in pixel.
;             Arg3: Target Y position in pixel.
; Return:     Nothing.

% include &ObjMemPath&Common\MoveWindowVisible_X.inc

end
