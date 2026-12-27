; ==================================================================================================
; Title:      MemFillW_SSE2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_SSE2

ProcName textequ <MemFillW_SSE2>
FILL_TYPE equ 2                                         ;FILL_TYPE_WORD

; --------------------------------------------------------------------------------------------------
; Procedure:  MemFillW_SSE2
; Purpose:    Fill a memory block with a given WORD value.
;             The memory block must be at least as large as the number of BYTEs to fill, otherwise a
;             fault may be triggered.
; Arguments:  Arg1: -> Memory block.
;             Arg2: Number of WORDs to fill.
;             Arg3: WORD value to fill with.
; Return:     Nothing.

% include &ObjMemPath&Common\MemFill_SSE2_X.inc

end
