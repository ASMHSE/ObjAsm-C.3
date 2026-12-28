; ==================================================================================================
; Title:      BStrCatChar.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\BStrCatChar_X.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrCatChar
; Purpose:    Append a character to the end of a BSTR.
; Arguments:  Arg1: Destination BSTR.
;             Arg2: WIDE character.
; Return:     Nothing.

% include &ObjMemPath&Common\BStrCatChar_X.inc

end
