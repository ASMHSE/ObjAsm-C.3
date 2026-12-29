; ==================================================================================================
; Title:      StrLengthA_AVX2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_AVX2

ProcName textequ <StrLengthA_AVX2>
SIMD_SUFFIX textequ <_AVX2>
$Result textequ <RESULT_LENGTH>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrLengthA_AVX2
; Purpose:    Determine the length of an ANSI string not including the zero terminating character.
; Arguments:  Arg1: -> Source ANSI string.
; Return:     eax = Length of the string in characters.

% include &ObjMemPath&Common\StrEnd_SIMD_TX.inc

end
