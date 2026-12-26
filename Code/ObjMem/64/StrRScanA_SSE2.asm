; ==================================================================================================
; Title:      StrRScanA_SSE2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_SSE2

ProcName textequ <StrRScanA_SSE2>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrRScanA_SSE2
; Purpose:    Scan from the end of a string for a character.
; Arguments:  Arg1: -> String.
;             Arg2: Character to search for.
; Return:     rax -> Character address or NULL if not found. The ZTC is never found.

% include &ObjMemPath&Common\StrRScan_SSE2_TX.inc

end
