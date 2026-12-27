; ==================================================================================================
; Title:      StrCatCharW_SSE2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_SSE2

ProcName textequ <StrCatCharW_SSE2>
SIMD_SUFFIX textequ <_SSE2>
CAT_LIMITED = FALSE

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCatCharW_SSE2
; Purpose:    Append a character to the end of a string.
; Arguments:  Arg1: -> Destination string.
;             Arg2: Character.
; Return:     Nothing.

% include &ObjMemPath&Common\StrCatChar_SIMD_TX.inc

end
