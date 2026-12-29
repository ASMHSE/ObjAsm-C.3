; ==================================================================================================
; Title:      StrTitleW_SSE2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_SSE2

ProcName textequ <StrTitleW_SSE2>
SIMD_SUFFIX textequ <_SSE2>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrTitleW_SSE2
; Purpose:    Capitalize the first character of each word. The rest is converted to lowercase.
; Arguments:  Arg1: -> Source WIDE string.
; Return:     rax -> Converted WIDE String.

% include &ObjMemPath&Common\StrTitle_TX.inc

end
