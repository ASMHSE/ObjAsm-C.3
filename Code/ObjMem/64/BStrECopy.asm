; ==================================================================================================
; Title:      BStrECopy.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\BStrECopy_X.inc.
;               - Overlapping strings are copied correctly.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrECopy
; Purpose:    Copy a BSTR to a buffer and return the address of the ZTC.
;             Source and destination strings may overlap.
; Arguments:  Arg1: -> Destination BSTR buffer.
;             Arg2: -> Source BSTR buffer.
; Return:     rax -> ZTC.

% include &ObjMemPath&Common\BStrECopy_X.inc

end
