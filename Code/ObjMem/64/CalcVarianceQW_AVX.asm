; ==================================================================================================
; Title:      CalcVarianceQW_AVX.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_AVX

SRC_TYPE textequ <QWORD>
ProcName textequ <CalcVarianceQW_AVX>

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcVarianceQW_AVX
; Purpose:    Calculate the population variance of an array of SQWORDs.
; Arguments:  Arg1: -> Array of SQWORDs.
;             Arg2: Array count.
;             Arg3: -> REAL8 Variance.
; Return:     eax = TRUE is succeeded, otherwise FALSE.

% include &ObjMemPath&Common\CalcVariance_AVX_XP.inc

end
