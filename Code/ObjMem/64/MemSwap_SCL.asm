; ==================================================================================================
; Title:      MemSwap_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <MemSwap_SCL>

; --------------------------------------------------------------------------------------------------
; Procedure:  MemSwap_SCL
; Purpose:    Exchange the content of 2 memory blocks.
;             The blocks must NOT overlap, but both pointers can be equal.
;             Both blocks must be at least as large as the number of BYTEs to exchange, otherwise a
;             fault may be triggered.
; Arguments:  Arg1: -> Memory block 1.
;             Arg2: -> Memory block 2.
;             Arg3: Number of BYTEs to exchange.
; Return:     Nothing.

% include &ObjMemPath&Common\MemSwap_SCL_X.inc

end
