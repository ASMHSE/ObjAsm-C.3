; ==================================================================================================
; Title:      BStrCNew_SSE2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_SSE2

ProcName textequ <BStrCNew_SSE2>
SIMD_SUFFIX textequ <_SSE2>

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrCNew_SSE2
; Purpose:    Allocate a new copy of the source BSTR with length limitation.
;             If the pointer to the source string is NULL or points to an empty string, BStrCNew
;             returns NULL and doesn't allocate any heap space. Otherwise, StrCNew makes a duplicate
;             of the source string. The maximal size of the new string is limited to the second
;             parameter.
; Arguments:  Arg1: -> Source BSTR.
;             Arg2: Maximal character count.
; Return:     eax -> New BSTR copy.

% include &ObjMemPath&Common\BStrCNew_X.inc

end
