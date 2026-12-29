; ==================================================================================================
; Title:      BStrLTrim_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <BStrLTrim_SCL>
SIMD_SUFFIX textequ <_SCL>
TRIM_SIDE textequ <L>

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrLTrim_SCL
; Purpose:    Trim blank characters from the beginning of a BSTR.
; Arguments:  Arg1: -> Destination BSTR buffer.
;             Arg2: -> Source BSTR.
; Return:     eax = Length of the destination BSTR in characters.

% include &ObjMemPath&Common\BStrTrim_X.inc

end
