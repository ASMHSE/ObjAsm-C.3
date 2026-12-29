; ==================================================================================================
; Title:      StrECatCharW_SSE2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_SSE2

ProcName textequ <StrECatCharW_SSE2>
SIMD_SUFFIX textequ <_SSE2>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrECatCharW_SSE2
; Purpose:    Append a character to a WIDE string and return the address of the ending zero.
;             StrECatCharW does not perform any length checking. The destination buffer must have
;             enough room for at least StrLengthW(Destination) + 1 + 1 characters.
; Arguments:  Arg1: -> Destination WIDE string buffer.
;             Arg2: -> WIDE character.
; Return:     rax -> ZTC.

% include &ObjMemPath&Common\StrECatChar_TX.inc

end
