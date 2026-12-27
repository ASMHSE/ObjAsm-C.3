; ==================================================================================================
; Title:      StrPosA_SSE2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_SSE2

ProcName textequ <StrPosA_SSE2>
POS_LIMITED = FALSE

; --------------------------------------------------------------------------------------------------
; Procedure:  StrPosA_SSE2
; Purpose:    Find the first occurrence of string 2 in string 1.
; Arguments:  Arg1: -> ANSI string to look in.
;             Arg2: -> ANSI string to search for.
; Return:     eax -> Occurrence or NULL if not found or if string 2 is empty.

% include &ObjMemPath&Common\StrPos_SSE2_TX.inc

end
