; ==================================================================================================
; Title:      IsScrollBarVisible.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\IsScrollbarVisible_X.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop

; --------------------------------------------------------------------------------------------------
; Procedure:  IsScrollBarVisible
; Purpose:    Determine if a Scrollbar is currently visible.
; Arguments:  Arg1: Main window HANDLE that the scrollbar belongs to.
;             Arg2: Scrollbar type [SB_HORZ or SB_VERT].
; Return:     eax = TRUE if the scrollbar is visible, otherwise FALSE.

% include &ObjMemPath&Common\IsScrollbarVisible_X.inc

end
