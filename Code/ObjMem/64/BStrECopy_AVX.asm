; ==================================================================================================
; Title:      BStrECopy_AVX.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_AVX

ProcName textequ <BStrECopy_AVX>
SIMD_SUFFIX textequ <_AVX>

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrECopy_AVX
; Purpose:    Copy a BSTR to a buffer and return the address of the ZTC.
;             Source and destination strings may overlap.
; Arguments:  Arg1: -> Destination BSTR buffer.
;             Arg2: -> Source BSTR buffer.
; Return:     rax -> ZTC.

% include &ObjMemPath&Common\BStrECopy_X.inc

end
