; ==================================================================================================
; Title:      BStrNew_SSE2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_SSE2

ProcName textequ <BStrNew_SSE2>
SIMD_SUFFIX textequ <_SSE2>

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrNew_SSE2
; Purpose:    Allocate an new copy of the source BSTR.
;             If the pointer to the source string is NULL, BStrNew returns NULL and doesn't
;             allocate any heap space. Otherwise, BStrNew makes a duplicate of the source string
;             (an empty source BSTR results in a new empty BSTR).
;             The allocated space is Length(String) + 1 character.
; Arguments:  Arg1: -> Source BSTR.
; Return:     rax -> New BSTR copy or NULL.

% include &ObjMemPath&Common\BStrNew_X.inc

end
