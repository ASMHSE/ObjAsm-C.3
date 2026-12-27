; ==================================================================================================
; Title:      StrDeleteA_SSE2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_SSE2

ProcName textequ <StrDeleteA_SSE2>
SIMD_SUFFIX textequ <_SSE2>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrDeleteA_SSE2
; Purpose:    Remove characters from a string.
; Arguments:  Arg1: -> String.
;             Arg2: Zero based index of the first character to remove. If it is beyond the end,
;                   nothing is removed.
;             Arg3: Number of characters to remove. -1 = all up to the end.
; Return:     eax = New string length in characters.

% include &ObjMemPath&Common\StrDelete_TX.inc

end
