; ==================================================================================================
; Title:      StrCECopyW_AVX2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_AVX2

ProcName textequ <StrCECopyW_AVX2>
SIMD_SUFFIX textequ <_AVX2>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCECopyW_AVX2
; Purpose:    Copy a string to a destination buffer with length limitation and return the
;             address of the ZTC.
;             The destination buffer must have enough room for dMaxChars characters + ZTC or, if the
;             source string is shorter, for the source string including the ZTC.
;             Source and destination may overlap.
; Arguments:  Arg1: -> Destination buffer.
;             Arg2: -> Source string.
;             Arg3: Maximal number of characters to copy, excluding the ZTC.
; Return:     rax -> ZTC.

% include &ObjMemPath&Common\StrCECopy_TX.inc

end
