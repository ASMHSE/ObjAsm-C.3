; ==================================================================================================
; Title:      MemClone_SSE2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_SSE2

ProcName textequ <MemClone_SSE2>

; --------------------------------------------------------------------------------------------------
; Procedure:  MemClone_SSE2
; Purpose:    Copy a memory block from a source to a destination buffer.
;             Overlapping blocks are only allowed if the destination starts at or below the source.
;             Destination buffer must be at least as large as number of BYTEs to copy, otherwise a
;             fault may be triggered.
; Arguments:  Arg1: -> Destination buffer.
;             Arg2: -> Source buffer.
;             Arg3: Number of BYTEs to copy.
; Return:     eax = Number of copied BYTEs.

% include &ObjMemPath&Common\MemClone_SSE2_X.inc

end
