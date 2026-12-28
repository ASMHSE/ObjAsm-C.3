; ==================================================================================================
; Title:      BStrCNew.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\BStrCNew_X.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrCNew
; Purpose:    Allocate a new copy of the source BSTR with length limitation.
;             If the pointer to the source string is NULL, BStrCNew returns NULL and doesn't
;             allocate any space. Otherwise, StrCNew makes a duplicate of the source string.
;             The maximal size of the new string is limited to the second parameter.
; Arguments:  Arg1: -> Source BSTR.
;             Arg2: Maximal character count.
; Return:     rax -> New BSTR copy or NULL.

% include &ObjMemPath&Common\BStrCNew_X.inc

end
