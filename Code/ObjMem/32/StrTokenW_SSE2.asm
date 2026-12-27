; ==================================================================================================
; Title:      StrTokenW_SSE2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_SSE2

ProcName textequ <StrTokenW_SSE2>
SIMD_SUFFIX textequ <_SSE2>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrTokenW_SSE2
; Purpose:    Get the next token of a string. Consecutive separators count as one, so a token is
;             never empty.
; Arguments:  Arg1: -> String on the first call, NULL on the following ones. The string is modified:
;                   the separator behind each token is replaced by a ZTC.
;             Arg2: -> Separator characters (string). They can be different on each call.
;             Arg3: -> POINTER variable that holds the current position.
; Return:     eax -> Token or NULL if there are no more tokens.
; Notes:      The position is held by the caller, so several strings can be processed at the same
;             time.

% include &ObjMemPath&Common\StrToken_TX.inc

end
