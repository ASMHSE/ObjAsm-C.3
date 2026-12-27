; ==================================================================================================
; Title:      StrCCatCharA_AVX2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_AVX2

ProcName textequ <StrCCatCharA_AVX2>
SIMD_SUFFIX textequ <_AVX2>
CAT_LIMITED = TRUE

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCCatCharA_AVX2
; Purpose:    Append a character to the end of a string with length limitation.
;             Nothing is changed if the string already has dMaxChars or more characters.
; Arguments:  Arg1: -> Destination string.
;             Arg2: Character.
;             Arg3: Maximal number of characters of the destination string, excluding the ZTC.
;                   -1 = no limitation.
; Return:     Nothing.

% include &ObjMemPath&Common\StrCatChar_SIMD_TX.inc

end
