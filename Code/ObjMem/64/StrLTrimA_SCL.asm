; ==================================================================================================
; Title:      StrLTrimA_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <StrLTrimA_SCL>
SIMD_SUFFIX textequ <_SCL>
TRIM_LEFT = TRUE
TRIM_RIGHT = FALSE

; --------------------------------------------------------------------------------------------------
; Procedure:  StrLTrimA_SCL
; Purpose:    Trim blank and tab characters from the beginning of a string.
; Arguments:  Arg1: -> Destination character buffer.
;             Arg2: -> Source string. It may overlap the destination in any way.
; Return:     eax = Number of characters in the destination buffer, excluding the ZTC.

% include &ObjMemPath&Common\StrTrim_SCL_TX.inc

end
