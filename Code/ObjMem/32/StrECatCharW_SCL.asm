; ==================================================================================================
; Title:      StrECatCharW_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <StrECatCharW_SCL>
SIMD_SUFFIX textequ <_SCL>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrECatCharW_SCL
; Purpose:    Append a character to a WIDE string and return the address of the ending zero.
;             StrECatCharW does not perform any length checking. The destination buffer must have
;             enough room for at least StrLengthW(Destination) + 1 + 1 characters.
; Arguments:  Arg1: -> Destination WIDE string buffer.
;             Arg2: -> WIDE character.
; Return:     eax -> ZTC.

% include &ObjMemPath&Common\StrECatChar_TX.inc

end
