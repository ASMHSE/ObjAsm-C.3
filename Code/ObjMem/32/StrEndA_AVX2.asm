; ==================================================================================================
; Title:      StrEndA_AVX2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_AVX2

ProcName textequ <StrEndA_AVX2>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrEndA_AVX2
; Purpose:    Get the address of the zero character that terminates the string.
; Arguments:  Arg1: -> String.
; Return:     eax -> ZTC.

% include &ObjMemPath&Common\StrEnd_AVX2_TX.inc

end
