; ==================================================================================================
; Title:      StrReplaceWithCopyA_AVX.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_AVX

ProcName textequ <StrReplaceWithCopyA_AVX>
SIMD_SUFFIX textequ <_AVX>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrReplaceWithCopyA_AVX
; Purpose:    Dispose an ANSI string and replace it with a a copy of another ANSI string.
; Arguments:  Arg1: -> -> ANSI String to be replaced.
;             Arg2: -> Replacing source ANSI string.
; Return:     xax -> Replacing ANSI string copy or NULL if failed.

% include &ObjMemPath&Common\StrReplaceWithCopy_TX.inc

end
