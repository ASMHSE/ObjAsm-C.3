; ==================================================================================================
; Title:      StrCCatA_AVX2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_AVX2

ProcName textequ <StrCCatA_AVX2>
SIMD_SUFFIX textequ <_AVX2>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCCatA_AVX2
; Purpose:    Append a string to another with length limitation.
;             The destination buffer must have enough room for dMaxChars characters + ZTC.
;             Nothing is changed if the destination string already has dMaxChars or more characters.
; Arguments:  Arg1: -> Destination string.
;             Arg2: -> Source string.
;             Arg3: Maximal number of characters of the destination string, excluding the ZTC.
; Return:     eax = Number of added BYTEs.

% include &ObjMemPath&Common\StrCCat_TX.inc

end
