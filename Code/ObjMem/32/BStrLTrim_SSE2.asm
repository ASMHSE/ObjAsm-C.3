; ==================================================================================================
; Title:      BStrLTrim_SSE2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_SSE2

ProcName textequ <BStrLTrim_SSE2>
SIMD_SUFFIX textequ <_SSE2>
TRIM_SIDE textequ <L>

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrLTrim_SSE2
; Purpose:    Trim blank characters from the beginning of a BSTR.
; Arguments:  Arg1: -> Destination BSTR buffer.
;             Arg2: -> Source BSTR.
; Return:     eax = Length of the destination BSTR in characters.

% include &ObjMemPath&Common\BStrTrim_X.inc

end
