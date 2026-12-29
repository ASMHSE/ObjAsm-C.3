; ==================================================================================================
; Title:      BStrLeft_SSE2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_SSE2

ProcName textequ <BStrLeft_SSE2>
SIMD_SUFFIX textequ <_SSE2>

; --------------------------------------------------------------------------------------------------
; Procedure: BStrLeft
; Purpose:   Extract the left n characters of the source BSTR.
; Arguments: Arg1: -> Destination BSTR buffer.
;            Arg2: -> Source BSTR.
; Return:    eax = Number of copied characters, not including the ZTC.

% include &ObjMemPath&Common\BStrLeft_X.inc

end
