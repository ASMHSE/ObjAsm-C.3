; ==================================================================================================
; Title:      Hex2dwordA.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release. Based con Hutch's code.
;             Version C.1.1, December 2026
;               - Code moved to Common\hex2dword_TX.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <hex2dwordA>

; --------------------------------------------------------------------------------------------------
; Procedure:  hex2dwordA
; Purpose:    Load an ANSI string hexadecimal representation of a DWORD.
; Arguments:  Arg1: -> ANSI hexadecimal string with 8 characters.
; Return:     eax = DWORD.

% include &ObjMemPath&Common\hex2dword_TX.inc

end
