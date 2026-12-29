; ==================================================================================================
; Title:      BStrRight_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <BStrRight_SCL>
SIMD_SUFFIX textequ <_SCL>

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrRight_SCL
; Purpose:    Copy the right n characters from the source string into the destination BSTR, that
;             must have enought room for the new BSTR.
; Arguments:  Arg1: -> Destination BSTR buffer.
;             Arg2: -> Source BSTR.
;             Arg3: Character count.
; Return:     rax = Copied characters.

% include &ObjMemPath&Common\BStrRight_X.inc

end
