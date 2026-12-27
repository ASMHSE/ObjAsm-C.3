; ==================================================================================================
; Title:      StrSpanW_AVX2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_AVX2

ProcName textequ <StrSpanW_AVX2>
SIMD_SUFFIX textequ <_AVX2>
SPAN_NOT = FALSE

; --------------------------------------------------------------------------------------------------
; Procedure:  StrSpanW_AVX2
; Purpose:    Count the characters at the beginning of a string that belong to a character set.
; Arguments:  Arg1: -> String.
;             Arg2: -> Character set (string).
; Return:     eax = Number of characters.

% include &ObjMemPath&Common\StrSpan_SIMD_TX.inc

end
