; ==================================================================================================
; Title:      StrEndW_AVX2.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             Version C.1.1, December 2026
;               - New code in Common\StrEnd_SIMD_TX.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_AVX2

ProcName textequ <StrEndW_AVX2>
SIMD_SUFFIX textequ <_AVX2>
$Result textequ <RESULT_END>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrEndW_AVX2
; Purpose:    Get the address of the zero character that terminates the string.
; Arguments:  Arg1: -> String.
; Return:     eax -> ZTC.

% include &ObjMemPath&Common\StrEnd_SIMD_TX.inc

end
