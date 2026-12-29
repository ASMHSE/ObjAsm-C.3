; ==================================================================================================
; Title:      BStrRepChr_AVX.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_AVX

ProcName textequ <BStrRepChr_AVX>
SIMD_SUFFIX textequ <_AVX>

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrRepChr_AVX
; Purpose:    Create a new BSTR filled with a given char.
; Arguments:  Arg1: Used character.
;             Arg2: Repetition count.
; Return:     rax -> New BSTR or NULL if failed.

% include &ObjMemPath&Common\BStrRepChr_X.inc

end
