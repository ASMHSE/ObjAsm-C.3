; ==================================================================================================
; Title:      StrFillChrA_SSE2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_SSE2

ProcName textequ <StrFillChrA_SSE2>
SIMD_SUFFIX textequ <_SSE2>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrFillChrA_SSE2
; Purpose:    Fill a preallocated String with a character.
; Arguments:  Arg1: -> StringA.
;             Arg2: Character count.
;             Arg3: ANSI character.
; Return:     Nothing.
; Note:       The procedure sets after dCount chars a ZTC.

% include &ObjMemPath&Common\StrFillChr_TXP.inc

end
