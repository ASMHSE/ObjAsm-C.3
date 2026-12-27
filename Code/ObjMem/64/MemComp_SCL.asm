; ==================================================================================================
; Title:      MemComp_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop

; --------------------------------------------------------------------------------------------------
; Procedure:  MemComp_SCL
; Purpose:    Compare 2 memory blocks.
;             Both memory blocks must be at least as large as the number of BYTEs to compare,
;             otherwise a fault may be triggered.
; Arguments:  Arg1: -> Memory block 1.
;             Arg2: -> Memory block 2.
;             Arg3: Number of BYTEs to compare.
; Return:     If MemBlock1 != MemBlock2, then eax <> 0.
;             If MemBlock1 == MemBlock2, then eax = 0.

% include &ObjMemPath&Common\MemComp_SCL_X.inc

end
