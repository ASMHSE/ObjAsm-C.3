; ==================================================================================================
; Title:      StrECatA_SSE2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_SSE2

ProcName textequ <StrECatA_SSE2>
SIMD_SUFFIX textequ <_SSE2>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrECatA_SSE2
; Purpose:    Append an ANSI string to another and return the address of the ZTC. The destination
;             buffer must have enough room for both strings.
; Arguments:  Arg1: -> Destination ANSI string.
;             Arg2: -> Source ANSI string.
; Return:     eax -> ZTC.

% include &ObjMemPath&Common\StrECat_TX.inc

end
