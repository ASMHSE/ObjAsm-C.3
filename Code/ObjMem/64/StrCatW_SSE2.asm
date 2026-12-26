; ==================================================================================================
; Title:      StrCatW_SSE2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_SSE2

ProcName textequ <StrCatW_SSE2>
SIMD_SUFFIX textequ <_SSE2>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCatW_SSE2
; Purpose:    Append a WIDE string to another. The destination buffer must have enough room for
;             both strings.
; Arguments:  Arg1: -> Destination WIDE string.
;             Arg2: -> Source WIDE string.
; Return:     eax = Number of added BYTEs.

% include &ObjMemPath&Common\StrCat_TX.inc

end
