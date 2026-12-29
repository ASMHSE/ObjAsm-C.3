; ==================================================================================================
; Title:      BStrMid_SSE2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_SSE2

ProcName textequ <BStrMid_SSE2>
SIMD_SUFFIX textequ <_SSE2>

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrMid_SSE2
; Purpose:    Extract a substring from a BSTR string.
; Arguments:  Arg1: -> Destination BSTR buffer.
;             Arg2: -> Source BSTR.
;             Arg3: Start character index. Index ranges [0 .. length-1].
;             Arg4: Character count.
; Return:     eax = Number of copied characters.

% include &ObjMemPath&Common\BStrMid_X.inc

end
