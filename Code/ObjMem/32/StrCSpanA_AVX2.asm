; ==================================================================================================
; Title:      StrCSpanA_AVX2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_AVX2

ProcName textequ <StrCSpanA_AVX2>
SIMD_SUFFIX textequ <_AVX2>
SPAN_NOT = TRUE

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCSpanA_AVX2
; Purpose:    Count the characters at the beginning of a string that do not belong to a character
;             set.
; Arguments:  Arg1: -> String.
;             Arg2: -> Character set (string).
; Return:     eax = Number of characters. It is the string length if no character of the set was
;             found.

% include &ObjMemPath&Common\StrSpan_SIMD_TX.inc

end
