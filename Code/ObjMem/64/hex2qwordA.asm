; ==================================================================================================
; Title:      Hex2qwordA.asm
; Author:     G. Friedrich
; Version:    C.1.3
; Notes:      Version C.1.2, May 2020
;               - Initial release.
;             Version C.1.3, December 2026
;               - Code moved to Common\hex2qword_T64.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <hex2qwordA>

; --------------------------------------------------------------------------------------------------
; Procedure:  hex2qwordA
; Purpose:    Load an ANSI string hexadecimal representation of a QWORD.
; Arguments:  Arg1: -> ANSI hexadecimal string with 16 characters.
; Return:     rax = QWORD.

% include &ObjMemPath&Common\hex2qword_T64.inc

end
