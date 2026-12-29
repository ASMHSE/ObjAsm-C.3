; ==================================================================================================
; Title:      BStrCat_SSE2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_SSE2

ProcName textequ <BStrCat_SSE2>
SIMD_SUFFIX textequ <_SSE2>

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrCat_SSE2
; Purpose:    Concatenate 2 BSTRs.
; Arguments:  Arg1: Destination BSTR.
;             Arg2: Source BSTR.
; Return:     Nothing.

% include &ObjMemPath&Common\BStrCat_X.inc

end
