; ==================================================================================================
; Title:      StrReplaceWithCopyW_AVX.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_AVX

ProcName textequ <StrReplaceWithCopyW_AVX>
SIMD_SUFFIX textequ <_AVX>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrReplaceWithCopyW_AVX
; Purpose:    Dispose a WIDE string and replace it with a a copy of another WIDE string.
; Arguments:  Arg1: -> -> WIDE String to be replaced.
;             Arg2: -> Replacing source WIDE string.
; Return:     xax -> Replacing WIDE string copy or NULL if failed.

% include &ObjMemPath&Common\StrReplaceWithCopy_TX.inc

end
