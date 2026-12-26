; ==================================================================================================
; Title:      StrCatA_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <StrCatA_SCL>
SIMD_SUFFIX textequ <_SCL>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCatA_SCL
; Purpose:    Append an ANSI string to another. The destination buffer must have enough room for
;             both strings.
; Arguments:  Arg1: -> Destination ANSI string.
;             Arg2: -> Source ANSI string.
; Return:     eax = Number of added BYTEs.

% include &ObjMemPath&Common\StrCat_TX.inc

end
