; ==================================================================================================
; Title:      BStrLRTrim.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\BStrTrim_X.inc.
;               - Correct result if source and destination overlap.
;               - The length is returned.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <BStrLRTrim>
TrimProc textequ <StrLRTrimW>

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrLRTrim
; Purpose:    Trim blank characters from the beginning and the end of a BSTR.
; Arguments:  Arg1: -> Destination BSTR buffer.
;             Arg2: -> Source BSTR.
; Return:     eax = Length of the destination BSTR in characters.

% include &ObjMemPath&Common\BStrTrim_X.inc

end
