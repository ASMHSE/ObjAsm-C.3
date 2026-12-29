; ==================================================================================================
; Title:      MStrCatChrW_AVX.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_AVX

ProcName textequ <MStrCatChrW_AVX>
SIMD_SUFFIX textequ <_AVX>
% include &ObjMemPath&Common\MStr_Def.inc

; --------------------------------------------------------------------------------------------------
; Procedure:  MStrCatChrW_AVX
; Purpose:    Concatenate a char to a MStr.
; Arguments:  Arg1: -> Destination MStr.
;             Arg2: Character.
; Return:     xax -> Updated/New MemBlock.bPayload or NULL if failed.
; Note:       See MStrCat.

% include &ObjMemPath&Common\MStrCatChr_TX.inc

end
