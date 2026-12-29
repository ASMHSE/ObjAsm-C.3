; ==================================================================================================
; Title:      MStrLTrimW_SSE2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_SSE2

ProcName textequ <MStrLTrimW_SSE2>
SIMD_SUFFIX textequ <_SSE2>
% include &ObjMemPath&Common\MStr_Def.inc

; --------------------------------------------------------------------------------------------------
; Procedure:  MStrLTrimW_SSE2
; Purpose:    Get the left trimmed MStr of a given MStr.
; Arguments:  Arg1: -> Source MStr.
; Return:     xax -> New left trimmed MStr or NULL if failed.
; Note:       Only spaces and TABs are trimmed. The source MStr is not modified.

% include &ObjMemPath&Common\MStrLTrim_TX.inc

end
