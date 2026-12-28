; ==================================================================================================
; Title:      StrW2StrA_AVX2.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             Version C.1.1, December 2026
;               - TARGET_STR_TYPE is set.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_AVX2

; --------------------------------------------------------------------------------------------------
; Procedure:  StrW2StrA_AVX2
; Purpose:    Convert a WIDE string into an ANSI string. The high BYTE of each character is removed,
;             no code page is used.
; Arguments:  Arg1: -> Destination ANSI string buffer.
;             Arg2: -> Source WIDE string.
; Return:     eax = Number of characters, including the ZTC, or
;             0 if a character is greater than 0FFh. In this case the destination contains the
;             characters in front of it and a ZTC.
; Note:       The buffers may overlap if the destination doesn't start above the source, so a string
;             can be converted in place.

% include &ObjMemPath&Common\StrW2StrA_AVX2_X.inc

end
