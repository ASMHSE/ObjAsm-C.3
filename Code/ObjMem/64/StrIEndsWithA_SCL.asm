; ==================================================================================================
; Title:      StrIEndsWithA_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <StrIEndsWithA_SCL>
SIMD_SUFFIX textequ <_SCL>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrIEndsWithA_SCL
; Purpose:    Compare the ending of a string without case sensitivity.
;             Only the letters "A".."Z" and "a".."z" are compared without case sensitivity.
; Arguments:  Arg1: -> Analyzed string.
;             Arg2: -> Suffix string.
; Return:     eax = TRUE if the ending matches, otherwise FALSE. An empty suffix always matches.

% include &ObjMemPath&Common\StrIEndsWith_TX.inc

end
