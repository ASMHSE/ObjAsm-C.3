; ==================================================================================================
; Title:      StrA2StrW_AVX2.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             Version C.1.1, December 2026
;               - TARGET_STR_TYPE is set.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_AVX2

; --------------------------------------------------------------------------------------------------
; Procedure:  StrA2StrW_AVX2
; Purpose:    Convert an ANSI string into a WIDE string. Each BYTE is zero extended to a WORD, no
;             code page is used.
; Arguments:  Arg1: -> Destination WIDE string buffer.
;             Arg2: -> Source ANSI string.
; Return:     eax = Number of characters, excluding the ZTC.
; Note:       The buffers may overlap if the destination doesn't start below the source, so a string
;             can be converted in place.

% include &ObjMemPath&Common\StrA2StrW_AVX2_X.inc

end
