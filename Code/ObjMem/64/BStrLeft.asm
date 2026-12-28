; ==================================================================================================
; Title:      BStrLeft.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\BStrLeft_X.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrLeft
; Purpose:    Extract the left n characters of the source BSTR.
; Arguments:  Arg1: -> Destination BSTR.
;             Arg2: -> Source BSTR.
;             Arg3: Number of characters to extract.
; Return:     rax = Number of copied characters, not including the ZTC.

% include &ObjMemPath&Common\BStrLeft_X.inc

end
