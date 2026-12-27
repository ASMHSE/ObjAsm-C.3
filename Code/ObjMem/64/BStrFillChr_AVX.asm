; ==================================================================================================
; Title:      BStrFillChr_AVX.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_AVX

ProcName textequ <BStrFillChr_AVX>
SIMD_SUFFIX textequ <_AVX>

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrFillChr_AVX
; Purpose:    Fill a preallocated BSTR with a character.
; Arguments:  Arg1: -> BSTR.
;             Arg2: Character count.
;             Arg3: WIDE character.
; Return:     Nothing.
; Note:       The procedure sets the length of the BSTR and after dCount chars a ZTC.

% include &ObjMemPath&Common\BStrFillChr_TX.inc

end
