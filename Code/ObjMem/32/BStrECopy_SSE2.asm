; ==================================================================================================
; Title:      BStrECopy_SSE2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_SSE2

ProcName textequ <BStrECopy_SSE2>
SIMD_SUFFIX textequ <_SSE2>

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrECopy_SSE2
; Purpose:    Copy a BSTR to a buffer and return the address of the ZTC.
;             Source and destination strings may overlap.
; Arguments:  Arg1: -> Destination BSTR buffer.
;             Arg2: -> Source BSTR buffer.
; Return:     eax -> ZTC.

% include &ObjMemPath&Common\BStrECopy_X.inc

end
