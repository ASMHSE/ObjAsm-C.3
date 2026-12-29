; ==================================================================================================
; Title:      MStrCatStrW_AVX.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_AVX

ProcName textequ <MStrCatStrW_AVX>
SIMD_SUFFIX textequ <_AVX>
% include &ObjMemPath&Common\MStr_Def.inc

; --------------------------------------------------------------------------------------------------
; Procedure:  MStrCatStrW_AVX
; Purpose:    Concatenate a regular zero terminated string to an MStr.
; Arguments:  Arg1: -> Destination MStr.
;             Arg2: -> Source string (TARGET_STR_TYPE) or NULL (nothing is appended). It may point
;                   into the destination payload.
; Return:     xax -> Updated/New MemBlock.bPayload or NULL if failed.
; Note:       See MStrCat. On failure the destination MStr is unchanged and remains valid.

% include &ObjMemPath&Common\MStrCatStr_TX.inc

end
