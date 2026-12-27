; ==================================================================================================
; Title:      StrLRTrimA_AVX2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_AVX2

ProcName textequ <StrLRTrimA_AVX2>
SIMD_SUFFIX textequ <_AVX2>
TRIM_LEFT = TRUE
TRIM_RIGHT = TRUE

; --------------------------------------------------------------------------------------------------
; Procedure:  StrLRTrimA_AVX2
; Purpose:    Trim blank and tab characters from the beginning and the end of a string.
; Arguments:  Arg1: -> Destination character buffer.
;             Arg2: -> Source string. It may overlap the destination in any way.
; Return:     eax = Number of characters in the destination buffer, excluding the ZTC.

% include &ObjMemPath&Common\StrTrim_SIMD_TX.inc

end
