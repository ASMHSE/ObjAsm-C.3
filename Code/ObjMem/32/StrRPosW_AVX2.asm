; ==================================================================================================
; Title:      StrRPosW_AVX2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_AVX2

ProcName textequ <StrRPosW_AVX2>
SIMD_SUFFIX textequ <_AVX2>
FIND_ICASE = FALSE
FIND_LIMITED = FALSE
FIND_LAST = TRUE

; --------------------------------------------------------------------------------------------------
; Procedure:  StrRPosW_AVX2
; Purpose:    Find the last occurrence of a string in another string with case sensitivity.
; Arguments:  Arg1: -> Source string.
;             Arg2: -> Searched string.
; Return:     eax -> Last occurrence or NULL if not found.
; Notes:      If the searched string is empty, NULL is returned, like StrPos does.

% include &ObjMemPath&Common\StrFind_SIMD_TX.inc

end
