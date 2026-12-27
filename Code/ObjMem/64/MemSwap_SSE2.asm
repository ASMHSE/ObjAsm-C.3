; ==================================================================================================
; Title:      MemSwap_SSE2.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop
TARGET_CPU_SIMD_FEATURES = CPU_FEATURE_SIMD_SSE2

ProcName textequ <MemSwap_SSE2>

; --------------------------------------------------------------------------------------------------
; Procedure:  MemSwap_SSE2
; Purpose:    Exchange the content of 2 memory blocks.
;             The blocks must NOT overlap, but both pointers can be equal.
;             Both blocks must be at least as large as the number of BYTEs to exchange, otherwise a
;             fault may be triggered.
; Arguments:  Arg1: -> Memory block 1.
;             Arg2: -> Memory block 2.
;             Arg3: Number of BYTEs to exchange.
; Return:     Nothing.

% include &ObjMemPath&Common\MemSwap_SSE2_X.inc

end
