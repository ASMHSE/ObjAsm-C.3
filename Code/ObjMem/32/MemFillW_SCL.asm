; ==================================================================================================
; Title:      MemFillW_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <MemFillW_SCL>
FILL_TYPE equ 2                                         ;FILL_TYPE_WORD

; --------------------------------------------------------------------------------------------------
; Procedure:  MemFillW_SCL
; Purpose:    Fill a memory block with a given WORD value.
;             The memory block must be at least as large as the number of BYTEs to fill, otherwise a
;             fault may be triggered.
; Arguments:  Arg1: -> Memory block.
;             Arg2: Number of WORDs to fill.
;             Arg3: WORD value to fill with.
; Return:     Nothing.

% include &ObjMemPath&Common\MemFill_SCL_X.inc

end
