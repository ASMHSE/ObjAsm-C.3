; ==================================================================================================
; Title:      StrCopyA_SSE2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_SSE2

ProcName textequ <StrCopyA_SSE2>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCopyA_SSE2
; Purpose:    Copy an ANSI string to a destination buffer. Source and destination may overlap.
; Arguments:  Arg1: -> Destination ANSI string buffer.
;             Arg2: -> Source ANSI string.
; Return:     eax = Number of BYTEs copied, including the ZTC.

% include &ObjMemPath&Common\StrCopy_SSE2_TX.inc

end
