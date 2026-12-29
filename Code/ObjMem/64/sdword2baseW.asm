; ==================================================================================================
; Title:      sdword2baseW.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <sdword2baseW>
InputIsDword equ TRUE
Signed equ TRUE

; --------------------------------------------------------------------------------------------------
; Procedure:  sdword2baseW
; Purpose:    Convert a signed dword to a defined base.
; Arguments:  Arg1: -> Buffer
;             Arg2: Number
;             Arg3: Base, 2 to 36.
; Return:     rax -> Transformed number to base x.
;             ecx = BYTEs contained in the buffer, including the ZTC.


% include &ObjMemPath&Common\xword2base_TX.inc

end
