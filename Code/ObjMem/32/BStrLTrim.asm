; ==================================================================================================
; Title:      BStrLTrim.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\BStrTrim_X.inc.
;               - Correct result if source and destination overlap.
;               - The length is returned.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <BStrLTrim>
TrimProc textequ <StrLTrimW>

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrLTrim
; Purpose:    Trim blank characters from the beginning of a BSTR.
; Arguments:  Arg1: -> Destination BSTR buffer.
;             Arg2: -> Source BSTR.
; Return:     eax = Length of the destination BSTR in characters.

% include &ObjMemPath&Common\BStrTrim_X.inc

end
