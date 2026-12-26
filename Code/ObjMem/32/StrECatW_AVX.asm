; ==================================================================================================
; Title:      StrECatW_AVX.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_AVX

ProcName textequ <StrECatW_AVX>
SIMD_SUFFIX textequ <_AVX>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrECatW_AVX
; Purpose:    Append a WIDE string to another and return the address of the ZTC. The destination
;             buffer must have enough room for both strings.
; Arguments:  Arg1: -> Destination WIDE string.
;             Arg2: -> Source WIDE string.
; Return:     eax -> ZTC.

% include &ObjMemPath&Common\StrECat_TX.inc

end
