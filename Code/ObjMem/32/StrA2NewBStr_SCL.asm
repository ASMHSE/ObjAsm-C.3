; ==================================================================================================
; Title:      StrA2NewBStr_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <StrA2NewBStr_SCL>
SIMD_SUFFIX textequ <_SCL>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrA2NewBStr_SCL
; Purpose:    Create a new BSTR with the content of a STRINGA.
; Arguments:  Arg1: -> STRINGA.
; Return:     eax = BSTR. When no longer needed, it must be freed using BStrDispose or
;             SysFreeString.

% include &ObjMemPath&Common\StrA2NewBStr_X.inc

end
