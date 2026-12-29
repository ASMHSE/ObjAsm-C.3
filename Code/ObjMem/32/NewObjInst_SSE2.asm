; ==================================================================================================
; Title:      NewObjInst_SSE2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_SSE2

ProcName textequ <NewObjInst_SSE2>
SIMD_SUFFIX textequ <_SSE2>

; --------------------------------------------------------------------------------------------------
; Procedure:  NewObjInst_SSE2
; Purpose:    Create an object instance from an object ID.
; Arguments:  Arg1: Object ID.
; Return:     eax -> New object instance or NULL if failed.

% include &ObjMemPath&Common\NewObjInst_X.inc

end
