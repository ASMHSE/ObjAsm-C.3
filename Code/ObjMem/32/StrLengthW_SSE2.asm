; ==================================================================================================
; Title:      StrLengthW_SSE2.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, May 2026
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\StrLength_TX.inc.
;             Version C.1.2, December 2026
;               - New code in Common\StrEnd_SIMD_TX.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_SSE2

ProcName textequ <StrLengthW_SSE2>
SIMD_SUFFIX textequ <_SSE2>
$Result textequ <RESULT_LENGTH>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrLengthW_SSE2
; Purpose:    Determine the length of a WIDE string not including the zero terminating character.
; Arguments:  Arg1: -> WIDE string.
; Return:     eax = Length of the string in characters.

% include &ObjMemPath&Common\StrEnd_SIMD_TX.inc

end
