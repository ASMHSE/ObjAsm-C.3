; ==================================================================================================
; Title:      BStrEnd.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\BStrEnd_X.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
% include &ObjMemPath&ObjMemWin.cop

; --------------------------------------------------------------------------------------------------
; Procedure: BStrEnd
; Purpose:   Get the address of the ZTC that terminates the string.
; Arguments: Arg1: -> Source BSTR.
; Return:    eax -> ZTC.

% include &ObjMemPath&Common\BStrEnd_X.inc

end
