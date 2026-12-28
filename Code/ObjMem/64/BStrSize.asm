; ==================================================================================================
; Title:      BStrSize.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\BStrSize_X.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrSize
; Purpose:    Determine the size of a BSTR including the ZTC + leading DWORD.
; Arguments:  Arg1: -> Source BSTR.
; Return:     rax = String size including the length field and ZTC in BYTEs.

% include &ObjMemPath&Common\BStrSize_X.inc

end
