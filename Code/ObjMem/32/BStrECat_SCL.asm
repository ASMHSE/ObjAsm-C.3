; ==================================================================================================
; Title:      BStrECat_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <BStrECat_SCL>
SIMD_SUFFIX textequ <_SCL>

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrECat_SCL
; Purpose:    Append a BSTR to another and return the address of the ending zero character.
;             BStrECat does not perform any length checking. The destination buffer must have room
;             for at least BStrLength(Destination) + BStrLength(Source) + 1 characters.
; Arguments:  Arg1: -> Destination BSTR.
;             Arg2: -> Source BSTR.
; Return:     eax -> ZTC.

% include &ObjMemPath&Common\BStrECat_X.inc

end
