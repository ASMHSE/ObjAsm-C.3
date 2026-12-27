; ==================================================================================================
; Title:      StrIPosW_SSE2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_SSE2

ProcName textequ <StrIPosW_SSE2>
SIMD_SUFFIX textequ <_SSE2>
FIND_ICASE = TRUE
FIND_LIMITED = FALSE
FIND_LAST = FALSE

; --------------------------------------------------------------------------------------------------
; Procedure:  StrIPosW_SSE2
; Purpose:    Find a string in another string without case sensitivity.
;             Only the letters "A".."Z" and "a".."z" are compared without case sensitivity.
; Arguments:  Arg1: -> Source string.
;             Arg2: -> Searched string.
; Return:     rax -> First occurrence or NULL if not found.
; Notes:      If the searched string is empty, NULL is returned, like StrPos does.

% include &ObjMemPath&Common\StrFind_SIMD_TX.inc

end
