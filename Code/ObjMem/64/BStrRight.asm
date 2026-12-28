; ==================================================================================================
; Title:      BStrRight.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\BStrRight_X.inc.
;               - 64 bit: correct result if source and destination overlap.
;               - 32 bit: character counts above 3FFFFFFFh are limited to the string length.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrRight
; Purpose:    Copy the right n characters from the source string into the destination BSTR, that must
;             have enought room for the new BSTR.
; Arguments:  Arg1: -> Destination BSTR buffer.
;             Arg2: -> Source BSTR.
;             Arg3: Character count.
; Return:     rax = Copied characters.

% include &ObjMemPath&Common\BStrRight_X.inc

end
