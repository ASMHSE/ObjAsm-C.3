; ==================================================================================================
; Title:      StrECatW_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <StrECatW_SCL>
SIMD_SUFFIX textequ <_SCL>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrECatW_SCL
; Purpose:    Append a WIDE string to another and return the address of the ZTC. The destination
;             buffer must have enough room for both strings.
; Arguments:  Arg1: -> Destination WIDE string.
;             Arg2: -> Source WIDE string.
; Return:     rax -> ZTC.

% include &ObjMemPath&Common\StrECat_TX.inc

end
