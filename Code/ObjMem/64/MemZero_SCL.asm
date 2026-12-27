; ==================================================================================================
; Title:      MemZero_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <MemZero_SCL>
FILL_TYPE equ 0                                         ;FILL_TYPE_ZERO

; --------------------------------------------------------------------------------------------------
; Procedure:  MemZero_SCL
; Purpose:    Fill a memory block with zeros.
;             The memory block must be at least as large as the number of BYTEs to fill, otherwise a
;             fault may be triggered.
; Arguments:  Arg1: -> Memory block.
;             Arg2: Number of BYTEs to zero.
; Return:     Nothing.

% include &ObjMemPath&Common\MemFill_SCL_X.inc

end
