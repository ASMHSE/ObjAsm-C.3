; ==================================================================================================
; Title:      StrRevA_AVX2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_AVX2

ProcName textequ <StrRevA_AVX2>
SIMD_SUFFIX textequ <_AVX2>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrRevA_AVX2
; Purpose:    Reverse the characters of a string in place.
;             WIDE: surrogate pairs are not kept together.
; Arguments:  Arg1: -> String.
; Return:     rax -> String.

% include &ObjMemPath&Common\StrRev_SIMD_TX.inc

end
