; ==================================================================================================
; Title:      StrLIScanW_AVX2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_AVX2

ProcName textequ <StrLIScanW_AVX2>
SIMD_SUFFIX textequ <_AVX2>
SCAN_LAST = FALSE

; --------------------------------------------------------------------------------------------------
; Procedure:  StrLIScanW_AVX2
; Purpose:    Scan from the beginning of a string for a character without case sensitivity.
;             Only the letters "A".."Z" and "a".."z" are compared without case sensitivity.
; Arguments:  Arg1: -> String.
;             Arg2: Character to search for.
; Return:     rax -> Character address or NULL if not found. The ZTC is never found.

% include &ObjMemPath&Common\StrIScan_SIMD_TX.inc

end
