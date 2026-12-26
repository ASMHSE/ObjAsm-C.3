; ==================================================================================================
; Title:      StrCNewW_SSE2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_SSE2

ProcName textequ <StrCNewW_SSE2>
SIMD_SUFFIX textequ <_SSE2>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCNewW_SSE2
; Purpose:    Allocate a new copy of the source string with length limitation.
;             If the pointer to the source string is NULL, StrCNew returns NULL and doesn't allocate
;             any memory space. The allocated memory space is the limited length + ZTC.
; Arguments:  Arg1: -> Source string.
;             Arg2: Maximal character count.
; Return:     eax -> New string copy or NULL if failed.

% include &ObjMemPath&Common\StrCNew_TX.inc

end
