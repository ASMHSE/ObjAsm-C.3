; ==================================================================================================
; Title:      StrSizeW_AVX2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_AVX2

ProcName textequ <StrSizeW_AVX2>
SIMD_SUFFIX textequ <_AVX2>
$Result textequ <RESULT_SIZE>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrSizeW_AVX2
; Purpose:    Determine the size of a WIDE string including the zero terminating character.
; Arguments:  Arg1: -> Source WIDE string.
; Return:     eax = String size in BYTEs.

% include &ObjMemPath&Common\StrEnd_SIMD_TX.inc

end
