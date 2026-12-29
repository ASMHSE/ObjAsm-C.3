; ==================================================================================================
; Title:      BStrCat_AVX.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_AVX

ProcName textequ <BStrCat_AVX>
SIMD_SUFFIX textequ <_AVX>

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrCat_AVX
; Purpose:    Concatenate 2 BSTRs.
; Arguments:  Arg1: Destination BSTR.
;             Arg2: Source BSTR.
; Return:     Nothing.

% include &ObjMemPath&Common\BStrCat_X.inc

end
