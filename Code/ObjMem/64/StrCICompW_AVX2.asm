; ==================================================================================================
; Title:      StrCICompW_AVX2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_AVX2

ProcName textequ <StrCICompW_AVX2>
COMP_LIMITED = TRUE
COMP_NOCASE = TRUE

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCICompW_AVX2
; Purpose:    Compare 2 WIDE strings without case sensitivity up to a maximal number of
;             characters.
; Arguments:  Arg1: -> WIDE string 1.
;             Arg2: -> WIDE string 2.
;             Arg3: Maximal number of characters to compare. -1 = no limitation.
; Return:     If string 1 < string 2, then eax < 0.
;             If string 1 = string 2, then eax = 0.
;             If string 1 > string 2, then eax > 0.

% include &ObjMemPath&Common\StrComp_AVX2_TX.inc

end
