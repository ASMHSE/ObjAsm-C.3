; ==================================================================================================
; Title:      StrCECopyA_SSE2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_SSE2

ProcName textequ <StrCECopyA_SSE2>
SIMD_SUFFIX textequ <_SSE2>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCECopyA_SSE2
; Purpose:    Copy a string to a destination buffer with length limitation and return the
;             address of the ZTC.
;             The destination buffer must have enough room for dMaxChars characters + ZTC or, if the
;             source string is shorter, for the source string including the ZTC.
;             Source and destination may overlap.
; Arguments:  Arg1: -> Destination buffer.
;             Arg2: -> Source string.
;             Arg3: Maximal number of characters to copy, excluding the ZTC.
; Return:     eax -> ZTC.

% include &ObjMemPath&Common\StrCECopy_TX.inc

end
