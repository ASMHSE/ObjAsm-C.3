; ==================================================================================================
; Title:      udword2baseA.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <udword2baseA>
InputIsDword equ TRUE
Signed equ FALSE

; --------------------------------------------------------------------------------------------------
; Procedure:  udword2baseA
; Purpose:    Convert an unsigned dword to a defined base.
; Arguments:  Arg1: -> Buffer
;             Arg2: Number
;             Arg3: Base, 2 to 36.
; Return:     rax -> Transformed number to base x.
;             ecx = BYTEs contained in the buffer, including the ZTC.


% include &ObjMemPath&Common\xword2base_TX.inc

end
