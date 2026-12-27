; ==================================================================================================
; Title:      StrCPosA_AVX2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_AVX2

ProcName textequ <StrCPosA_AVX2>
POS_LIMITED = TRUE

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCPosA_AVX2
; Purpose:    Find the first occurrence of string 2 in string 1 with length limitation.
; Arguments:  Arg1: -> ANSI string to look in.
;             Arg2: -> ANSI string to search for.
;             Arg3: Maximal character count of string 1. -1 = no limitation.
; Return:     eax -> Occurrence or NULL if not found or if string 2 is empty.

% include &ObjMemPath&Common\StrPos_AVX2_TX.inc

end
