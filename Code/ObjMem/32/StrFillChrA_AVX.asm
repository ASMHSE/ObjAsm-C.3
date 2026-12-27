; ==================================================================================================
; Title:      StrFillChrA_AVX.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_AVX

ProcName textequ <StrFillChrA_AVX>
SIMD_SUFFIX textequ <_AVX>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrFillChrA_AVX
; Purpose:    Fill a preallocated String with a character.
; Arguments:  Arg1: -> StringA.
;             Arg2: Character count.
;             Arg3: ANSI character.
; Return:     Nothing.
; Note:       The procedure sets after dCount chars a ZTC.

% include &ObjMemPath&Common\StrFillChr_TXP.inc

end
