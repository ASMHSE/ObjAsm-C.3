; ==================================================================================================
; Title:      StrCCatCharA_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <StrCCatCharA_SCL>
SIMD_SUFFIX textequ <_SCL>
CAT_LIMITED = TRUE

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCCatCharA_SCL
; Purpose:    Append a character to the end of a string with length limitation.
;             Nothing is changed if the string already has dMaxChars or more characters.
; Arguments:  Arg1: -> Destination string.
;             Arg2: Character.
;             Arg3: Maximal number of characters of the destination string, excluding the ZTC.
;                   -1 = no limitation.
; Return:     Nothing.

% include &ObjMemPath&Common\StrCatChar_SCL_TX.inc

end
