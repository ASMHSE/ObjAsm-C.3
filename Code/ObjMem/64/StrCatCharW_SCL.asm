; ==================================================================================================
; Title:      StrCatCharW_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <StrCatCharW_SCL>
SIMD_SUFFIX textequ <_SCL>
CAT_LIMITED = FALSE

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCatCharW_SCL
; Purpose:    Append a character to the end of a string.
; Arguments:  Arg1: -> Destination string.
;             Arg2: Character.
; Return:     Nothing.

% include &ObjMemPath&Common\StrCatChar_SCL_TX.inc

end
