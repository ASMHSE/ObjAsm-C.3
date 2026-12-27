; ==================================================================================================
; Title:      MemFillB_AVX.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_AVX

ProcName textequ <MemFillB_AVX>
FILL_TYPE equ 1                                         ;FILL_TYPE_BYTE

; --------------------------------------------------------------------------------------------------
; Procedure:  MemFillB_AVX
; Purpose:    Fill a memory block with a given BYTE value.
;             The memory block must be at least as large as the number of BYTEs to fill, otherwise a
;             fault may be triggered.
; Arguments:  Arg1: -> Memory block.
;             Arg2: Number of BYTEs to fill.
;             Arg3: BYTE value to fill with.
; Return:     Nothing.

% include &ObjMemPath&Common\MemFill_AVX_X.inc

end
