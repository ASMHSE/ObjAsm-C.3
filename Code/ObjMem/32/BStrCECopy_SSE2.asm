; ==================================================================================================
; Title:      BStrCECopy_SSE2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_SSE2

ProcName textequ <BStrCECopy_SSE2>
SIMD_SUFFIX textequ <_SSE2>

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrCECopy_SSE2
; Purpose:    Copy the source BSTR with length limitation and return the ZTC address.
;             The destination buffer should hold the maximum number of characters + 1.
; Arguments:  Arg1: -> Destination BSTR buffer.
;             Arg2: -> Source BSTR.
;             Arg3: Maximal number of characters.
; Return:     eax -> ZTC.

% include &ObjMemPath&Common\BStrCECopy_X.inc

end
