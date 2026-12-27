; ==================================================================================================
; Title:      StrCIPosA_SSE2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_SSE2

ProcName textequ <StrCIPosA_SSE2>
SIMD_SUFFIX textequ <_SSE2>
FIND_ICASE = TRUE
FIND_LIMITED = TRUE
FIND_LAST = FALSE

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCIPosA_SSE2
; Purpose:    Find a string in another string without case sensitivity and with length limitation.
;             Only the letters "A".."Z" and "a".."z" are compared without case sensitivity.
;             Characters beyond dMaxChars are not evaluated, so the source string may have no ZTC
;             there.
; Arguments:  Arg1: -> Source string.
;             Arg2: -> Searched string.
;             Arg3: Maximal character count of the source string. -1 = no limitation.
; Return:     eax -> First occurrence or NULL if not found.
; Notes:      If the searched string is empty, NULL is returned, like StrPos does.

% include &ObjMemPath&Common\StrFind_SIMD_TX.inc

end
