; ==================================================================================================
; Title:      BStrReplaceWithCopy_SSE2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_SSE2

ProcName textequ <BStrReplaceWithCopy_SSE2>
SIMD_SUFFIX textequ <_SSE2>

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrReplaceWithCopy_SSE2
; Purpose:    Dispose a BSTR and replace it with a copy of another BSTR.
; Arguments:  Arg1: -> BSTR to be replaced.
;             Arg2: -> Replacing source BSTR.
; Return:     rax -> Replacing BSTR copy or NULL if failed.

% include &ObjMemPath&Common\BStrReplaceWithCopy_X.inc

end
