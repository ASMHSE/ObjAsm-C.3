; ==================================================================================================
; Title:      StrSpanA_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <StrSpanA_SCL>
SIMD_SUFFIX textequ <_SCL>
SPAN_NOT = FALSE

; --------------------------------------------------------------------------------------------------
; Procedure:  StrSpanA_SCL
; Purpose:    Count the characters at the beginning of a string that belong to a character set.
; Arguments:  Arg1: -> String.
;             Arg2: -> Character set (string).
; Return:     eax = Number of characters.

% include &ObjMemPath&Common\StrSpan_SCL_TX.inc

end
