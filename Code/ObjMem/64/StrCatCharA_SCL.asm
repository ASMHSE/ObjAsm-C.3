; ==================================================================================================
; Title:      StrCatCharA_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <StrCatCharA_SCL>
SIMD_SUFFIX textequ <_SCL>
CAT_LIMITED = FALSE

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCatCharA_SCL
; Purpose:    Append a character to the end of a string.
; Arguments:  Arg1: -> Destination string.
;             Arg2: Character.
; Return:     Nothing.

% include &ObjMemPath&Common\StrCatChar_SCL_TX.inc

end
