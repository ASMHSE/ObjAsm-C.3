; ==================================================================================================
; Title:      StrLengthA_AVX.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, May 2026
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\StrLength_TX.inc.
;             Version C.1.2, December 2026
;               - New code in Common\StrEnd_SIMD_TX.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_AVX

ProcName textequ <StrLengthA_AVX>
SIMD_SUFFIX textequ <_AVX>
$Result textequ <RESULT_LENGTH>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrLengthA_AVX
; Purpose:    Determine the length of an ANSI string not including the zero terminating character.
; Arguments:  Arg1: -> Source ANSI string.
; Return:     eax = Length of the string in characters.

% include &ObjMemPath&Common\StrEnd_SIMD_TX.inc

end
