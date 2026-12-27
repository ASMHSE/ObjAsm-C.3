; ==================================================================================================
; Title:      StrIStartsWithA_AVX2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_AVX2

ProcName textequ <StrIStartsWithA_AVX2>
SIMD_SUFFIX textequ <_AVX2>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrIStartsWithA_AVX2
; Purpose:    Compare the beginning of a string without case sensitivity.
;             Only the letters "A".."Z" and "a".."z" are compared without case sensitivity.
; Arguments:  Arg1: -> Analyzed string.
;             Arg2: -> Prefix string.
; Return:     eax = TRUE if the beginning matches, otherwise FALSE. An empty prefix always matches.

% include &ObjMemPath&Common\StrIStartsWith_SIMD_TX.inc

end
