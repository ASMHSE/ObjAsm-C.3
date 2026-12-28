; ==================================================================================================
; Title:      BStrLength.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\BStrLength_X.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrLength
; Purpose:    Determine the length of a BSTR not including the ZTC.
; Arguments:  Arg1: -> Source BSTR.
; Return:     rax = Length of the string in characters.

% include &ObjMemPath&Common\BStrLength_X.inc

end
