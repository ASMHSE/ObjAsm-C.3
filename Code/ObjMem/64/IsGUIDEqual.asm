; ==================================================================================================
; Title:      IsGUIDEqual.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\IsGUIDEqual_X.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop

; --------------------------------------------------------------------------------------------------
; Procedure:  IsGUIDEqual
; Purpose:    Compare 2 GUIDs.
; Arguments:  Arg1: -> GUID1
;             Arg2: -> GUID2.
; Return:     rax = TRUE if they are equal, otherwise FALSE.

% include &ObjMemPath&Common\IsGUIDEqual_X.inc

end
