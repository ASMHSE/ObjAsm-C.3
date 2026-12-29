; ==================================================================================================
; Title:      hex2qwordW.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <hex2qwordW>

; --------------------------------------------------------------------------------------------------
; Procedure:  hex2qwordW
; Purpose:    Load a WIDE string hexadecimal representation of a QWORD.
; Arguments:  Arg1: -> WIDE hexadecimal string with 16 characters.
; Return:     edx::eax = QWORD.

% include &ObjMemPath&Common\hex2qword_T32.inc

end
