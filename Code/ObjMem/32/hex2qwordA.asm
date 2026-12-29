; ==================================================================================================
; Title:      hex2qwordA.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <hex2qwordA>

; --------------------------------------------------------------------------------------------------
; Procedure:  hex2qwordA
; Purpose:    Load an ANSI string hexadecimal representation of a QWORD.
; Arguments:  Arg1: -> ANSI hexadecimal string with 16 characters.
; Return:     edx::eax = QWORD.

% include &ObjMemPath&Common\hex2qword_T32.inc

end
