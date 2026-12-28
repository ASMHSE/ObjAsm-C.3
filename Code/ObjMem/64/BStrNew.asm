; ==================================================================================================
; Title:      BStrNew.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\BStrNew_X.inc.
;               - 32 bit: no longer allocates twice the needed memory.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrNew
; Purpose:    Allocate an new copy of the source BSTR.
;             If the pointer to the source string is NULL, BStrNew returns NULL and doesn't
;             allocate any heap space. Otherwise, BStrNew makes a duplicate of the source string
;             (an empty source BSTR results in a new empty BSTR).
;             The allocated space is Length(String) + 1 character.
; Arguments:  Arg1: -> Source BSTR.
; Return:     rax -> New BSTR copy or NULL.

% include &ObjMemPath&Common\BStrNew_X.inc

end
