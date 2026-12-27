; ==================================================================================================
; Title:      StrSubstA_AVX2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_AVX2

ProcName textequ <StrSubstA_AVX2>
SIMD_SUFFIX textequ <_AVX2>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrSubstA_AVX2
; Purpose:    Copy a string and replace all occurrences of a string by another string. The search is
;             case sensitive and runs from left to right. Replaced text is not searched again.
; Arguments:  Arg1: -> Destination buffer or NULL to calculate only the length. It must have enough
;                   room for the result including the ZTC and must not overlap the other strings.
;             Arg2: -> Source string.
;             Arg3: -> Searched string. If it is empty, nothing is replaced.
;             Arg4: -> Replacing string. It can be empty.
; Return:     eax = Length of the result in characters, not including the ZTC.

% include &ObjMemPath&Common\StrSubst_TX.inc

end
