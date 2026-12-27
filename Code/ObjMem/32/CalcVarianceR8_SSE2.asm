; ==================================================================================================
; Title:      CalcVarianceR8_SSE2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_SSE2

SRC_TYPE textequ <REAL8>
ProcName textequ <CalcVarianceR8_SSE2>

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcVarianceR8_SSE2
; Purpose:    Calculate the population variance of an array of REAL8s.
; Arguments:  Arg1: -> Array of REAL8s.
;             Arg2: Array count.
;             Arg3: -> REAL8 Variance.
; Return:     eax = TRUE is succeeded, otherwise FALSE.

% include &ObjMemPath&Common\CalcVariance_SSE2_XP.inc

end
