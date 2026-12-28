; ==================================================================================================
; Title:      hex2dwordW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release. Based con Hutch's code.
;             Version C.1.1, December 2026
;               - Code moved to Common\hex2dword_TX.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <hex2dwordW>

; --------------------------------------------------------------------------------------------------
; Procedure:  hex2dwordW
; Purpose:    Load a WIDE string hexadecimal representation of a DWORD.
; Arguments:  Arg1: -> WIDE hex string with 8 characters.
; Return:     eax = DWORD.

% include &ObjMemPath&Common\hex2dword_TX.inc

end
