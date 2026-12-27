; ==================================================================================================
; Title:      StrLIScanA_SSE2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_SSE2

ProcName textequ <StrLIScanA_SSE2>
SIMD_SUFFIX textequ <_SSE2>
SCAN_LAST = FALSE

; --------------------------------------------------------------------------------------------------
; Procedure:  StrLIScanA_SSE2
; Purpose:    Scan from the beginning of a string for a character without case sensitivity.
;             Only the letters "A".."Z" and "a".."z" are compared without case sensitivity.
; Arguments:  Arg1: -> String.
;             Arg2: Character to search for.
; Return:     eax -> Character address or NULL if not found. The ZTC is never found.

% include &ObjMemPath&Common\StrIScan_SIMD_TX.inc

end
