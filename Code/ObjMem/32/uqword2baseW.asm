; ==================================================================================================
; Title:      uqword2baseW.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <uqword2baseW>
Signed equ FALSE

; --------------------------------------------------------------------------------------------------
; Procedure:  uqword2baseW
; Purpose:    Convert an unsigned qword to a defined base.
; Arguments:  Arg1: -> Buffer
;             Arg2: Number
;             Arg3: Base, 2 to 36.
; Return:     eax -> Transformed number to base x.
;             ecx = BYTEs contained in the WIDE string buffer, including the ZTC.

% include &ObjMemPath&Common\xqword2base_T32.inc

end
