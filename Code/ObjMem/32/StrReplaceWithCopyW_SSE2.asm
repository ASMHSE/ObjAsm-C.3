; ==================================================================================================
; Title:      StrReplaceWithCopyW_SSE2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_SSE2

ProcName textequ <StrReplaceWithCopyW_SSE2>
SIMD_SUFFIX textequ <_SSE2>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrReplaceWithCopyW_SSE2
; Purpose:    Dispose a WIDE string and replace it with a a copy of another WIDE string.
; Arguments:  Arg1: -> -> WIDE String to be replaced.
;             Arg2: -> Replacing source WIDE string.
; Return:     xax -> Replacing WIDE string copy or NULL if failed.

% include &ObjMemPath&Common\StrReplaceWithCopy_TX.inc

end
