; ==================================================================================================
; Title:      BStrCopy_AVX.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_AVX

ProcName textequ <BStrCopy_AVX>
SIMD_SUFFIX textequ <_AVX>

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrCopy_AVX
; Purpose:    Copy a BSTR to a destination buffer.
; Arguments:  Arg1: Destination BSTR buffer.
;             Arg2: Source BSTR.
; Return:     Nothing.

% include &ObjMemPath&Common\BStrCopy_X.inc

end
