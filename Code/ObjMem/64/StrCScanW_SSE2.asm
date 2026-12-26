; ==================================================================================================
; Title:      StrCScanW_SSE2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_SSE2

ProcName textequ <StrCScanW_SSE2>
SCAN_LIMITED = TRUE

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCScanW_SSE2
; Purpose:    Scan from the beginning of a string for a character with length limitation.
;             Characters beyond dMaxChars are not evaluated, so the string may have no ZTC there.
; Arguments:  Arg1: -> String.
;             Arg2: Maximal character count. -1 = no limitation.
;             Arg3: Character to search for.
; Return:     rax -> Character address or NULL if not found. The ZTC is never found.

% include &ObjMemPath&Common\StrScan_SSE2_TX.inc

end
