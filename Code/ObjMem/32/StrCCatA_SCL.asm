; ==================================================================================================
; Title:      StrCCatA_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <StrCCatA_SCL>
SIMD_SUFFIX textequ <_SCL>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCCatA_SCL
; Purpose:    Append a string to another with length limitation.
;             The destination buffer must have enough room for dMaxChars characters + ZTC.
;             Nothing is changed if the destination string already has dMaxChars or more characters.
; Arguments:  Arg1: -> Destination string.
;             Arg2: -> Source string.
;             Arg3: Maximal number of characters of the destination string, excluding the ZTC.
; Return:     eax = Number of added BYTEs.

% include &ObjMemPath&Common\StrCCat_TX.inc

end
