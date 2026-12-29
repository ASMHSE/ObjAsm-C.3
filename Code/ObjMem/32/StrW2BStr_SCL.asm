; ==================================================================================================
; Title:      StrW2BStr_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <StrW2BStr_SCL>
SIMD_SUFFIX textequ <_SCL>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrW2BStr_SCL
; Purpose:    Convert a WIDE string into a BSTR.
; Arguments:  Arg1: -> Destination BSTR buffer = Buffer address + sizeof(DWORD).
;             Arg2: -> Source WIDE string.
; Return:     eax = Number of BYTEs in the BSTR, including the ZTC.

% include &ObjMemPath&Common\StrW2BStr_X.inc

end
