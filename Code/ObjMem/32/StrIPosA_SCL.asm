; ==================================================================================================
; Title:      StrIPosA_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <StrIPosA_SCL>
SIMD_SUFFIX textequ <_SCL>
FIND_ICASE = TRUE
FIND_LIMITED = FALSE
FIND_LAST = FALSE

; --------------------------------------------------------------------------------------------------
; Procedure:  StrIPosA_SCL
; Purpose:    Find a string in another string without case sensitivity.
;             Only the letters "A".."Z" and "a".."z" are compared without case sensitivity.
; Arguments:  Arg1: -> Source string.
;             Arg2: -> Searched string.
; Return:     eax -> First occurrence or NULL if not found.
; Notes:      If the searched string is empty, NULL is returned, like StrPos does.

% include &ObjMemPath&Common\StrFind_SCL_TX.inc

end
